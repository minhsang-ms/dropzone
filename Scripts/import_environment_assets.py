import unreal
paths=[('E:/Game/Pubg/DropZonePrototype/SourceAssets/Environment/Vehicle_Sedan.glb','/Game/Environment'),('E:/Game/Pubg/DropZonePrototype/SourceAssets/Environment/Apartment_3F.glb','/Game/Environment'),('E:/Game/Pubg/DropZonePrototype/SourceAssets/Environment/House_Soviet.glb','/Game/Environment'),('E:/Game/Pubg/DropZonePrototype/SourceAssets/Environment/Tree_Pine.glb','/Game/Environment')]
tasks=[]
for path,dest in paths:
    t=unreal.AssetImportTask(); t.filename=path; t.destination_path=dest; t.automated=True; t.replace_existing=True; t.save=True; tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
unreal.EditorAssetLibrary.save_directory('/Game/Environment',False,True)
unreal.log('Imported generated environment assets')
