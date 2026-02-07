#!/usr/bin/env python3
import argparse
import json
import os
import sys
import traceback
import urllib.error
import urllib.request
from pathlib import Path


SERVER_NAME = "unreal-python-mcp"
SERVER_VERSION = "0.1.0"
PROTOCOL_VERSION = "2024-11-05"
DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 9876


def _stderr(message):
    print(message, file=sys.stderr, flush=True)


class UnrealBridgeClient:
    def __init__(self, project_root=None):
        self.project_root = Path(project_root).resolve() if project_root else Path(__file__).resolve().parents[2]
        self.config_path = self._resolve_config_path()
        self.config = self._load_config()

    def _resolve_config_path(self):
        override = os.getenv("UE_MCP_BRIDGE_CONFIG")
        if override:
            return Path(override).resolve()
        return self.project_root / "Saved" / "UnrealPythonMCP" / "bridge_config.json"

    def _load_config(self):
        config = {}
        if self.config_path.is_file():
            try:
                config = json.loads(self.config_path.read_text(encoding="utf-8"))
                if not isinstance(config, dict):
                    config = {}
            except Exception:
                config = {}

        host = os.getenv("UE_MCP_BRIDGE_HOST", config.get("host", DEFAULT_HOST))
        port = os.getenv("UE_MCP_BRIDGE_PORT", config.get("port", DEFAULT_PORT))
        token = os.getenv("UE_MCP_BRIDGE_TOKEN", config.get("token", ""))

        try:
            port = int(port)
        except Exception:
            port = DEFAULT_PORT

        if port < 1 or port > 65535:
            port = DEFAULT_PORT

        return {
            "host": str(host),
            "port": port,
            "token": str(token),
            "config_path": str(self.config_path),
            "project_root": str(self.project_root),
        }

    def call_bridge(self, payload, timeout_seconds=30.0):
        host = self.config["host"]
        port = self.config["port"]
        token = self.config["token"]
        url = "http://{}:{}/rpc".format(host, port)

        body = json.dumps(payload).encode("utf-8")
        req = urllib.request.Request(url=url, data=body, method="POST")
        req.add_header("Content-Type", "application/json")
        req.add_header("Content-Length", str(len(body)))
        if token:
            req.add_header("Authorization", "Bearer {}".format(token))

        try:
            with urllib.request.urlopen(req, timeout=max(0.5, float(timeout_seconds) + 3.0)) as response:
                text = response.read().decode("utf-8")
                data = json.loads(text)
                if isinstance(data, dict):
                    return data
                return {"ok": False, "error": "bridge_invalid_response", "raw": text}
        except urllib.error.HTTPError as exc:
            details = ""
            try:
                details = exc.read().decode("utf-8")
            except Exception:
                details = str(exc)
            return {"ok": False, "error": "bridge_http_error", "status": exc.code, "detail": details}
        except urllib.error.URLError as exc:
            return {"ok": False, "error": "bridge_unreachable", "detail": str(exc)}
        except Exception as exc:
            return {"ok": False, "error": "bridge_call_failed", "detail": str(exc)}


