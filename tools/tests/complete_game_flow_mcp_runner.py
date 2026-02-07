#!/usr/bin/env python3
"""
Hybrid MCP scenario runner for:
MCP.CompleteGameFlow.MainFlow
MCP.CompleteGameFlow.InvalidSelectionNoTravel
MCP.CompleteGameFlow.ReputationFailurePath
"""

from __future__ import annotations

import argparse
import json
import os
import sys
import time
import traceback
import urllib.error
import urllib.request
from dataclasses import dataclass, field
from datetime import datetime
from pathlib import Path
from typing import Any, Callable


HUB_MAP = "/Game/EmergencyRoom/Maps/HubMap"
MCP_TEST_ID_MAIN = "MCP.CompleteGameFlow.MainFlow"
MCP_TEST_ID_INVALID = "MCP.CompleteGameFlow.InvalidSelectionNoTravel"
MCP_TEST_ID_REP_FAIL = "MCP.CompleteGameFlow.ReputationFailurePath"


def utc_ts() -> str:
    return datetime.utcnow().strftime("%Y-%m-%dT%H:%M:%SZ")


def now_slug() -> str:
    return datetime.utcnow().strftime("%Y%m%d-%H%M%S")


class BridgeClient:
    def __init__(self, project_root: Path):
        config_path = project_root / "Saved" / "UnrealPythonMCP" / "bridge_config.json"
        if not config_path.is_file():
            raise RuntimeError(f"Bridge config not found: {config_path}")

        config = json.loads(config_path.read_text(encoding="utf-8"))
        self.host = str(config.get("host", "127.0.0.1"))
        self.port = int(config.get("port", 9876))
        self.token = str(config.get("token", ""))

    def rpc(self, payload: dict[str, Any], timeout_seconds: float = 30.0) -> dict[str, Any]:
        url = f"http://{self.host}:{self.port}/rpc"
        body = json.dumps(payload).encode("utf-8")

        req = urllib.request.Request(url=url, data=body, method="POST")
        req.add_header("Content-Type", "application/json")
        req.add_header("Content-Length", str(len(body)))
        if self.token:
            req.add_header("Authorization", f"Bearer {self.token}")

        try:
            with urllib.request.urlopen(req, timeout=max(1.0, timeout_seconds + 5.0)) as response:
                text = response.read().decode("utf-8")
                return json.loads(text)
        except urllib.error.HTTPError as exc:
            detail = ""
            try:
                detail = exc.read().decode("utf-8")
            except Exception:
                detail = str(exc)
            return {"ok": False, "error": "http_error", "status": exc.code, "detail": detail}
        except urllib.error.URLError as exc:
            return {"ok": False, "error": "url_error", "detail": str(exc)}
        except Exception as exc:
            return {"ok": False, "error": "rpc_error", "detail": str(exc)}

    def exec(self, code: str, timeout_seconds: float = 30.0) -> Any:
        payload = {
            "action": "exec",
            "code": code,
            "timeout_seconds": timeout_seconds,
        }
        response = self.rpc(payload, timeout_seconds=timeout_seconds)
        if not response.get("ok"):
            raise RuntimeError(f"UE exec failed: {json.dumps(response, ensure_ascii=True)}")
        return response.get("result")

    def ping(self) -> dict[str, Any]:
        response = self.rpc({"action": "ping", "timeout_seconds": 5.0}, timeout_seconds=5.0)
        if not response.get("ok"):
            raise RuntimeError(f"Bridge ping failed: {json.dumps(response, ensure_ascii=True)}")
        return response.get("result", {})


@dataclass
class CheckResult:
    name: str
    passed: bool
    details: dict[str, Any] = field(default_factory=dict)


