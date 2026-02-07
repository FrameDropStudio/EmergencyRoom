#!/usr/bin/env python3
"""
Single-run NightShift performance profiler for Steam Deck High target analysis.

Flow:
HubMap -> select offered NightShift -> Hospital1 -> stabilize -> capture CSV + Trace
-> parse FrameTime > 20ms windows -> emit summary + recommendations.
"""

from __future__ import annotations

import argparse
import csv
import json
import sys
import time
import traceback
import urllib.error
import urllib.request
from collections import Counter
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Callable

HUB_MAP = "/Game/EmergencyRoom/Maps/HubMap"
QUALITY_CVARS = [
    "sg.ViewDistanceQuality",
    "sg.AntiAliasingQuality",
    "sg.ShadowQuality",
    "sg.GlobalIlluminationQuality",
    "sg.ReflectionQuality",
    "sg.PostProcessQuality",
    "sg.TextureQuality",
    "sg.EffectsQuality",
    "sg.FoliageQuality",
    "sg.ShadingQuality",
]
TRACE_CHANNELS = "cpu,gpu,frame,bookmark,log"


@dataclass(frozen=True)
class PerfThresholds:
    target_fps: float = 60.0
    max_allowed_frame_ms: float = 20.0
    pre_capture_stabilization_seconds: float = 3.0
    capture_duration_seconds: float = 20.0


class BridgeClient:
    def __init__(self, project_root: Path):
        config_path = project_root / "Saved" / "UnrealPythonMCP" / "bridge_config.json"
        if not config_path.is_file():
            raise RuntimeError(f"Bridge config not found: {config_path}")

        config = json.loads(config_path.read_text(encoding="utf-8"))
        self.host = str(config.get("host", "127.0.0.1"))
        self.port = int(config.get("port", 9876))
        self.token = str(config.get("token", ""))

    def _rpc(self, payload: dict[str, Any], timeout_seconds: float = 30.0) -> dict[str, Any]:
        url = f"http://{self.host}:{self.port}/rpc"
        body = json.dumps(payload).encode("utf-8")
        request = urllib.request.Request(url=url, data=body, method="POST")
        request.add_header("Content-Type", "application/json")
        request.add_header("Content-Length", str(len(body)))
        if self.token:
            request.add_header("Authorization", f"Bearer {self.token}")

        try:
            with urllib.request.urlopen(request, timeout=max(5.0, timeout_seconds + 5.0)) as response:
                text = response.read().decode("utf-8")
                return json.loads(text)
        except urllib.error.HTTPError as exc:
            details = ""
            try:
                details = exc.read().decode("utf-8")
            except Exception:
                details = str(exc)
            return {"ok": False, "error": "http_error", "status": exc.code, "detail": details}
        except urllib.error.URLError as exc:
            return {"ok": False, "error": "url_error", "detail": str(exc)}
        except Exception as exc:
            return {"ok": False, "error": "rpc_error", "detail": str(exc)}

    def ping(self) -> dict[str, Any]:
        response = self._rpc({"action": "ping", "timeout_seconds": 5.0}, timeout_seconds=5.0)
        if not response.get("ok"):
            raise RuntimeError(f"Bridge ping failed: {json.dumps(response, ensure_ascii=True)}")
        return response.get("result", {})

    def exec(self, code: str, timeout_seconds: float = 30.0) -> Any:
        payload = {"action": "exec", "code": code, "timeout_seconds": timeout_seconds}
        response = self._rpc(payload, timeout_seconds=timeout_seconds)
        if not response.get("ok"):
            raise RuntimeError(f"UE exec failed: {json.dumps(response, ensure_ascii=True)}")
        return response.get("result")


