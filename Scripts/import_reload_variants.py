import unreal
for name in ['Rifle','Shotgun','Sniper']:
 f=f'E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Generated/Reload_{name}_Custom.fbx'; d=f'/Game/Characters/KinemIQ/CustomAnimations/Reload/{name}'
 ui=unreal.FbxImportUI(); ui.import_mesh=True; ui.import_materials=False; ui.import_textures=False; ui.import_as_skeletal=True; ui.import_animations=True; ui.skeleton=None
 t=unreal.AssetImportTask(); t.filename=f; t.destination_path=d; t.destination_name=f'Reload_{name}_Custom'; t.automated=True; t.replace_existing=True; t.save=True; t.options=ui
 unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); unreal.log(name+' '+str(t.imported_object_paths))