@dataclass
class ScenarioResult:
    test_id: str
    run_index: int
    passed: bool = True
    started_at: str = field(default_factory=utc_ts)
    ended_at: str | None = None
    checks: list[CheckResult] = field(default_factory=list)
    errors: list[str] = field(default_factory=list)
    screenshots: list[str] = field(default_factory=list)
    snapshot_paths: list[str] = field(default_factory=list)
    notes: list[str] = field(default_factory=list)

    def add_check(self, name: str, passed: bool, details: dict[str, Any] | None = None) -> None:
        self.checks.append(CheckResult(name=name, passed=passed, details=details or {}))
        if not passed:
            self.passed = False

    def fail(self, message: str) -> None:
        self.errors.append(message)
        self.passed = False

    def finish(self) -> None:
        self.ended_at = utc_ts()

    def to_json(self) -> dict[str, Any]:
        return {
            "test_id": self.test_id,
            "run_index": self.run_index,
            "passed": self.passed,
            "started_at": self.started_at,
            "ended_at": self.ended_at,
            "checks": [
                {"name": c.name, "passed": c.passed, "details": c.details}
                for c in self.checks
            ],
            "errors": list(self.errors),
            "screenshots": list(self.screenshots),
            "snapshot_paths": list(self.snapshot_paths),
            "notes": list(self.notes),
        }


