import unreal
skel=unreal.load_asset('/Game/Characters/KinemIQ/KinemIQ_Mannequin_Skeleton.KinemIQ_Mannequin_Skeleton')
factory=unreal.AnimBlueprintFactory(); factory.set_editor_property('target_skeleton',skel)
asset_tools=unreal.AssetToolsHelpers.get_asset_tools()
if not unreal.EditorAssetLibrary.does_asset_exist('/Game/Characters/KinemIQ/ABP_KinemIQ'):
    bp=asset_tools.create_asset('ABP_KinemIQ','/Game/Characters/KinemIQ',unreal.AnimBlueprint,factory)
    unreal.EditorAssetLibrary.save_asset('/Game/Characters/KinemIQ/ABP_KinemIQ')
unreal.log('Created KinemIQ Animation Blueprint shell')
