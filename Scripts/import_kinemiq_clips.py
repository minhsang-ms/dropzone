import unreal, glob, os
skeleton=unreal.load_asset('/Game/Characters/KinemIQ/KinemIQ_Mannequin_Skeleton.KinemIQ_Mannequin_Skeleton')
tasks=[]
for path in glob.glob('E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/FBX/*.fbx'):
 ui=unreal.FbxImportUI(); ui.import_mesh=False; ui.import_animations=True; ui.skeleton=skeleton; ui.automated_import_should_detect_type=False
 t=unreal.AssetImportTask(); t.filename=path; t.destination_path='/Game/Characters/KinemIQ/Animations'; t.destination_name=os.path.splitext(os.path.basename(path))[0]; t.automated=True; t.save=True; t.options=ui; tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
unreal.EditorAssetLibrary.save_directory('/Game/Characters/KinemIQ/Animations',False,True)
unreal.log('Imported animation-only clips onto KinemIQ skeleton')
