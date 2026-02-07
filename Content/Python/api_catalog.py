import ast
import inspect
import json
import os
from datetime import datetime, timezone

import unreal


CONFIG_DIR_NAME = "UnrealPythonMCP"
CATALOG_FILE_NAME = "api_catalog.json"
MAX_DOC_CHARS = 240

_SCHEDULE_STATE = {"handle": None, "elapsed": 0.0, "delay": 0.0, "timeout": 0.0}


def _log(message):
    unreal.log("[UE-MCP][API] {}".format(message))


def _warn(message):
    unreal.log_warning("[UE-MCP][API] {}".format(message))


def _safe_doc_line(value):
    try:
        doc = getattr(value, "__doc__", None)
    except Exception:
        return None
    if not isinstance(doc, str):
        return None
    for line in doc.splitlines():
        stripped = line.strip()
        if stripped:
            return stripped[:MAX_DOC_CHARS]
    return None


def _safe_signature(value):
    try:
        return str(inspect.signature(value))
    except Exception:
        return None


def _project_saved_dir():
    return os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()))


def _catalog_file_path():
    config_dir = os.path.join(_project_saved_dir(), CONFIG_DIR_NAME)
    os.makedirs(config_dir, exist_ok=True)
    return os.path.normpath(os.path.join(config_dir, CATALOG_FILE_NAME))


def _stub_file_path():
    intermediate_dir = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_intermediate_dir()))
    return os.path.normpath(os.path.join(intermediate_dir, "PythonStub", "unreal.py"))


def _expr_to_text(expr):
    if expr is None:
        return None
    try:
        return ast.unparse(expr)
    except Exception:
        return "Any"


def _format_args(args_node):
    args = []
    pos_only = list(args_node.posonlyargs)
    regular = list(args_node.args)
    positional = pos_only + regular
    positional_defaults = list(args_node.defaults)
    first_default_index = len(positional) - len(positional_defaults)

    for idx, arg in enumerate(positional):
        token = arg.arg
        annotation = _expr_to_text(arg.annotation)
        if annotation:
            token += ": {}".format(annotation)
        if idx >= first_default_index:
            default_expr = positional_defaults[idx - first_default_index]
            token += " = {}".format(_expr_to_text(default_expr))
        args.append(token)
        if pos_only and idx == len(pos_only) - 1:
            args.append("/")

    if args_node.vararg is not None:
        token = "*{}".format(args_node.vararg.arg)
        annotation = _expr_to_text(args_node.vararg.annotation)
        if annotation:
            token += ": {}".format(annotation)
        args.append(token)
    elif args_node.kwonlyargs:
        args.append("*")

    kw_defaults = list(args_node.kw_defaults)
    for idx, kw_arg in enumerate(args_node.kwonlyargs):
        token = kw_arg.arg
        annotation = _expr_to_text(kw_arg.annotation)
        if annotation:
            token += ": {}".format(annotation)
        default_expr = kw_defaults[idx]
        if default_expr is not None:
            token += " = {}".format(_expr_to_text(default_expr))
        args.append(token)

    if args_node.kwarg is not None:
        token = "**{}".format(args_node.kwarg.arg)
        annotation = _expr_to_text(args_node.kwarg.annotation)
        if annotation:
            token += ": {}".format(annotation)
        args.append(token)

    return ", ".join(args)


def _build_ast_signature(node):
    args = _format_args(node.args)
    signature = "({})".format(args)
    returns = _expr_to_text(node.returns)
    if returns:
        signature += " -> {}".format(returns)
    return signature


def _collect_stub_symbols(stub_path):
    # Use utf-8-sig to transparently strip BOM bytes from generated stubs.
    with open(stub_path, "r", encoding="utf-8-sig", errors="ignore") as handle:
        source = handle.read()

    tree = ast.parse(source, filename=stub_path)
    symbols = []

    for node in tree.body:
        if isinstance(node, ast.ClassDef):
            class_path = "unreal.{}".format(node.name)
            symbols.append({"path": class_path, "kind": "class"})
            for child in node.body:
                if isinstance(child, ast.FunctionDef):
                    symbols.append(
                        {
                            "path": "{}.{}".format(class_path, child.name),
                            "kind": "method",
                            "signature": _build_ast_signature(child),
                        }
                    )
                elif isinstance(child, ast.AsyncFunctionDef):
                    symbols.append(
                        {
                            "path": "{}.{}".format(class_path, child.name),
                            "kind": "method",
                            "signature": _build_ast_signature(child),
                        }
                    )
        elif isinstance(node, ast.FunctionDef):
            symbols.append(
                {
                    "path": "unreal.{}".format(node.name),
                    "kind": "function",
                    "signature": _build_ast_signature(node),
                }
            )
        elif isinstance(node, ast.AsyncFunctionDef):
            symbols.append(
                {
                    "path": "unreal.{}".format(node.name),
                    "kind": "function",
                    "signature": _build_ast_signature(node),
                }
            )

    return symbols


