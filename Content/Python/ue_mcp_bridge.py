import contextlib
import io
import json
import os
import queue
import threading
import traceback
import uuid
import warnings
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import unreal


BRIDGE_VERSION = "0.1.0"
DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 9876
CONFIG_DIR_NAME = "UnrealPythonMCP"
CONFIG_FILE_NAME = "bridge_config.json"
MAX_ITEMS = 64
MAX_DEPTH = 4

_BRIDGE_INSTANCE = None


def _log(message):
    unreal.log("[UE-MCP] {}".format(message))


def _warn(message):
    unreal.log_warning("[UE-MCP] {}".format(message))


def _error(message):
    unreal.log_error("[UE-MCP] {}".format(message))


def _config_file_path():
    saved_dir = unreal.Paths.project_saved_dir()
    config_dir = os.path.join(saved_dir, CONFIG_DIR_NAME)
    os.makedirs(config_dir, exist_ok=True)
    return os.path.join(config_dir, CONFIG_FILE_NAME)


def _read_json_file(path):
    if not os.path.isfile(path):
        return {}
    try:
        with open(path, "r", encoding="utf-8") as handle:
            data = json.load(handle)
            if isinstance(data, dict):
                return data
    except Exception:
        _warn("Unable to read config file at {}".format(path))
    return {}


def _write_json_file(path, data):
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=2)


def _sanitize_config(raw_config):
    config = dict(raw_config or {})
    config["host"] = str(config.get("host") or DEFAULT_HOST)

    port_value = config.get("port", DEFAULT_PORT)
    try:
        config["port"] = int(port_value)
    except Exception:
        config["port"] = DEFAULT_PORT

    if config["port"] < 1 or config["port"] > 65535:
        config["port"] = DEFAULT_PORT

    token_value = config.get("token")
    if not token_value:
        token_value = uuid.uuid4().hex
    config["token"] = str(token_value)
    return config


def _resolve_config():
    config_path = _config_file_path()
    file_config = _read_json_file(config_path)

    merged = dict(file_config)
    merged["host"] = os.getenv("UE_MCP_BRIDGE_HOST", merged.get("host", DEFAULT_HOST))
    merged["port"] = os.getenv("UE_MCP_BRIDGE_PORT", merged.get("port", DEFAULT_PORT))
    merged["token"] = os.getenv("UE_MCP_BRIDGE_TOKEN", merged.get("token"))

    config = _sanitize_config(merged)
    _write_json_file(config_path, config)
    return config, config_path


def _safe_serialize(value, depth=0):
    if depth > MAX_DEPTH:
        return "<max-depth>"

    if value is None or isinstance(value, (bool, int, float, str)):
        return value

    if isinstance(value, bytes):
        return value.decode("utf-8", errors="replace")

    if isinstance(value, (list, tuple, set)):
        result = []
        for item in list(value)[:MAX_ITEMS]:
            result.append(_safe_serialize(item, depth + 1))
        if len(value) > MAX_ITEMS:
            result.append("<truncated>")
        return result

    if isinstance(value, dict):
        result = {}
        items = list(value.items())[:MAX_ITEMS]
        for key, item in items:
            result[str(key)] = _safe_serialize(item, depth + 1)
        if len(value) > MAX_ITEMS:
            result["__truncated__"] = True
        return result

    try:
        if isinstance(value, unreal.Object):
            return {
                "__unreal_object__": True,
                "name": value.get_name(),
                "class": value.get_class().get_name() if value.get_class() else None,
                "path": value.get_path_name(),
            }
    except Exception:
        pass

    if hasattr(value, "x") and hasattr(value, "y") and hasattr(value, "z"):
        return {
            "x": getattr(value, "x"),
            "y": getattr(value, "y"),
            "z": getattr(value, "z"),
        }

    return repr(value)


def _resolve_unreal_symbol(path):
    target = unreal
    if not path:
        return target
    for part in str(path).split("."):
        if not part:
            continue
        target = getattr(target, part)
    return target


class _BridgeJob:
    def __init__(self, payload):
        self.payload = payload
        self.event = threading.Event()
        self.response = None


