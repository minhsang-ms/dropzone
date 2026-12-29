import bpy, os
from mathutils import Vector
root=r'E:\Game\Pubg\DropZonePrototype\SourceAssets\KinemIQ'
base=os.path.join(root,'KinemIQ_Mannequin.fbx')
clips={'Run_sprint':'Run_sprint.fbx','Run_jog_forwards':'Run_jog_forwards.fbx','Jump_take_off':'Jump_take_off.fbx','Jump_in_the_air':'Jump_in_the_air.fbx','Jump_landing':'Jump_landing.fbx','Walk_crouched_forwards':'Walk_crouched_forwards.fbx','Death_fall_backwards':'Death_fall_backwards.fbx','Move_get_up_from_the_ground':'Move_get_up_from_the_ground.fbx'}
for o in list(bpy.data.objects): bpy.data.objects.remove(o,do_unlink=True)
bpy.ops.import_scene.fbx(filepath=base)
base_objs=list(bpy.context.scene.objects); base_arm=next(o for o in base_objs if o.type=='ARMATURE'); base_mesh=[o for o in base_objs if o.type=='MESH']
for name,fn in clips.items():
    for o in list(bpy.context.selected_objects): o.select_set(False)
    bpy.ops.import_scene.fbx(filepath=os.path.join(root,'FBX',fn))
    imported=[o for o in bpy.context.scene.objects if o not in base_objs]
    src_arm=next((o for o in imported if o.type=='ARMATURE'),None)
    action=src_arm.animation_data.action.copy() if src_arm and src_arm.animation_data and src_arm.animation_data.action else None
    for o in imported: bpy.data.objects.remove(o,do_unlink=True)
    if action:
        if base_arm.animation_data is None: base_arm.animation_data_create()
        base_arm.animation_data.action=action
        for o in bpy.context.selected_objects: o.select_set(False)
        for o in base_objs: o.select_set(True)
        bpy.context.view_layer.objects.active=base_arm
        out=os.path.join(root,'Retargeted',name+'.glb'); os.makedirs(os.path.dirname(out),exist_ok=True)
        bpy.ops.export_scene.gltf(filepath=out, export_format='GLB', export_apply=True, export_animations=True)
        base_arm.animation_data.action=None
print('exported retargeted clips')
