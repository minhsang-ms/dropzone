import unreal, glob, os
for path in glob.glob('E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Retargeted/*.glb'):
 t=unreal.AssetImportTask(); t.filename=path; t.destination_path='/Game/Characters/KinemIQ/AnimationsGLB'; t.destination_name=os.path.splitext(os.path.basename(path))[0]; t.automated=True; t.save=True; t.replace_existing=True; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
unreal.EditorAssetLibrary.save_directory('/Game/Characters/KinemIQ/AnimationsGLB',False,True)
unreal.log('Imported KinemIQ GLB animations')
