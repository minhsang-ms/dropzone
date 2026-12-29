import unreal, glob, os
root='E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ'
tasks=[]
files=[os.path.join(root,'KinemIQ_Mannequin.fbx')]+glob.glob(os.path.join(root,'FBX','*.fbx'))
for path in files:
 t=unreal.AssetImportTask(); t.filename=path; t.destination_path='/Game/Characters/KinemIQ'; t.automated=True; t.save=True; t.replace_existing=True; tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
unreal.EditorAssetLibrary.save_directory('/Game/Characters/KinemIQ',False,True)
unreal.log('Imported KinemIQ rigged mannequin and animations')