class CompleteGameFlowRunner:
    def __init__(self, project_root: Path, output_root: Path, flake_runs: int, verbose: bool = True):
        self.project_root = project_root
        self.output_root = output_root
        self.flake_runs = max(1, flake_runs)
        self.verbose = verbose
        self.bridge = BridgeClient(project_root)

        self.logs_dir = output_root / "logs"
        self.shots_dir = output_root / "screenshots"
        self.snapshots_dir = output_root / "snapshots"

        self.logs_dir.mkdir(parents=True, exist_ok=True)
        self.shots_dir.mkdir(parents=True, exist_ok=True)
        self.snapshots_dir.mkdir(parents=True, exist_ok=True)

        self.log_path = self.logs_dir / "mcp-scenario.log"
        self.log_file = self.log_path.open("a", encoding="utf-8")

    def close(self) -> None:
        try:
            self.log_file.close()
        except Exception:
            pass

    def log(self, message: str) -> None:
        line = f"[{utc_ts()}] {message}"
        self.log_file.write(line + "\n")
        self.log_file.flush()
        if self.verbose:
            print(line)

    def ue_exec(self, code: str, timeout_seconds: float = 30.0) -> Any:
        return self.bridge.exec(code=code, timeout_seconds=timeout_seconds)

    def wait_for_condition(
        self,
        name: str,
        timeout_seconds: float,
        poll_seconds: float,
        predicate: Callable[[], tuple[bool, dict[str, Any]]],
    ) -> dict[str, Any]:
        start = time.time()
        last_payload: dict[str, Any] = {}
        iterations = 0
        while True:
            iterations += 1
            ok, payload = predicate()
            last_payload = payload
            if ok:
                return {
                    "ok": True,
                    "name": name,
                    "iterations": iterations,
                    "elapsed_seconds": time.time() - start,
                    "last": last_payload,
                }

            if time.time() - start >= timeout_seconds:
                return {
                    "ok": False,
                    "name": name,
                    "iterations": iterations,
                    "elapsed_seconds": time.time() - start,
                    "last": last_payload,
                    "error": f"timeout waiting for {name}",
                }

            time.sleep(poll_seconds)

    def query_state(self) -> dict[str, Any]:
        code = """
import unreal
state = {}
world = unreal.EditorLevelLibrary.get_game_world()
if world is None:
    state["has_world"] = False
else:
    state["has_world"] = True
    state["world_name"] = world.get_name()
    gs = unreal.GameplayStatics.get_game_state(world)
    gm = unreal.GameplayStatics.get_game_mode(world)
    if gm:
        state["game_mode_class"] = gm.get_class().get_name()
    if gs:
        state["game_state_class"] = gs.get_class().get_name()
        try:
            run_phase = gs.call_method("GetRunPhase")
            state["run_phase_name"] = run_phase.name
            state["run_phase_value"] = run_phase.value
        except Exception as e:
            state["run_phase_error"] = str(e)
        for fn_name, key in [
            ("GetCurrentCycleIndex", "cycle_index"),
            ("GetNightShiftIndexInCycle", "night_shift_index"),
            ("GetCurrentCycleQuota", "cycle_quota"),
            ("GetRemainingTimeInNightShift", "remaining_time"),
            ("GetTotalRevenue", "total_revenue"),
            ("GetReputation", "reputation"),
            ("IsFinalMissionUnlocked", "final_mission_unlocked"),
            ("HasRunFailed", "run_failed"),
        ]:
            try:
                state[key] = gs.call_method(fn_name)
            except Exception:
                pass
        for prop_name, key in [
            ("night_shift_failed_by_reputation", "night_shift_failed_by_reputation"),
            ("reputation_locked_at_zero", "reputation_locked_at_zero"),
        ]:
            try:
                state[key] = gs.get_editor_property(prop_name)
            except Exception:
                pass
        offers = []
        try:
            offer_objects = gs.call_method("GetAvailableNextNightShifts")
            for obj in offer_objects:
                if obj:
                    offers.append(obj.get_name())
        except Exception:
            pass
        state["offers"] = offers
_result = state
"""
        result = self.ue_exec(code, timeout_seconds=30.0)
        return result if isinstance(result, dict) else {}

    def dump_world_snapshot(self, scenario: ScenarioResult, label: str) -> str:
        snapshot = {
            "captured_at": utc_ts(),
            "label": label,
            "state": self.query_state(),
        }
        path = self.snapshots_dir / f"{scenario.run_index:02d}-{scenario.test_id.replace('.', '_')}-{label}-{now_slug()}.json"
        path.write_text(json.dumps(snapshot, indent=2, ensure_ascii=True), encoding="utf-8")
        scenario.snapshot_paths.append(str(path))
        return str(path)

    def capture_screenshot(self, scenario: ScenarioResult, checkpoint: str) -> str:
        filename = f"{scenario.run_index:02d}-{scenario.test_id.replace('.', '_')}-{checkpoint}.png"
        path = self.shots_dir / filename
        path_str = str(path).replace("\\", "/")

        code = f"""
import unreal
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    unreal.SystemLibrary.execute_console_command(world, 'HighResShot 1280x720 filename="{path_str}"')
_result = {{"ok": bool(world), "world_name": world.get_name() if world else None}}
"""
        self.ue_exec(code, timeout_seconds=20.0)

        started = time.time()
        while time.time() - started < 10.0:
            if path.is_file():
                scenario.screenshots.append(str(path))
                return str(path)
            time.sleep(0.1)

        raise RuntimeError(f"screenshot was not created: {path}")

    def stop_pie(self) -> None:
        self.ue_exec(
            """
import unreal
try:
    unreal.EditorLevelLibrary.editor_end_play()
except Exception:
    pass
_result = {"ok": True}
""",
            timeout_seconds=20.0,
        )

    def load_hub_map(self) -> None:
        self.ue_exec(
            f"""
import unreal
ok = unreal.EditorLevelLibrary.load_level("{HUB_MAP}")
_result = {{"ok": bool(ok)}}
""",
            timeout_seconds=60.0,
        )

    def start_pie(self) -> None:
        self.ue_exec(
            """
import unreal
unreal.EditorLevelLibrary.editor_play_simulate()
_result = {"ok": True}
""",
            timeout_seconds=20.0,
        )

    def assert_actor_state(self, actor_name: str, expected_visible: bool | None = None) -> dict[str, Any]:
        code = f"""
import unreal
result = {{"ok": False, "actor_name": "{actor_name}"}}
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    found_actor = None
    all_actors = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
    for actor in all_actors:
        if actor and actor.get_name() == "{actor_name}":
            found_actor = actor
            break
    if found_actor:
        result["ok"] = True
        result["location"] = [found_actor.get_actor_location().x, found_actor.get_actor_location().y, found_actor.get_actor_location().z]
        result["hidden_in_game"] = found_actor.is_hidden()
_result = result
"""
        payload = self.ue_exec(code, timeout_seconds=25.0)
        if expected_visible is None:
            return payload
        if payload.get("ok") and "hidden_in_game" in payload:
            payload["assert_visible_ok"] = (not payload["hidden_in_game"]) == expected_visible
        else:
            payload["assert_visible_ok"] = False
        return payload

    def assert_widget_state(self, widget_name_contains: str) -> dict[str, Any]:
        # Minimal contract: introspection-based check. Not used as primary oracle.
        code = f"""
import unreal
result = {{"ok": False, "widget_name_contains": "{widget_name_contains}", "matches": []}}
try:
    world = unreal.EditorLevelLibrary.get_game_world()
    viewport_client = unreal.GameViewportClient.cast(unreal.EngineLibrary.get_game_viewport_client())
    if world and viewport_client:
        # no stable public API for full widget tree here; keep deterministic contract
        result["ok"] = True
except Exception as e:
    result["error"] = str(e)
_result = result
"""
        return self.ue_exec(code, timeout_seconds=20.0)

    def assert_gameplay_tag(self, tag_name: str) -> dict[str, Any]:
        # Contract: checks if Team ASC has the tag.
        code = f"""
import unreal
result = {{"ok": False, "tag": "{tag_name}"}}
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    gs = unreal.GameplayStatics.get_game_state(world)
    if gs:
        try:
            asc = gs.get_editor_property("team_asc")
            tag = unreal.GameplayTag()
            if tag.import_text('(TagName="{tag_name}")'):
                result["count"] = asc.get_gameplay_tag_count(tag)
                result["ok"] = True
        except Exception as e:
            result["error"] = str(e)
_result = result
"""
        return self.ue_exec(code, timeout_seconds=20.0)

    def export_test_report(self, data: dict[str, Any], path: Path) -> None:
        path.write_text(json.dumps(data, indent=2, ensure_ascii=True), encoding="utf-8")

    def apply_run_rules_override(self, override: dict[str, Any]) -> dict[str, Any]:
        payload = json.dumps(override, ensure_ascii=True)
        code = f"""
import json
import unreal
asset = unreal.load_asset('/Game/EmergencyRoom/Framework/DA_RunRules')
orig = {{}}
if asset:
    orig['night_shifts_per_cycle'] = int(asset.get_editor_property('night_shifts_per_cycle'))
    orig['max_cycles'] = int(asset.get_editor_property('max_cycles'))
    orig['default_cycle_quotas'] = list(asset.get_editor_property('default_cycle_quotas'))
    orig['fallback_cycle_quota_step'] = float(asset.get_editor_property('fallback_cycle_quota_step'))
    orig['night_shift_duration_seconds'] = float(asset.get_editor_property('night_shift_duration_seconds'))
    override = json.loads({json.dumps(payload, ensure_ascii=True)})
    for key, value in override.items():
        asset.set_editor_property(key, value)
_result = orig
"""
        original = self.ue_exec(code, timeout_seconds=25.0)
        if not isinstance(original, dict) or not original:
            raise RuntimeError("Failed to read/apply run rules override.")
        return original

    def restore_run_rules(self, original: dict[str, Any]) -> None:
        payload = json.dumps(original, ensure_ascii=True)
        code = f"""
import json
import unreal
asset = unreal.load_asset('/Game/EmergencyRoom/Framework/DA_RunRules')
if asset:
    original = json.loads({json.dumps(payload, ensure_ascii=True)})
    for key, value in original.items():
        asset.set_editor_property(key, value)
_result = {{"ok": True}}
"""
        self.ue_exec(code, timeout_seconds=25.0)

    def setup_clean_hub_session(self, scenario: ScenarioResult) -> None:
        self.stop_pie()
        self.load_hub_map()
        self.start_pie()

        wait = self.wait_for_condition(
            "PIE on HubMap in HUB phase",
            timeout_seconds=30.0,
            poll_seconds=0.2,
            predicate=lambda: self._is_hub_ready(),
        )
        scenario.add_check("setup_hub_ready", wait["ok"], wait)
        if not wait["ok"]:
            raise RuntimeError(wait.get("error", "hub setup timeout"))

    def _is_hub_ready(self) -> tuple[bool, dict[str, Any]]:
        state = self.query_state()
        ok = (
            state.get("has_world")
            and "HubMap" in str(state.get("world_name", ""))
            and str(state.get("run_phase_name", "")) == "HUB"
        )
        return ok, state

    def _is_hospital_night_shift(self) -> tuple[bool, dict[str, Any]]:
        state = self.query_state()
        ok = (
            state.get("has_world")
            and "Hospital1" in str(state.get("world_name", ""))
            and str(state.get("run_phase_name", "")) == "IN_NIGHT_SHIFT"
        )
        return ok, state

    def _is_hub_mission_final(self) -> tuple[bool, dict[str, Any]]:
        state = self.query_state()
        ok = (
            state.get("has_world")
            and "HubMap" in str(state.get("world_name", ""))
            and str(state.get("run_phase_name", "")) == "MISSION_FINAL"
        )
        return ok, state

    def _is_hub_phase(self) -> tuple[bool, dict[str, Any]]:
        state = self.query_state()
        ok = (
            state.get("has_world")
            and "HubMap" in str(state.get("world_name", ""))
            and str(state.get("run_phase_name", "")) == "HUB"
        )
        return ok, state

    def select_first_offered_nightshift(self) -> dict[str, Any]:
        code = """
import unreal
result = {"ok": False}
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    gs = unreal.GameplayStatics.get_game_state(world)
    gm = unreal.GameplayStatics.get_game_mode(world)
    if gs and gm:
        offers = gs.call_method("GetAvailableNextNightShifts")
        names = []
        selected = None
        for offer in offers:
            if offer:
                names.append(offer.get_name())
                if selected is None:
                    selected = offer
        result["offers"] = names
        if selected:
            gm.call_method("StartNightShiftFromSelection", (selected,))
            result["ok"] = True
            result["selected"] = selected.get_name()
_result = result
"""
        out = self.ue_exec(code, timeout_seconds=25.0)
        return out if isinstance(out, dict) else {"ok": False}

    def select_invalid_nightshift(self) -> dict[str, Any]:
        code = """
import unreal
result = {"ok": False}
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    gs = unreal.GameplayStatics.get_game_state(world)
    gm = unreal.GameplayStatics.get_game_mode(world)
    if gs and gm:
        offered = gs.call_method("GetAvailableNextNightShifts")
        offered_paths = set()
        offered_names = []
        for item in offered:
            if item:
                offered_paths.add(item.get_path_name())
                offered_names.append(item.get_name())

        registry = unreal.AssetRegistryHelpers.get_asset_registry()
        class_path = unreal.TopLevelAssetPath('/Script/LOD', 'EMRNightShiftDefinition')
        assets = registry.get_assets_by_class(class_path, True)

        invalid = None
        for asset_data in assets:
            candidate = asset_data.get_asset()
            if candidate and candidate.get_path_name() not in offered_paths:
                invalid = candidate
                break

        result["offered"] = offered_names
        result["invalid_name"] = invalid.get_name() if invalid else None
        if invalid:
            gm.call_method("StartNightShiftFromSelection", (invalid,))
            result["ok"] = True
_result = result
"""
        out = self.ue_exec(code, timeout_seconds=40.0)
        return out if isinstance(out, dict) else {"ok": False}

    def notify_nightshift_finished(self) -> dict[str, Any]:
        code = """
import unreal
result = {"ok": False}
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    gm = unreal.GameplayStatics.get_game_mode(world)
    if gm:
        try:
            gm.call_method("SetNightShiftEndDelayForTests", (0.0,))
        except Exception:
            pass
        gm.call_method("NotifyNightShiftFinished", ())
        result["ok"] = True
        result["gm_class"] = gm.get_class().get_name()
_result = result
"""
        out = self.ue_exec(code, timeout_seconds=25.0)
        return out if isinstance(out, dict) else {"ok": False}

    def force_reputation_failure(self) -> dict[str, Any]:
        code = """
import unreal
result = {"ok": False}
world = unreal.EditorLevelLibrary.get_game_world()
if world:
    gm = unreal.GameplayStatics.get_game_mode(world)
    gs = unreal.GameplayStatics.get_game_state(world)
    if gm and gs:
        try:
            gm.call_method("SetNightShiftEndDelayForTests", (0.0,))
        except Exception:
            pass
        gm.call_method("ForceNightShiftFailureByReputationForTests", ())
        result["ok"] = True
        try:
            result["failed"] = gs.get_editor_property("night_shift_failed_by_reputation")
            result["locked"] = gs.get_editor_property("reputation_locked_at_zero")
        except Exception:
            pass
_result = result
"""
        out = self.ue_exec(code, timeout_seconds=25.0)
        return out if isinstance(out, dict) else {"ok": False}

    def run_main_flow(self, run_index: int) -> ScenarioResult:
        scenario = ScenarioResult(test_id=MCP_TEST_ID_MAIN, run_index=run_index)
        original = None
        try:
            original = self.apply_run_rules_override(
                {
                    "night_shifts_per_cycle": 1,
                    "max_cycles": 1,
                    "default_cycle_quotas": [0.0],
                    "fallback_cycle_quota_step": 0.0,
                    "night_shift_duration_seconds": 30.0,
                }
            )
            self.setup_clean_hub_session(scenario)
            self.capture_screenshot(scenario, "hub_initial")

            selected = self.select_first_offered_nightshift()
            scenario.add_check("select_offered_nightshift", bool(selected.get("ok")), selected)
            if not selected.get("ok"):
                raise RuntimeError("Failed to select offered NightShift.")

            hospital_wait = self.wait_for_condition(
                "travel_to_hospital",
                timeout_seconds=30.0,
                poll_seconds=0.2,
                predicate=lambda: self._is_hospital_night_shift(),
            )
            scenario.add_check("travel_to_hospital", hospital_wait["ok"], hospital_wait)
            if not hospital_wait["ok"]:
                raise RuntimeError(hospital_wait.get("error", "Hospital travel timeout"))
            self.capture_screenshot(scenario, "hospital_after_travel")

            notify = self.notify_nightshift_finished()
            scenario.add_check("notify_nightshift_finished", bool(notify.get("ok")), notify)
            if not notify.get("ok"):
                raise RuntimeError("NotifyNightShiftFinished failed.")

            final_wait = self.wait_for_condition(
                "return_hub_mission_final",
                timeout_seconds=45.0,
                poll_seconds=0.2,
                predicate=lambda: self._is_hub_mission_final(),
            )
            scenario.add_check("return_hub_mission_final", final_wait["ok"], final_wait)
            if not final_wait["ok"]:
                raise RuntimeError(final_wait.get("error", "Final phase timeout"))

            self.capture_screenshot(scenario, "final_phase_reached")
        except Exception as exc:
            scenario.fail(str(exc))
            scenario.fail(traceback.format_exc(limit=6))
            self.dump_world_snapshot(scenario, "main_flow_failure")
        finally:
            try:
                self.stop_pie()
            except Exception as exc:
                scenario.fail(f"Failed to stop PIE: {exc}")
            if original:
                try:
                    self.restore_run_rules(original)
                except Exception as exc:
                    scenario.fail(f"Failed to restore run rules: {exc}")
            scenario.finish()
        return scenario

    def run_invalid_selection(self, run_index: int) -> ScenarioResult:
        scenario = ScenarioResult(test_id=MCP_TEST_ID_INVALID, run_index=run_index)
        original = None
        try:
            original = self.apply_run_rules_override(
                {
                    "night_shifts_per_cycle": 1,
                    "max_cycles": 1,
                    "default_cycle_quotas": [0.0],
                    "fallback_cycle_quota_step": 0.0,
                    "night_shift_duration_seconds": 30.0,
                }
            )
            self.setup_clean_hub_session(scenario)

            action = self.select_invalid_nightshift()
            scenario.add_check("select_invalid_nightshift", bool(action.get("ok")), action)
            if not action.get("ok"):
                raise RuntimeError("Could not find/select invalid NightShiftDefinition.")

            self.capture_screenshot(scenario, "negative_invalid_selection")

            no_travel_wait = self.wait_for_condition(
                "remain_on_hub_after_invalid_selection",
                timeout_seconds=6.0,
                poll_seconds=0.2,
                predicate=lambda: self._is_hub_phase(),
            )
            scenario.add_check("remain_hub_after_invalid", no_travel_wait["ok"], no_travel_wait)
            if not no_travel_wait["ok"]:
                raise RuntimeError(no_travel_wait.get("error", "Unexpected travel after invalid selection"))
        except Exception as exc:
            scenario.fail(str(exc))
            scenario.fail(traceback.format_exc(limit=6))
            self.dump_world_snapshot(scenario, "invalid_selection_failure")
        finally:
            try:
                self.stop_pie()
            except Exception as exc:
                scenario.fail(f"Failed to stop PIE: {exc}")
            if original:
                try:
                    self.restore_run_rules(original)
                except Exception as exc:
                    scenario.fail(f"Failed to restore run rules: {exc}")
            scenario.finish()
        return scenario

    def run_reputation_failure(self, run_index: int) -> ScenarioResult:
        scenario = ScenarioResult(test_id=MCP_TEST_ID_REP_FAIL, run_index=run_index)
        original = None
        try:
            original = self.apply_run_rules_override(
                {
                    "night_shifts_per_cycle": 2,
                    "max_cycles": 2,
                    "default_cycle_quotas": [0.0, 0.0],
                    "fallback_cycle_quota_step": 0.0,
                    "night_shift_duration_seconds": 30.0,
                }
            )
            self.setup_clean_hub_session(scenario)

            selected = self.select_first_offered_nightshift()
            scenario.add_check("select_offered_nightshift", bool(selected.get("ok")), selected)
            if not selected.get("ok"):
                raise RuntimeError("Failed to select offered NightShift.")

            hospital_wait = self.wait_for_condition(
                "travel_to_hospital",
                timeout_seconds=30.0,
                poll_seconds=0.2,
                predicate=lambda: self._is_hospital_night_shift(),
            )
            scenario.add_check("travel_to_hospital", hospital_wait["ok"], hospital_wait)
            if not hospital_wait["ok"]:
                raise RuntimeError(hospital_wait.get("error", "Hospital travel timeout"))

            forced = self.force_reputation_failure()
            scenario.add_check("force_reputation_failure_hook", bool(forced.get("ok")), forced)
            if not forced.get("ok"):
                raise RuntimeError("Failed to trigger reputation failure hook.")

            state_after_force = self.query_state()
            scenario.add_check(
                "reputation_failure_flags_set",
                bool(state_after_force.get("night_shift_failed_by_reputation")) and bool(state_after_force.get("reputation_locked_at_zero")),
                state_after_force,
            )
            self.capture_screenshot(scenario, "negative_reputation_failure")

            hub_wait = self.wait_for_condition(
                "return_hub_after_reputation_failure",
                timeout_seconds=45.0,
                poll_seconds=0.2,
                predicate=lambda: self._is_hub_phase(),
            )
            scenario.add_check("return_hub_after_reputation_failure", hub_wait["ok"], hub_wait)
            if not hub_wait["ok"]:
                raise RuntimeError(hub_wait.get("error", "Did not return to Hub after reputation failure"))
        except Exception as exc:
            scenario.fail(str(exc))
            scenario.fail(traceback.format_exc(limit=6))
            self.dump_world_snapshot(scenario, "reputation_failure")
        finally:
            try:
                self.stop_pie()
            except Exception as exc:
                scenario.fail(f"Failed to stop PIE: {exc}")
            if original:
                try:
                    self.restore_run_rules(original)
                except Exception as exc:
                    scenario.fail(f"Failed to restore run rules: {exc}")
            scenario.finish()
        return scenario

    def run_once(self, run_index: int) -> list[ScenarioResult]:
        self.log(f"Starting MCP scenario run #{run_index}")
        results = [
            self.run_main_flow(run_index),
            self.run_invalid_selection(run_index),
            self.run_reputation_failure(run_index),
        ]
        for item in results:
            self.log(f"{item.test_id} run#{run_index} => {'PASS' if item.passed else 'FAIL'}")
        return results


