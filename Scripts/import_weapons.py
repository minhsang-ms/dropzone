import unreal, os
src = r"E:\Game\Pubg\DropZonePrototype\SourceAssets\FBX"
dst = "/Game/DropZone/Weapons/Imported"
os.makedirs(src, exist_ok=True)
files = ["akm.fbx", "awm.fbx", "Beryl m762.fbx", "kar_98.fbx", "m24.fbx", "m416.fbx"]
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
for name in files:
    path = os.path.join(src, name)
    if not os.path.exists(path):
        unreal.log_warning("Missing " + path)
        continue
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = dst
    task.automated = True
    task.save = True
    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_materials = True
    opts.import_textures = True
    opts.import_as_skeletal = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    task.options = opts
    asset_tools.import_asset_tasks([task])
    unreal.log("Imported " + name)
unreal.EditorAssetLibrary.save_directory(dst, only_if_is_dirty=False, recursive=True)
unreal.log("Weapon import complete")