def _collect_runtime_members():
    members = []
    for name in dir(unreal):
        if name.startswith("_"):
            continue
        try:
            value = getattr(unreal, name)
        except Exception:
            continue

        entry = {
            "name": name,
            "kind": "callable" if callable(value) else "attribute",
        }
        signature = _safe_signature(value)
        if signature:
            entry["signature"] = signature
        doc = _safe_doc_line(value)
        if doc:
            entry["doc"] = doc
        members.append(entry)

    members.sort(key=lambda item: item["name"])
    return members


def export_api_catalog():
    stub_path = _stub_file_path()
    has_stub = os.path.isfile(stub_path)

    stub_symbols = []
    stub_error = None
    if has_stub:
        try:
            stub_symbols = _collect_stub_symbols(stub_path)
        except Exception as exc:
            stub_error = str(exc)
            _log("Failed to parse stub at {} ({}). Falling back to runtime-only API catalog.".format(stub_path, exc))
    else:
        _log("Python stub not found yet at {} (will continue with runtime-only catalog)".format(stub_path))

    runtime_members = _collect_runtime_members()

    payload = {
        "generated_at_utc": datetime.now(timezone.utc).isoformat(),
        "engine_version": unreal.SystemLibrary.get_engine_version(),
        "project_file": unreal.Paths.get_project_file_path(),
        "stub": {
            "path": stub_path,
            "exists": has_stub,
            "error": stub_error,
            "symbol_count": len(stub_symbols),
            "symbols": stub_symbols,
        },
        "runtime": {
            "member_count": len(runtime_members),
            "members": runtime_members,
        },
    }

    output_path = _catalog_file_path()
    with open(output_path, "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2)

    _log(
        "Wrote API catalog: {} (stub symbols: {}, runtime members: {})".format(
            output_path, len(stub_symbols), len(runtime_members)
        )
    )

    return {
        "ok": True,
        "catalog_path": output_path,
        "stub_path": stub_path,
        "stub_symbol_count": len(stub_symbols),
        "runtime_member_count": len(runtime_members),
    }


def _clear_schedule():
    handle = _SCHEDULE_STATE.get("handle")
    _SCHEDULE_STATE["handle"] = None
    _SCHEDULE_STATE["elapsed"] = 0.0
    _SCHEDULE_STATE["delay"] = 0.0
    _SCHEDULE_STATE["timeout"] = 0.0
    if handle is not None:
        try:
            unreal.unregister_slate_post_tick_callback(handle)
        except Exception:
            pass


def schedule_api_catalog_export(delay_seconds=20.0, timeout_seconds=240.0):
    if _SCHEDULE_STATE.get("handle") is not None:
        return {
            "scheduled": True,
            "already_scheduled": True,
            "delay_seconds": _SCHEDULE_STATE["delay"],
            "timeout_seconds": _SCHEDULE_STATE["timeout"],
        }

    _SCHEDULE_STATE["elapsed"] = 0.0
    _SCHEDULE_STATE["delay"] = float(max(0.0, delay_seconds))
    _SCHEDULE_STATE["timeout"] = float(max(_SCHEDULE_STATE["delay"], timeout_seconds))

    def _tick(delta_seconds):
        _SCHEDULE_STATE["elapsed"] += float(delta_seconds)
        elapsed = _SCHEDULE_STATE["elapsed"]

        if elapsed < _SCHEDULE_STATE["delay"]:
            return

        stub_exists = os.path.isfile(_stub_file_path())
        if not stub_exists and elapsed < _SCHEDULE_STATE["timeout"]:
            return

        reason = "stub-ready" if stub_exists else "timeout-without-stub"
        try:
            result = export_api_catalog()
            _log("Scheduled catalog export completed ({}) -> {}".format(reason, result))
        except Exception as exc:
            _warn("Scheduled catalog export failed ({})".format(exc))
        finally:
            _clear_schedule()

    try:
        _SCHEDULE_STATE["handle"] = unreal.register_slate_post_tick_callback(_tick)
    except Exception as exc:
        _clear_schedule()
        return {"scheduled": False, "error": str(exc)}

    return {
        "scheduled": True,
        "delay_seconds": _SCHEDULE_STATE["delay"],
        "timeout_seconds": _SCHEDULE_STATE["timeout"],
    }