class UnrealPythonBridge:
    def __init__(self):
        self._config, self._config_path = _resolve_config()
        self._jobs = queue.Queue()
        self._server = None
        self._server_thread = None
        self._tick_handle = None
        self._started = False
        self._lock = threading.Lock()

    @property
    def config(self):
        return dict(self._config)

    def start(self):
        with self._lock:
            if self._started:
                return False

            host = self._config["host"]
            port = self._config["port"]
            token = self._config["token"]

            bridge = self

            class Handler(BaseHTTPRequestHandler):
                def log_message(self, fmt, *args):
                    return

                def _send_json(self, status_code, payload):
                    body = json.dumps(payload).encode("utf-8")
                    self.send_response(status_code)
                    self.send_header("Content-Type", "application/json")
                    self.send_header("Content-Length", str(len(body)))
                    self.end_headers()
                    self.wfile.write(body)

                def do_POST(self):
                    if self.path != "/rpc":
                        self._send_json(404, {"ok": False, "error": "not_found"})
                        return

                    if token:
                        auth_header = self.headers.get("Authorization", "")
                        expected = "Bearer {}".format(token)
                        if auth_header != expected:
                            self._send_json(401, {"ok": False, "error": "unauthorized"})
                            return

                    try:
                        content_length = int(self.headers.get("Content-Length", "0"))
                        body = self.rfile.read(content_length) if content_length > 0 else b"{}"
                        payload = json.loads(body.decode("utf-8"))
                    except Exception as exc:
                        self._send_json(400, {"ok": False, "error": "invalid_json", "detail": str(exc)})
                        return

                    timeout_seconds = float(payload.get("timeout_seconds", 30.0))
                    timeout_seconds = max(0.1, min(timeout_seconds, 300.0))

                    response = bridge.enqueue(payload, timeout_seconds=timeout_seconds)
                    self._send_json(200, response)

            try:
                self._server = ThreadingHTTPServer((host, port), Handler)
            except Exception as exc:
                _error("Failed to bind bridge server on {}:{} ({})".format(host, port, exc))
                return False

            self._tick_handle = unreal.register_slate_post_tick_callback(self._on_tick)
            self._server_thread = threading.Thread(target=self._server.serve_forever, name="UE-MCP-HTTP", daemon=True)
            self._server_thread.start()
            self._started = True

            _log("Bridge started on {}:{} (config: {})".format(host, port, self._config_path))
            _log("Bridge token loaded ({} chars).".format(len(token)))
            return True

    def stop(self):
        with self._lock:
            if not self._started:
                return

            if self._tick_handle is not None:
                try:
                    unreal.unregister_slate_post_tick_callback(self._tick_handle)
                except Exception:
                    pass
                self._tick_handle = None

            if self._server is not None:
                try:
                    self._server.shutdown()
                    self._server.server_close()
                except Exception:
                    pass
                self._server = None

            self._started = False
            _log("Bridge stopped.")

    def status(self):
        return {
            "started": self._started,
            "config": dict(self._config),
            "config_path": self._config_path,
            "queue_size": self._jobs.qsize(),
            "version": BRIDGE_VERSION,
        }

    def enqueue(self, payload, timeout_seconds=30.0):
        if not self._started:
            return {"ok": False, "error": "bridge_not_started"}

        job = _BridgeJob(payload)
        self._jobs.put(job)

        if not job.event.wait(timeout_seconds):
            return {"ok": False, "error": "request_timeout"}

        if job.response is None:
            return {"ok": False, "error": "empty_response"}
        return job.response

    def _on_tick(self, _delta_seconds):
        processed = 0
        while processed < 8:
            try:
                job = self._jobs.get_nowait()
            except queue.Empty:
                return

            job.response = self._execute(job.payload)
            job.event.set()
            processed += 1

    def _execute(self, payload):
        try:
            action = payload.get("action")
            if action == "ping":
                return self._action_ping()
            if action == "exec":
                return self._action_exec(payload)
            if action == "call":
                return self._action_call(payload)
            if action == "introspect":
                return self._action_introspect(payload)
            return {"ok": False, "error": "unsupported_action", "action": action}
        except Exception as exc:
            return {
                "ok": False,
                "error": "execution_error",
                "message": str(exc),
                "traceback": traceback.format_exc(limit=8),
            }

    def _action_ping(self):
        return {
            "ok": True,
            "result": {
                "bridge_version": BRIDGE_VERSION,
                "engine_version": unreal.SystemLibrary.get_engine_version(),
                "project_file": unreal.Paths.get_project_file_path(),
                "project_dir": unreal.Paths.project_dir(),
            },
        }

    def _action_exec(self, payload):
        code = payload.get("code")
        if not isinstance(code, str) or not code.strip():
            return {"ok": False, "error": "missing_code"}

        local_scope = payload.get("locals", {})
        if not isinstance(local_scope, dict):
            return {"ok": False, "error": "locals_must_be_object"}

        local_scope = dict(local_scope)
        local_scope["unreal"] = unreal

        stdout_buffer = io.StringIO()
        stderr_buffer = io.StringIO()

        with contextlib.redirect_stdout(stdout_buffer), contextlib.redirect_stderr(stderr_buffer):
            # Many editor automation snippets still rely on deprecated UE Python aliases.
            # Suppress DeprecationWarning noise in logs while snippets are migrated.
            with warnings.catch_warnings():
                warnings.simplefilter("ignore", DeprecationWarning)
                exec(code, {"unreal": unreal, "__builtins__": __builtins__}, local_scope)

        return {
            "ok": True,
            "result": _safe_serialize(local_scope.get("_result")),
            "stdout": stdout_buffer.getvalue(),
            "stderr": stderr_buffer.getvalue(),
        }

    def _action_call(self, payload):
        callable_path = payload.get("callable_path")
        if not isinstance(callable_path, str) or not callable_path.strip():
            return {"ok": False, "error": "missing_callable_path"}

        args = payload.get("args", [])
        kwargs = payload.get("kwargs", {})

        if not isinstance(args, list):
            return {"ok": False, "error": "args_must_be_array"}
        if not isinstance(kwargs, dict):
            return {"ok": False, "error": "kwargs_must_be_object"}

        callable_obj = _resolve_unreal_symbol(callable_path)
        if not callable(callable_obj):
            return {"ok": False, "error": "symbol_not_callable", "callable_path": callable_path}

        result = callable_obj(*args, **kwargs)
        return {"ok": True, "result": _safe_serialize(result)}

    def _action_introspect(self, payload):
        object_path = payload.get("object_path", "unreal")
        include_private = bool(payload.get("include_private", False))

        target = _resolve_unreal_symbol(object_path if object_path != "unreal" else "")
        members = []
        for name in dir(target):
            if not include_private and name.startswith("_"):
                continue
            try:
                value = getattr(target, name)
            except Exception:
                continue

            entry = {
                "name": name,
                "kind": "callable" if callable(value) else "attribute",
            }
            doc = getattr(value, "__doc__", None)
            if isinstance(doc, str) and doc.strip():
                entry["doc"] = doc.strip().splitlines()[0][:180]
            members.append(entry)

            if len(members) >= 512:
                break

        return {
            "ok": True,
            "result": {
                "object_path": object_path,
                "member_count": len(members),
                "members": members,
            },
        }


def start_bridge():
    global _BRIDGE_INSTANCE
    if _BRIDGE_INSTANCE is None:
        _BRIDGE_INSTANCE = UnrealPythonBridge()
    started = _BRIDGE_INSTANCE.start()
    return {"started": started, "status": _BRIDGE_INSTANCE.status()}


def stop_bridge():
    global _BRIDGE_INSTANCE
    if _BRIDGE_INSTANCE is None:
        return {"stopped": False, "reason": "not_initialized"}
    _BRIDGE_INSTANCE.stop()
    return {"stopped": True}


def get_bridge_status():
    if _BRIDGE_INSTANCE is None:
        return {"started": False, "reason": "not_initialized"}
    return _BRIDGE_INSTANCE.status()
