import json
import os

import unreal


def _lib():
    lib = getattr(unreal, "EMRWidgetBlueprintDumpLibrary", None)
    if lib is None:
        raise RuntimeError(
            "unreal.EMRWidgetBlueprintDumpLibrary is not available. "
            "Make sure the Editor target includes the LODEditor module and the project was rebuilt."
        )
    return lib


def dump_widget_blueprint_tree(asset_path, pretty=True):
    raw = _lib().export_widget_blueprint_tree_json(asset_path, pretty)
    return json.loads(raw)


def save_widget_blueprint_tree(asset_path, output_path, pretty=True):
    raw = _lib().save_widget_blueprint_tree_json(asset_path, output_path, pretty)
    return json.loads(raw)


def dump_many(asset_paths, output_dir=None, pretty=True):
    results = []
    for asset_path in asset_paths:
        data = dump_widget_blueprint_tree(asset_path, pretty=pretty)
        if output_dir and data.get("ok"):
            asset_name = asset_path.rsplit("/", 1)[-1]
            out_path = os.path.join(output_dir, "{}.widget_tree.json".format(asset_name))
            save_result = save_widget_blueprint_tree(asset_path, out_path, pretty=pretty)
            data["saved"] = save_result
        results.append(data)
    return results

