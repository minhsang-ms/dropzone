import unreal
for root in ['/Game/DropZone/Weapons/Imported','/Game/DropZone/Weapons/ImportedSkeletalClean']:
    unreal.log(root)
    for p in unreal.EditorAssetLibrary.list_assets(root, recursive=True, include_folder=False):
        if any(k in p.lower() for k in ['m416','m24','akm','awm','kar']): unreal.log(p)
