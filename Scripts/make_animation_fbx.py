import bpy, os, sys

bpy.ops.wm.read_factory_settings(use_empty=True)

pairs = [
    ('Action_pick_up_from_a_table.fbx', 'Reload_Action.fbx'),
    ('Move_climb_up_1_m.fbx', 'Vault_Climb.fbx'),
]
root='E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/FBX'
outroot='E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Generated'
os.makedirs(outroot, exist_ok=True)
for source_name, output_name in pairs:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath='E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/KinemIQ_Mannequin.fbx')
    hero = next(o for o in bpy.context.scene.objects if o.type == 'ARMATURE')
    hero.name = 'HeroArmature'
    hero_meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    bpy.ops.import_scene.fbx(filepath=os.path.join(root, source_name))
    anim = [o for o in bpy.context.scene.objects if o.type == 'ARMATURE' and o != hero][-1]
    action = anim.animation_data.action if anim.animation_data else None
    if action is None:
        raise RuntimeError('No action in ' + source_name)
    hero.animation_data_create()
    hero.animation_data.action = action
    bpy.data.objects.remove(anim, do_unlink=True)
    for o in list(bpy.context.scene.objects):
        if o.type == 'EMPTY':
            bpy.data.objects.remove(o, do_unlink=True)
    bpy.ops.object.select_all(action='DESELECT')
    hero.select_set(True)
    for mesh in hero_meshes:
        mesh.select_set(True)
    bpy.context.view_layer.objects.active = hero
    bpy.ops.export_scene.fbx(filepath=os.path.join(outroot, output_name), use_selection=True, object_types={'ARMATURE','MESH'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True, bake_anim_force_startend_keying=True, path_mode='COPY')
    print('WROTE', output_name, action.name, action.frame_range[:])
