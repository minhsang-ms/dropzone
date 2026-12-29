import unreal
assets=[
('E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Generated/Reload_Weapon_Custom.fbx','/Game/Characters/KinemIQ/CustomAnimations/Reload','Reload_Weapon_Custom'),
('E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Generated/Vault_Low_Custom.fbx','/Game/Characters/KinemIQ/CustomAnimations/Vault','Vault_Low_Custom'),
('E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Generated/Vault_High_Custom.fbx','/Game/Characters/KinemIQ/CustomAnimations/Vault','Vault_High_Custom')]
for filename,destination,label in assets:
    ui=unreal.FbxImportUI(); ui.import_mesh=True; ui.import_materials=False; ui.import_textures=False; ui.import_as_skeletal=True; ui.import_animations=True; ui.skeleton=None
    task=unreal.AssetImportTask(); task.filename=filename; task.destination_path=destination; task.destination_name=label; task.automated=True; task.replace_existing=True; task.save=True; task.options=ui
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); unreal.log('CUSTOM '+label+' '+str(task.imported_object_paths))
