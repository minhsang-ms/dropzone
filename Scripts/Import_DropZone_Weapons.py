import unreal
SOURCE_DIR = r"E:/Game/Pubg/DropZonePrototype/Content/DropZone/Weapons/GLB"
DEST_DIR = "/Game/DropZone/Weapons/Imported"
tasks = []
for name in ["akm.glb", "awm.glb", "Beryl m762.glb", "kar_98.glb", "m24.glb", "m416.glb"]:
    task = unreal.AssetImportTask()
    task.filename = SOURCE_DIR + "/" + name
    task.destination_path = DEST_DIR
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
unreal.log("DropZone weapon import finished. Check /Game/DropZone/Weapons/Imported")
