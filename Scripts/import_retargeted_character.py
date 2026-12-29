import unreal, glob, os
for path in glob.glob('E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Retargeted/*.fbx'):
 name=os.path.splitext(os.path.basename(path))[0]
 ui=unreal.FbxImportUI(); ui.import_mesh=True; ui.import_animations=True; ui.automated_import_should_detect_type=False
 t=unreal.AssetImportTask(); t.filename=path; t.destination_path='/Game/Characters/KinemIQ/Retargeted'; t.destination_name=name; t.automated=True; t.save=True; t.options=ui
 unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
unreal.EditorAssetLibrary.save_directory('/Game/Characters/KinemIQ/Retargeted',False,True)
unreal.log('Imported retargeted character animation FBX assets')