class NightShiftPerfRunner:
    def __init__(
        self,
        project_root: Path,
        output_root: Path,
        thresholds: PerfThresholds,
        quality_level: int,
        quality_label: str,
        verbose: bool = True,
    ):
        self.project_root = project_root
        self.output_root = output_root
        self.thresholds = thresholds
        self.quality_level = max(0, int(quality_level))
        self.quality_label = str(quality_label).strip() or "Custom"
        self.verbose = verbose
        self.bridge = BridgeClient(project_root)

        stamp = datetime.now(timezone.utc).strftime("%Y%m%d-%H%M%S")
        slug = self.quality_label.lower().replace(" ", "-")
        self.run_id = f"steamdeck-{slug}-{stamp}"
        self.run_dir = output_root / self.run_id
        self.run_dir.mkdir(parents=True, exist_ok=True)

        self.summary_path = self.run_dir / "summary.json"
        self.analysis_path = self.run_dir / "analysis.md"
        self.trace_path = self.run_dir / "nightshift-profile.utrace"

    def log(self, message: str) -> None:
        if self.verbose:
            print(message)

    def ue_exec(self, code: str, timeout_seconds: float = 30.0) -> Any:
        return self.bridge.exec(code=code, timeout_seconds=timeout_seconds)

    def _wait_for_condition(
        self,
        name: str,
        timeout_seconds: float,
        poll_seconds: float,
        predicate: Callable[[], tuple[bool, dict[str, Any]]],
    ) -> dict[str, Any]:
        started = time.time()
        last_payload: dict[str, Any] = {}
        checks = 0
        while True:
            checks += 1
            ok, payload = predicate()
            last_payload = payload
            if ok:
                return {
                    "ok": True,
                    "name": name,
                    "checks": checks,
                    "elapsed_seconds": round(time.time() - started, 3),
                    "last": last_payload,
                }
            if time.time() - started >= timeout_seconds:
                return {
                    "ok": False,
                    "name": name,
                    "checks": checks,
                    "elapsed_seconds": round(time.time() - started, 3),
                    "last": last_payload,
                    "error": f"timeout waiting for {name}",
                }
            time.sleep(poll_seconds)

    def _query_state(self) -> dict[str, Any]:
        code = """
import unreal
state = {}
world = unreal.EditorLevelLibrary.get_game_world()
state['has_world'] = bool(world)
if world:
    state['world_name'] = world.get_name()
    gs = unreal.GameplayStatics.get_game_state(world)
    gm = unreal.GameplayStatics.get_game_mode(world)
    if gm:
        state['game_mode_class'] = gm.get_class().get_name()
    if gs:
        try:
            phase = gs.call_method('GetRunPhase')
            state['run_phase_name'] = phase.name
            state['run_phase_value'] = phase.value
        except Exception as e:
            state['run_phase_error'] = str(e)
_result = state
"""
        result = self.ue_exec(code, timeout_seconds=20.0)
        return result if isinstance(result, dict) else {}

    def _stop_pie(self) -> None:
        self.ue_exec(
            """
import unreal
try:
    unreal.EditorLevelLibrary.editor_end_play()
except Exception:
    pass
_result = {'ok': True}
""",
            timeout_seconds=20.0,
        )

    def _load_hub(self) -> None:
        self.ue_exec(
            f"""
import unreal
ok = unreal.EditorLevelLibrary.load_level('{HUB_MAP}')
_result = {{'ok': bool(ok)}}
""",
            timeout_seconds=60.0,
        )

    def _start_pie(self) -> None:
        self.ue_exec(
            """
import unreal
unreal.EditorLevelLibrary.editor_play_simulate()
_result = {'ok': True}
""",
            timeout_seconds=20.0,
        )

    def _is_hub_ready(self) -> tuple[bool, dict[str, Any]]:
        state = self._query_state()
        ok = (
            state.get("has_world")
            and "HubMap" in str(state.get("world_name", ""))
            and str(state.get("run_phase_name", "")) == "HUB"
        )
        return ok, state

    def _is_hospital_nightshift(self) -> tuple[bool, dict[str, Any]]:
        state = self._query_state()
        ok = (
            state.get("has_world")
            and "Hospital1" in str(state.get("world_name", ""))
            and str(state.get("run_phase_name", "")) == "IN_NIGHT_SHIFT"
        )
        return ok, state

    def _setup_session(self) -> dict[str, Any]:
        self._stop_pie()
        self._load_hub()
        self._start_pie()
        return self._wait_for_condition(
            "hub_ready",
            timeout_seconds=30.0,
            poll_seconds=0.2,
            predicate=self._is_hub_ready,
        )

    def _select_first_nightshift(self) -> dict[str, Any]:
        code = """
import unreal
result = {'ok': False}
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    gs = unreal.GameplayStatics.get_game_state(world)
    gm = unreal.GameplayStatics.get_game_mode(world)
    if gs and gm:
        offers = gs.call_method('GetAvailableNextNightShifts')
        names = []
        selected = None
        for offer in offers:
            if offer:
                names.append(offer.get_name())
                if selected is None:
                    selected = offer
        result['offers'] = names
        if selected:
            gm.call_method('StartNightShiftFromSelection', (selected,))
            result['ok'] = True
            result['selected'] = selected.get_name()
_result = result
"""
        result = self.ue_exec(code, timeout_seconds=25.0)
        return result if isinstance(result, dict) else {"ok": False}

    def _apply_quality_and_validate(self) -> dict[str, Any]:
        names_json = json.dumps(QUALITY_CVARS, ensure_ascii=True)
        level = self.quality_level
        code = f"""
import json
import unreal
names = json.loads({json.dumps(names_json, ensure_ascii=True)})
result = {{'ok': False}}
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    for name in names:
        unreal.SystemLibrary.execute_console_command(world, f'{{name}} {level}')
    values = {{}}
    for name in names:
        values[name] = int(unreal.SystemLibrary.get_console_variable_int_value(name))
    result['values'] = values
    result['all_match'] = all(v == {level} for v in values.values())
    result['ok'] = True
_result = result
"""
        result = self.ue_exec(code, timeout_seconds=25.0)
        return result if isinstance(result, dict) else {"ok": False}

    def _start_capture(self) -> None:
        trace_path = self.trace_path.as_posix()
        code = f"""
import unreal
world = unreal.EditorLevelLibrary.get_game_world()
cmds = [
    'CsvProfile Start',
    'Trace.File {trace_path} {TRACE_CHANNELS}',
    'Trace.Bookmark CaptureStart',
]
if world:
    for cmd in cmds:
        unreal.SystemLibrary.execute_console_command(world, cmd)
_result = {{'ok': bool(world), 'cmds': cmds}}
"""
        self.ue_exec(code, timeout_seconds=30.0)

    def _stop_capture(self) -> None:
        code = """
import unreal
world = unreal.EditorLevelLibrary.get_game_world()
cmds = [
    'Trace.Bookmark CaptureStop',
    'Trace.Stop',
    'CsvProfile Stop',
]
if world:
    for cmd in cmds:
        unreal.SystemLibrary.execute_console_command(world, cmd)
_result = {'ok': bool(world), 'cmds': cmds}
"""
        self.ue_exec(code, timeout_seconds=30.0)

    def _finish_shift_and_cleanup(self) -> None:
        self.ue_exec(
            """
import unreal
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    gm = unreal.GameplayStatics.get_game_mode(world)
    if gm:
        try:
            gm.call_method('SetNightShiftEndDelayForTests', (0.0,))
        except Exception:
            pass
        try:
            gm.call_method('NotifyNightShiftFinished', ())
        except Exception:
            pass
_result = {'ok': True}
""",
            timeout_seconds=30.0,
        )

    def _find_latest_csv(self, started_epoch: float) -> Path:
        csv_dir = self.project_root / "Saved" / "Profiling" / "CSV"
        if not csv_dir.is_dir():
            raise RuntimeError(f"CSV output directory missing: {csv_dir}")

        candidates = [p for p in csv_dir.glob("*.csv") if p.stat().st_mtime >= started_epoch - 1.0]
        if not candidates:
            candidates = list(csv_dir.glob("*.csv"))
        if not candidates:
            raise RuntimeError("No CSV file generated by CsvProfile")

        return max(candidates, key=lambda p: p.stat().st_mtime)

    @staticmethod
    def _to_float(row: dict[str, str], key: str) -> float | None:
        value = row.get(key)
        if value is None or value == "":
            return None
        try:
            return float(value)
        except Exception:
            return None

    def _parse_csv(self, csv_path: Path) -> dict[str, Any]:
        frames: list[dict[str, float | int]] = []
        last_error: Exception | None = None
        for _ in range(20):
            try:
                with csv_path.open("r", encoding="utf-8", newline="") as handle:
                    reader = csv.DictReader(handle)
                    for index, row in enumerate(reader, start=1):
                        frame_ms = self._to_float(row, "FrameTime")
                        if frame_ms is None:
                            continue
                        gt = self._to_float(row, "GameThreadTime") or 0.0
                        rt = self._to_float(row, "RenderThreadTime") or 0.0
                        gpu = self._to_float(row, "GPUTime") or 0.0
                        frames.append(
                            {
                                "frame_index": index,
                                "frame_ms": frame_ms,
                                "gt_ms": gt,
                                "rt_ms": rt,
                                "gpu_ms": gpu,
                            }
                        )
                last_error = None
                break
            except PermissionError as exc:
                last_error = exc
                time.sleep(0.25)
        if last_error is not None:
            raise last_error

        if not frames:
            raise RuntimeError("CSV parse produced zero frame rows")

        threshold = self.thresholds.max_allowed_frame_ms
        spikes = [f for f in frames if float(f["frame_ms"]) > threshold]

        windows: list[list[dict[str, float | int]]] = []
        current: list[dict[str, float | int]] = []
        for item in spikes:
            if not current:
                current = [item]
                continue
            if int(item["frame_index"]) == int(current[-1]["frame_index"]) + 1:
                current.append(item)
            else:
                windows.append(current)
                current = [item]
        if current:
            windows.append(current)

        summarized_windows: list[dict[str, Any]] = []
        for window in windows:
            max_frame = max(float(f["frame_ms"]) for f in window)
            max_gt = max(float(f["gt_ms"]) for f in window)
            max_rt = max(float(f["rt_ms"]) for f in window)
            max_gpu = max(float(f["gpu_ms"]) for f in window)
            dominant = max(("GameThread", max_gt), ("RenderThread", max_rt), ("GPU", max_gpu), key=lambda pair: pair[1])[0]
            summarized_windows.append(
                {
                    "start_frame_index": int(window[0]["frame_index"]),
                    "end_frame_index": int(window[-1]["frame_index"]),
                    "length_frames": len(window),
                    "max_frame_ms": round(max_frame, 4),
                    "max_game_thread_ms": round(max_gt, 4),
                    "max_render_thread_ms": round(max_rt, 4),
                    "max_gpu_ms": round(max_gpu, 4),
                    "dominant": dominant,
                }
            )

        summarized_windows.sort(key=lambda item: item["max_frame_ms"], reverse=True)

        max_frame = max(float(f["frame_ms"]) for f in frames)
        return {
            "frame_count": len(frames),
            "spike_count_over_threshold": len(spikes),
            "max_frame_ms": round(max_frame, 4),
            "failing_windows": summarized_windows,
        }

    def _build_recommendations(self, metrics: dict[str, Any]) -> list[str]:
        windows = metrics.get("failing_windows", [])
        if not windows:
            return [
                "No frame exceeded 20ms in this run. Keep this as a baseline and repeat the same scenario after any optimization change.",
                "Capture one additional run focused on heavy patient-load moments to confirm stability under stress.",
            ]

        dominant_counts = Counter(window.get("dominant", "Unknown") for window in windows)
        recommendations: list[str] = []

        if dominant_counts.get("GPU", 0) >= max(dominant_counts.get("RenderThread", 0), dominant_counts.get("GameThread", 0)):
            recommendations.append(
                "Prioritize GPU cost reduction first: inspect shadowing, GI/reflections, translucency, and post-process passes in the trace for hitch windows."
            )

        if dominant_counts.get("RenderThread", 0) > 0:
            recommendations.append(
                "Investigate render-thread spikes: correlate failing windows with draw-call/material complexity and visibility/culling updates around active patient interactions."
            )

        if dominant_counts.get("GameThread", 0) > 0:
            recommendations.append(
                "Investigate game-thread spikes: correlate windows with NightShift spawn/pool/tick activity and heavy actor lifecycle events."
            )

        first_window = windows[0]
        if int(first_window.get("start_frame_index", 99999)) <= 5:
            recommendations.append(
                "Earliest captured frames still spike; increase pre-capture stabilization slightly or add explicit warmup movement before starting capture."
            )

        recommendations.append(
            "For each top failing window, open the generated .utrace in Unreal Insights and validate whether GT/RT/GPU dominance matches CSV attribution before deciding concrete optimization tasks."
        )

        return recommendations[:5]

    def _write_analysis(self, summary: dict[str, Any]) -> None:
        thresholds = summary["thresholds"]
        metrics = summary["metrics"]
        windows = metrics.get("failing_windows", [])

        lines = [
            "# NightShift Performance Analysis",
            "",
            f"- Run ID: `{summary['run_id']}`",
            f"- Selected NightShift: `{summary['selected_nightshift']}`",
            f"- Map: `{summary['map']}`",
            f"- Target FPS: `{thresholds['target_fps']}`",
            f"- Max allowed frame time: `{thresholds['max_allowed_frame_ms']}ms`",
            f"- Quality target: `{summary['quality_target']['label']}` (level `{summary['quality_target']['level']}`)",
            f"- Quality target valid: `{summary['quality']['all_match']}`",
            f"- Overall pass: `{summary['overall_pass']}`",
            "",
            "## Metrics",
            "",
            f"- Frame count: `{metrics['frame_count']}`",
            f"- Spikes > {thresholds['max_allowed_frame_ms']}ms: `{metrics['spike_count_over_threshold']}`",
            f"- Max frame time: `{metrics['max_frame_ms']}ms`",
            "",
            "## Top Failing Windows",
            "",
        ]

        if not windows:
            lines.append("- None")
        else:
            for item in windows[:5]:
                lines.append(
                    "- "
                    f"Frames {item['start_frame_index']}-{item['end_frame_index']} "
                    f"(len={item['length_frames']}), max={item['max_frame_ms']}ms, "
                    f"GT={item['max_game_thread_ms']}ms, RT={item['max_render_thread_ms']}ms, "
                    f"GPU={item['max_gpu_ms']}ms, dominant={item['dominant']}"
                )

        lines.extend(
            [
                "",
                "## Recommendations",
                "",
            ]
        )
        for rec in summary["recommendations"]:
            lines.append(f"- {rec}")

        self.analysis_path.write_text("\n".join(lines) + "\n", encoding="utf-8")

    def run(self) -> dict[str, Any]:
        started_at = datetime.now(timezone.utc).isoformat()
        snapshots: list[dict[str, Any]] = []
        capture_started_epoch = 0.0
        selected = None
        quality = None
        hospital_wait = None

        self.log("Pinging Unreal bridge...")
        bridge_info = self.bridge.ping()

        try:
            self.log("Setting up Hub session...")
            hub_wait = self._setup_session()
            if not hub_wait.get("ok"):
                raise RuntimeError(json.dumps(hub_wait, ensure_ascii=True))

            snapshots.append({"label": "hub_ready", "state": hub_wait.get("last", {})})

            self.log("Selecting first offered NightShift...")
            selected = self._select_first_nightshift()
            if not selected.get("ok"):
                raise RuntimeError(f"Failed NightShift selection: {json.dumps(selected, ensure_ascii=True)}")

            hospital_wait = self._wait_for_condition(
                "hospital_in_nightshift",
                timeout_seconds=45.0,
                poll_seconds=0.2,
                predicate=self._is_hospital_nightshift,
            )
            if not hospital_wait.get("ok"):
                raise RuntimeError(json.dumps(hospital_wait, ensure_ascii=True))
            snapshots.append({"label": "hospital_ready", "state": hospital_wait.get("last", {})})

            self.log(f"Applying quality preset '{self.quality_label}' (level={self.quality_level}) and validating CVar values...")
            quality = self._apply_quality_and_validate()
            if not quality.get("ok"):
                raise RuntimeError(f"Failed to apply quality preset: {json.dumps(quality, ensure_ascii=True)}")
            if not quality.get("all_match"):
                raise RuntimeError(f"Quality preset validation failed: {json.dumps(quality, ensure_ascii=True)}")

            self.log(f"Stabilization wait: {self.thresholds.pre_capture_stabilization_seconds:.1f}s")
            time.sleep(self.thresholds.pre_capture_stabilization_seconds)

            self.log("Starting CSV + Trace capture...")
            capture_started_epoch = time.time()
            self._start_capture()

            sample_count = max(1, int(self.thresholds.capture_duration_seconds))
            for i in range(sample_count):
                time.sleep(1.0)
                if i % 2 == 0:
                    snapshots.append({"label": f"capture_t{i+1}", "state": self._query_state()})

            self.log("Stopping capture...")
            self._stop_capture()
            started_wait = time.time()
            while time.time() - started_wait < 10.0:
                if self.trace_path.is_file():
                    break
                time.sleep(0.2)
            if not self.trace_path.is_file():
                raise RuntimeError(f"Trace file not found: {self.trace_path}")

            csv_path = self._find_latest_csv(capture_started_epoch)
            self.log(f"Parsing CSV: {csv_path}")
            metrics = self._parse_csv(csv_path)
            recommendations = self._build_recommendations(metrics)

            summary = {
                "run_id": self.run_id,
                "started_at": started_at,
                "ended_at": datetime.now(timezone.utc).isoformat(),
                "map": "Hospital1",
                "selected_nightshift": selected.get("selected"),
                "bridge": bridge_info,
                "thresholds": {
                    "target_fps": self.thresholds.target_fps,
                    "target_frame_ms": round(1000.0 / self.thresholds.target_fps, 4),
                    "max_allowed_frame_ms": self.thresholds.max_allowed_frame_ms,
                    "pre_capture_stabilization_seconds": self.thresholds.pre_capture_stabilization_seconds,
                    "capture_duration_seconds": self.thresholds.capture_duration_seconds,
                },
                "quality_target": {
                    "label": self.quality_label,
                    "level": self.quality_level,
                },
                "quality": quality,
                "trace_file": str(self.trace_path),
                "csv_file": str(csv_path),
                "metrics": metrics,
                "pass_target_60fps": metrics["max_frame_ms"] <= (1000.0 / self.thresholds.target_fps),
                "pass_no_frame_over_20ms": metrics["spike_count_over_threshold"] == 0,
                "overall_pass": metrics["max_frame_ms"] <= (1000.0 / self.thresholds.target_fps)
                and metrics["spike_count_over_threshold"] == 0,
                "recommendations": recommendations,
                "snapshots": snapshots,
            }

            self.summary_path.write_text(json.dumps(summary, indent=2, ensure_ascii=True), encoding="utf-8")
            self._write_analysis(summary)
            return summary

        except Exception as exc:
            failure = {
                "run_id": self.run_id,
                "started_at": started_at,
                "ended_at": datetime.now(timezone.utc).isoformat(),
                "error": str(exc),
                "traceback": traceback.format_exc(limit=10),
                "selected_nightshift": (selected or {}).get("selected"),
                "quality": quality,
                "hospital_wait": hospital_wait,
                "trace_file": str(self.trace_path),
                "capture_started_epoch": capture_started_epoch,
                "snapshots": snapshots,
            }
            self.summary_path.write_text(json.dumps(failure, indent=2, ensure_ascii=True), encoding="utf-8")
            raise
        finally:
            try:
                self._finish_shift_and_cleanup()
            except Exception:
                pass
            try:
                self._stop_pie()
            except Exception:
                pass


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Run one NightShift performance profile pass.")
    parser.add_argument("--project-root", default=".", help="Project root path")
    parser.add_argument(
        "--output-root",
        default="Saved/TestReports/nightshift-performance-steamdeck-high",
        help="Output root (run folder will be created inside)",
    )
    parser.add_argument("--capture-seconds", type=float, default=20.0, help="Capture duration in seconds")
    parser.add_argument(
        "--stabilization-seconds",
        type=float,
        default=3.0,
        help="Delay in Hospital1 before starting capture",
    )
    parser.add_argument("--quality-level", type=int, default=2, help="Scalability level for sg.*Quality (0..4)")
    parser.add_argument("--quality-label", default="High", help="Quality label for reports (e.g., High, Cinematic)")
    parser.add_argument("--quiet", action="store_true", help="Reduce console output")
    return parser.parse_args(argv)


def main(argv: list[str]) -> int:
    args = parse_args(argv)
    project_root = Path(args.project_root).resolve()
    output_root = Path(args.output_root)
    if not output_root.is_absolute():
        output_root = (project_root / output_root).resolve()
    output_root.mkdir(parents=True, exist_ok=True)

    thresholds = PerfThresholds(
        pre_capture_stabilization_seconds=max(0.0, float(args.stabilization_seconds)),
        capture_duration_seconds=max(1.0, float(args.capture_seconds)),
    )

    runner = NightShiftPerfRunner(
        project_root=project_root,
        output_root=output_root,
        thresholds=thresholds,
        quality_level=args.quality_level,
        quality_label=args.quality_label,
        verbose=not args.quiet,
    )

    try:
        summary = runner.run()
        print(f"Summary: {runner.summary_path}")
        print(f"Analysis: {runner.analysis_path}")
        print(f"Overall pass: {summary.get('overall_pass')}")
        return 0
    except Exception as exc:
        print(f"Run failed: {exc}", file=sys.stderr)
        print(f"Failure summary: {runner.summary_path}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