def aggregate_summary(all_results: list[ScenarioResult], flake_runs: int) -> dict[str, Any]:
    matrix: dict[str, dict[str, Any]] = {}
    for item in all_results:
        row = matrix.setdefault(
            item.test_id,
            {
                "test_id": item.test_id,
                "runs": 0,
                "passes": 0,
                "fails": 0,
                "run_indices_failed": [],
            },
        )
        row["runs"] += 1
        if item.passed:
            row["passes"] += 1
        else:
            row["fails"] += 1
            row["run_indices_failed"].append(item.run_index)

    overall_pass = all(r["fails"] == 0 for r in matrix.values())
    return {
        "generated_at": utc_ts(),
        "flake_runs_requested": flake_runs,
        "overall_pass": overall_pass,
        "matrix": list(matrix.values()),
        "results": [item.to_json() for item in all_results],
    }


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Run complete-game-flow MCP scenarios.")
    parser.add_argument("--project-root", required=True, help="Project root path.")
    parser.add_argument("--output", required=True, help="Output artifact root.")
    parser.add_argument("--flake-runs", type=int, default=3, help="Number of repeated runs.")
    parser.add_argument("--quiet", action="store_true", help="Reduce console output.")
    return parser.parse_args(argv)


def main(argv: list[str]) -> int:
    args = parse_args(argv)
    project_root = Path(args.project_root).resolve()
    output_root = Path(args.output).resolve()
    output_root.mkdir(parents=True, exist_ok=True)

    runner = CompleteGameFlowRunner(
        project_root=project_root,
        output_root=output_root,
        flake_runs=max(1, int(args.flake_runs)),
        verbose=not args.quiet,
    )

    try:
        ping = runner.bridge.ping()
        runner.log(f"Bridge connected: {json.dumps(ping, ensure_ascii=True)}")

        all_results: list[ScenarioResult] = []
        for run_index in range(1, runner.flake_runs + 1):
            batch = runner.run_once(run_index)
            all_results.extend(batch)
            run_path = output_root / f"run-{run_index}.json"
            run_payload = {
                "run_index": run_index,
                "generated_at": utc_ts(),
                "results": [item.to_json() for item in batch],
            }
            runner.export_test_report(run_payload, run_path)

        summary = aggregate_summary(all_results, runner.flake_runs)
        summary_path = output_root / "summary.json"
        runner.export_test_report(summary, summary_path)
        runner.log(f"Summary written: {summary_path}")

        if summary["overall_pass"]:
            runner.log("All MCP scenarios passed.")
            return 0
        runner.log("One or more MCP scenarios failed.")
        return 1
    except Exception as exc:
        fatal_path = output_root / "fatal-error.json"
        fatal_payload = {
            "generated_at": utc_ts(),
            "error": str(exc),
            "traceback": traceback.format_exc(),
        }
        fatal_path.write_text(json.dumps(fatal_payload, indent=2, ensure_ascii=True), encoding="utf-8")
        print(f"Fatal error: {exc}", file=sys.stderr)
        return 2
    finally:
        runner.close()


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
