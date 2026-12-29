import unreal, os
path = r"E:\Game\Pubg\DropZonePrototype\SourceAssets\FBX\m416.fbx"
task = unreal.AssetImportTask()
task.filename = path
task.destination_path = "/Game/DropZone/Weapons/ImportedSkeletal"
task.automated = True
task.save = True
opts = unreal.FbxImportUI()
opts.import_mesh = True
opts.import_materials = True
opts.import_textures = True
opts.import_as_skeletal = True
opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
task.options = opts
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
unreal.EditorAssetLibrary.save_directory('/Game/DropZone/Weapons/ImportedSkeletal', only_if_is_dirty=False, recursive=True)
unreal.log('Skeletal M416 import complete')
