import unreal

skeleton = unreal.load_object(None, '/Game/Characters/KinemIQ/KinemIQ_Mannequin_Skeleton.KinemIQ_Mannequin_Skeleton')
assets = [
    ('E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/FBX/Action_pick_up_from_a_table.fbx', '/Game/Characters/KinemIQ/CustomAnimations/Reload', 'Reload_Action'),
    ('E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/FBX/Move_climb_up_1_m.fbx', '/Game/Characters/KinemIQ/CustomAnimations/Vault', 'Vault_Climb')
]
for filename, destination, label in assets:
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_materials = False
    options.import_textures = False
    options.import_as_skeletal = True
    options.import_animations = True
    options.skeleton = None
    task = unreal.AssetImportTask()
    task.filename = filename
    task.destination_path = destination
    task.destination_name = label
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    unreal.log('Imported ' + label + ': ' + str(task.imported_object_paths))


