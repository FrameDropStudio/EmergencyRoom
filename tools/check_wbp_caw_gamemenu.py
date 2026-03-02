import json
import os
import unreal

ASSET_PATH = '/Game/EmergencyRoom/UI/Gameplay/WBP_CAW_GameMenu'
OUTPUT_PATH = r'K:/GameDev/Projets/EmergencyRoom/tools/wbp_caw_gamemenu_dump.json'


def walk(node):
    yield node
    for child in node.get('children', []):
        child_obj = child.get('value') if isinstance(child, dict) and 'value' in child else child
        if isinstance(child_obj, dict):
            yield from walk(child_obj)


try:
    dump_json = unreal.EMRWidgetBlueprintDumpLibrary.export_widget_blueprint_tree_json(ASSET_PATH, True)
except Exception as exc:
    unreal.log_error(f'[WBP_CHECK] export call failed: {exc}')
    print(f'EXPORT_CALL_FAILED: {exc}')
    raise

print(f'DUMP_LENGTH={len(dump_json)}')

try:
    payload = json.loads(dump_json)
except Exception as exc:
    print(f'JSON_PARSE_FAILED: {exc}')
    raise

if not payload.get('ok', False):
    print(f"DUMP_FAILED: {payload.get('error', '<unknown>')}")
    raise RuntimeError('Widget dump failed')

os.makedirs(os.path.dirname(OUTPUT_PATH), exist_ok=True)
with open(OUTPUT_PATH, 'w', encoding='utf-8') as handle:
    handle.write(dump_json)

print(f'SAVED_JSON={OUTPUT_PATH}')

root = payload.get('tree', {})
all_nodes = list(walk(root))
print(f'TOTAL_WIDGETS_ENUMERATED={len(all_nodes)}')

for target_name in [
    'CommonTextBlock_InviteCode',
    'CommonButton_ToggleInviteCode',
    'CommonButton_InviteSteam',
]:
    matches = [n for n in all_nodes if n.get('name') == target_name]
    print(f'FOUND_{target_name}={len(matches)}')
    for idx, match in enumerate(matches):
        widget_class = match.get('class', '<unknown>')
        visibility = match.get('visibility', '<unknown>')
        child_count = match.get('child_count', -1)
        print(f'  MATCH_{target_name}_{idx}_CLASS={widget_class}')
        print(f'  MATCH_{target_name}_{idx}_VISIBILITY={visibility}')
        print(f'  MATCH_{target_name}_{idx}_CHILD_COUNT={child_count}')

print(f"DECLARED_BINDINGS={payload.get('declared_binding_count', -1)}")
print(f"DECLARED_ANIMATIONS={payload.get('declared_animation_count', -1)}")
print('WBP_CHECK_DONE')
