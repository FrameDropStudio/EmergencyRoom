import json
import os
import unreal

ASSET_PATH = '/Game/EmergencyRoom/UI/Gameplay/WBP_CAW_GameMenu'
OUTPUT_PATH = r'K:/GameDev/Projets/EmergencyRoom/tools/wbp_caw_gamemenu_details.json'

result = {
    'asset_path': ASSET_PATH,
    'loaded': False,
    'parent_class': None,
    'native_parent_class': None,
    'generated_class': None,
    'widgets': [],
    'graph_summaries': [],
    'errors': [],
}


def add_error(msg):
    result['errors'].append(str(msg))


def try_get_prop(obj, prop_name, default=None):
    try:
        return obj.get_editor_property(prop_name)
    except Exception:
        return default


asset = unreal.EditorAssetLibrary.load_asset(ASSET_PATH)
if not asset:
    add_error('Failed to load asset')
else:
    result['loaded'] = True

    asset_data = unreal.EditorAssetLibrary.find_asset_data(ASSET_PATH)
    if asset_data and asset_data.is_valid():
        try:
            result['parent_class'] = str(asset_data.get_tag_value('ParentClass'))
        except Exception as exc:
            add_error(f'ParentClass tag read failed: {exc}')
        try:
            result['native_parent_class'] = str(asset_data.get_tag_value('NativeParentClass'))
        except Exception as exc:
            add_error(f'NativeParentClass tag read failed: {exc}')
        try:
            result['generated_class'] = str(asset_data.get_tag_value('GeneratedClass'))
        except Exception as exc:
            add_error(f'GeneratedClass tag read failed: {exc}')

    widget_tree = try_get_prop(asset, 'widget_tree')
    if widget_tree:
        all_widgets = []
        try:
            all_widgets = list(widget_tree.get_all_widgets())
        except Exception as exc:
            add_error(f'widget_tree.get_all_widgets failed: {exc}')

        for widget in all_widgets:
            if not widget:
                continue
            entry = {
                'name': widget.get_name(),
                'class': widget.get_class().get_name(),
                'is_variable': None,
                'visibility': None,
            }
            for candidate in ['is_variable', 'b_is_variable', 'bIsVariable', 'isVariable']:
                value = try_get_prop(widget, candidate, None)
                if value is not None:
                    entry['is_variable'] = bool(value)
                    break

            vis = try_get_prop(widget, 'visibility', None)
            if vis is not None:
                entry['visibility'] = str(vis)

            if widget.get_name() in {'CommonTextBlock_InviteCode', 'CommonButton_ToggleInviteCode', 'CommonButton_InviteSteam'}:
                result['widgets'].append(entry)

    # Attempt to enumerate graph nodes for invite/toggle related logic
    graph_props = ['ubergraph_pages', 'function_graphs', 'delegate_signature_graphs']
    for prop in graph_props:
        graphs = try_get_prop(asset, prop, []) or []
        for graph in graphs:
            if not graph:
                continue
            graph_name = graph.get_name()
            graph_entry = {
                'graph_prop': prop,
                'graph_name': graph_name,
                'invite_related_nodes': [],
            }
            nodes = try_get_prop(graph, 'nodes', []) or []
            for node in nodes:
                if not node:
                    continue

                node_class = node.get_class().get_name()
                node_name = node.get_name()
                node_title = ''
                try:
                    node_title = str(node.get_node_title(unreal.NodeTitleType.FULL_TITLE))
                except Exception:
                    node_title = node_name

                haystack = f"{node_name} {node_title} {node_class}".lower()
                if ('invite' in haystack) or ('toggle' in haystack) or ('code' in haystack) or ('commonbutton_toggleinvitecode' in haystack):
                    graph_entry['invite_related_nodes'].append({
                        'name': node_name,
                        'class': node_class,
                        'title': node_title,
                    })

            if graph_entry['invite_related_nodes']:
                result['graph_summaries'].append(graph_entry)

os.makedirs(os.path.dirname(OUTPUT_PATH), exist_ok=True)
with open(OUTPUT_PATH, 'w', encoding='utf-8') as handle:
    json.dump(result, handle, indent=2)

print(f'SAVED={OUTPUT_PATH}')
print('TARGET_WIDGETS=')
for widget in result['widgets']:
    print(f"  {widget['name']} class={widget['class']} is_variable={widget['is_variable']} visibility={widget['visibility']}")
print(f"GRAPH_SUMMARY_COUNT={len(result['graph_summaries'])}")
for entry in result['graph_summaries']:
    print(f"  GRAPH={entry['graph_name']} ({entry['graph_prop']}) nodes={len(entry['invite_related_nodes'])}")
    for node in entry['invite_related_nodes']:
        print(f"    NODE={node['title']} [{node['class']}]")
if result['errors']:
    print('ERRORS=')
    for err in result['errors']:
        print(f'  {err}')
print('DONE')
