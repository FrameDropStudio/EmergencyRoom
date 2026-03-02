import unreal
import os

out_path = r'K:/GameDev/Projets/EmergencyRoom/tools/check_button_parents_output.txt'
paths = [
    '/Game/EmergencyRoom/UI/Frontend/Buttons/NewLobby/WBP_Button_LobbyInvite',
    '/Game/EmergencyRoom/UI/Frontend/Buttons/WBP_Button_Default',
    '/Game/EmergencyRoom/UI/Gameplay/WBP_CAW_GameMenu',
]
lines = []
for p in paths:
    data = unreal.EditorAssetLibrary.find_asset_data(p)
    lines.append(f'ASSET={p}')
    lines.append(f'  IS_VALID={data.is_valid()}')
    try:
        parent = data.get_tag_value('ParentClass')
    except Exception as e:
        parent = f'ERR:{e}'
    lines.append(f'  ParentClass={parent}')
    try:
        native = data.get_tag_value('NativeParentClass')
    except Exception as e:
        native = f'ERR:{e}'
    lines.append(f'  NativeParentClass={native}')
    try:
        generated = data.get_tag_value('GeneratedClass')
    except Exception as e:
        generated = f'ERR:{e}'
    lines.append(f'  GeneratedClass={generated}')

os.makedirs(os.path.dirname(out_path), exist_ok=True)
with open(out_path, 'w', encoding='utf-8') as f:
    f.write('\n'.join(lines))