class MCPServer:
    def __init__(self, bridge_client):
        self.bridge = bridge_client
        self.shutdown_requested = False
        self.exit_requested = False
        self.wire_mode = None

    @staticmethod
    def _tool_result_payload(result, is_error=False):
        text = json.dumps(result, indent=2, ensure_ascii=True)
        return {
            "content": [{"type": "text", "text": text}],
            "structuredContent": result,
            "isError": bool(is_error),
        }

    def _tools(self):
        return [
            {
                "name": "ue_ping",
                "description": "Checks connectivity with the Unreal Python bridge running in the editor.",
                "inputSchema": {
                    "type": "object",
                    "properties": {
                        "timeout_seconds": {"type": "number", "minimum": 0.1, "maximum": 300.0}
                    },
                },
            },
            {
                "name": "ue_exec_python",
                "description": "Executes arbitrary Python code inside Unreal Editor. Set `_result` in code to return a value.",
                "inputSchema": {
                    "type": "object",
                    "properties": {
                        "code": {"type": "string"},
                        "locals": {"type": "object"},
                        "timeout_seconds": {"type": "number", "minimum": 0.1, "maximum": 300.0},
                    },
                    "required": ["code"],
                },
            },
            {
                "name": "ue_call",
                "description": "Calls a symbol from the `unreal` Python module by dot path, for example `EditorLevelLibrary.get_selected_level_actors`.",
                "inputSchema": {
                    "type": "object",
                    "properties": {
                        "callable_path": {"type": "string"},
                        "args": {"type": "array"},
                        "kwargs": {"type": "object"},
                        "timeout_seconds": {"type": "number", "minimum": 0.1, "maximum": 300.0},
                    },
                    "required": ["callable_path"],
                },
            },
            {
                "name": "ue_introspect",
                "description": "Lists members for a module/object path under `unreal` to discover callable APIs at runtime.",
                "inputSchema": {
                    "type": "object",
                    "properties": {
                        "object_path": {"type": "string"},
                        "include_private": {"type": "boolean"},
                        "timeout_seconds": {"type": "number", "minimum": 0.1, "maximum": 300.0},
                    },
                },
            },
            {
                "name": "ue_bridge_config",
                "description": "Returns current bridge configuration used by this MCP server.",
                "inputSchema": {"type": "object", "properties": {}},
            },
        ]

    def _handle_tool_call(self, params):
        name = params.get("name")
        args = params.get("arguments", {})
        if not isinstance(args, dict):
            args = {}

        timeout_seconds = args.get("timeout_seconds", 30.0)
        try:
            timeout_seconds = float(timeout_seconds)
        except Exception:
            timeout_seconds = 30.0
        timeout_seconds = max(0.1, min(timeout_seconds, 300.0))

        if name == "ue_ping":
            result = self.bridge.call_bridge(
                {"action": "ping", "timeout_seconds": timeout_seconds},
                timeout_seconds=timeout_seconds,
            )
            return self._tool_result_payload(result, is_error=not result.get("ok", False))

        if name == "ue_exec_python":
            payload = {
                "action": "exec",
                "code": args.get("code", ""),
                "locals": args.get("locals", {}),
                "timeout_seconds": timeout_seconds,
            }
            result = self.bridge.call_bridge(payload, timeout_seconds=timeout_seconds)
            return self._tool_result_payload(result, is_error=not result.get("ok", False))

        if name == "ue_call":
            payload = {
                "action": "call",
                "callable_path": args.get("callable_path", ""),
                "args": args.get("args", []),
                "kwargs": args.get("kwargs", {}),
                "timeout_seconds": timeout_seconds,
            }
            result = self.bridge.call_bridge(payload, timeout_seconds=timeout_seconds)
            return self._tool_result_payload(result, is_error=not result.get("ok", False))

        if name == "ue_introspect":
            payload = {
                "action": "introspect",
                "object_path": args.get("object_path", "unreal"),
                "include_private": bool(args.get("include_private", False)),
                "timeout_seconds": timeout_seconds,
            }
            result = self.bridge.call_bridge(payload, timeout_seconds=timeout_seconds)
            return self._tool_result_payload(result, is_error=not result.get("ok", False))

        if name == "ue_bridge_config":
            return self._tool_result_payload({"ok": True, "result": self.bridge.config}, is_error=False)

        return self._tool_result_payload(
            {"ok": False, "error": "unknown_tool", "tool_name": name},
            is_error=True,
        )

    def handle_jsonrpc(self, request):
        method = request.get("method")
        req_id = request.get("id")

        if method == "initialize":
            return {
                "jsonrpc": "2.0",
                "id": req_id,
                "result": {
                    "protocolVersion": PROTOCOL_VERSION,
                    "capabilities": {"tools": {}},
                    "serverInfo": {"name": SERVER_NAME, "version": SERVER_VERSION},
                },
            }

        if method == "notifications/initialized":
            return None

        if method == "tools/list":
            return {"jsonrpc": "2.0", "id": req_id, "result": {"tools": self._tools()}}

        if method == "tools/call":
            params = request.get("params", {})
            if not isinstance(params, dict):
                params = {}
            return {"jsonrpc": "2.0", "id": req_id, "result": self._handle_tool_call(params)}

        if method == "ping":
            return {"jsonrpc": "2.0", "id": req_id, "result": {}}

        if method == "shutdown":
            self.shutdown_requested = True
            return {"jsonrpc": "2.0", "id": req_id, "result": {}}

        if method == "exit":
            self.exit_requested = True
            return None

        return {
            "jsonrpc": "2.0",
            "id": req_id,
            "error": {"code": -32601, "message": "Method not found: {}".format(method)},
        }

    @staticmethod
    def _read_message(input_stream):
        # Support both JSONL framing (current MCP stdio default in many clients)
        # and legacy Content-Length framing.
        while True:
            first_line = input_stream.readline()
            if first_line == b"":
                return None, None
            if first_line in (b"\r\n", b"\n"):
                continue

            stripped = first_line.lstrip(b"\xef\xbb\xbf").strip()
            if stripped.startswith((b"{", b"[")):
                return json.loads(stripped.decode("utf-8")), "jsonl"

            headers = {}

            decoded_first = first_line.decode("utf-8", errors="replace").strip()
            if ":" in decoded_first:
                key, value = decoded_first.split(":", 1)
                headers[key.lower().strip()] = value.strip()

            while True:
                line = input_stream.readline()
                if line == b"":
                    return None, None
                if line in (b"\r\n", b"\n"):
                    break

                decoded = line.decode("utf-8", errors="replace").strip()
                if not decoded:
                    break
                if ":" not in decoded:
                    continue

                key, value = decoded.split(":", 1)
                headers[key.lower().strip()] = value.strip()

            if "content-length" not in headers:
                # Unknown framing line: continue reading until we find a known one.
                continue

            try:
                content_length = int(headers["content-length"])
            except Exception:
                continue

            if content_length <= 0:
                continue

            body = input_stream.read(content_length)
            if not body:
                return None, None
            return json.loads(body.decode("utf-8")), "content-length"

    @staticmethod
    def _write_message(output_stream, payload, wire_mode="content-length"):
        body = json.dumps(payload, ensure_ascii=True).encode("utf-8")
        if wire_mode == "jsonl":
            output_stream.write(body + b"\n")
        else:
            header = "Content-Length: {}\r\n\r\n".format(len(body)).encode("ascii")
            output_stream.write(header)
            output_stream.write(body)
        output_stream.flush()

    def run_stdio(self):
        input_stream = sys.stdin.buffer
        output_stream = sys.stdout.buffer

        while True:
            request, wire_mode = self._read_message(input_stream)
            if request is None:
                break
            if self.wire_mode is None and wire_mode:
                self.wire_mode = wire_mode

            try:
                response = self.handle_jsonrpc(request)
            except Exception as exc:
                req_id = request.get("id") if isinstance(request, dict) else None
                response = {
                    "jsonrpc": "2.0",
                    "id": req_id,
                    "error": {
                        "code": -32000,
                        "message": str(exc),
                        "data": traceback.format_exc(limit=8),
                    },
                }

            if response is not None:
                self._write_message(output_stream, response, wire_mode=self.wire_mode or "content-length")

            if self.exit_requested:
                break


def run_self_test(bridge):
    result = bridge.call_bridge({"action": "ping", "timeout_seconds": 5.0}, timeout_seconds=5.0)
    print(json.dumps(result, indent=2, ensure_ascii=True))
    return 0 if result.get("ok") else 1


def main():
    parser = argparse.ArgumentParser(description="MCP server forwarding tool calls to Unreal Python bridge.")
    parser.add_argument("--project-root", default=None, help="Unreal project root (defaults to repository root).")
    parser.add_argument("--self-test", action="store_true", help="Ping bridge and exit.")
    args = parser.parse_args()

    bridge = UnrealBridgeClient(project_root=args.project_root)
    if args.self_test:
        return run_self_test(bridge)

    server = MCPServer(bridge)
    _stderr("[{}] starting with config {}".format(SERVER_NAME, bridge.config))
    server.run_stdio()
    _stderr("[{}] stopped".format(SERVER_NAME))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
