import unreal
asset_path = '/Game/Hospital/Meshes/Interior_Elements/Electronics/SM_Vending_Machine_01'
asset = unreal.EditorAssetLibrary.load_asset(asset_path)
if not asset:
    unreal.log_error('FAILED_LOAD:' + asset_path)
else:
    try:
        ns = asset.get_editor_property('nanite_settings')
        unreal.log('NANITE_SETTINGS_OBJECT:' + str(ns))
        unreal.log('HAS_ENABLED:' + str(hasattr(ns, 'enabled')))
        try:
            unreal.log('NANITE_ENABLED:' + str(ns.enabled))
        except Exception as e:
            unreal.log_warning('NANITE_ENABLED_READ_FAILED:' + str(e))
    except Exception as e:
        unreal.log_error('NANITE_PROP_READ_FAILED:' + str(e))
