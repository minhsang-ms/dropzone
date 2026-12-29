import bpy, os, math
from mathutils import Euler

MAN='E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/KinemIQ_Mannequin.fbx'
OUT='E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Generated'
os.makedirs(OUT, exist_ok=True)

def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=MAN)
    arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    arm.name='HeroArmature'
    meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
    return arm,meshes

def key(bone, frame, rot=None, loc=None):
    if rot is not None:
        bone.rotation_mode='XYZ'; bone.rotation_euler=Euler(rot, 'XYZ'); bone.keyframe_insert('rotation_euler', frame=frame)
    if loc is not None:
        bone.location=loc; bone.keyframe_insert('location', frame=frame)

def export(arm,meshes,name,end):
    bpy.ops.object.select_all(action='DESELECT'); arm.select_set(True)
    for m in meshes: m.select_set(True)
    bpy.context.view_layer.objects.active=arm
    bpy.context.scene.frame_start=1; bpy.context.scene.frame_end=end
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,name), use_selection=True, object_types={'ARMATURE','MESH'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True, bake_anim_force_startend_keying=True, path_mode='COPY')

# weapon reload, 36 frames
arm,meshes=setup(); bpy.context.view_layer.objects.active=arm; arm.select_set(True); act=bpy.data.actions.new('Reload_Weapon_Custom'); arm.animation_data_create(); arm.animation_data.action=act
pb=arm.pose.bones
for f in (1,36):
    key(pb['root'],f,loc=(0,0,0)); key(pb['upperarm_l'],f,(0.15,-0.55,-0.10)); key(pb['lowerarm_l'],f,(0.0,0.85,0.0)); key(pb['upperarm_r'],f,(0.15,0.55,0.10)); key(pb['lowerarm_r'],f,(0.0,-0.85,0.0))
key(pb['upperarm_l'],10,(0.45,-0.95,-0.20)); key(pb['lowerarm_l'],10,(0.0,1.35,0.0)); key(pb['upperarm_r'],10,(0.2,0.35,0.1)); key(pb['lowerarm_r'],10,(0.0,-0.55,0.0))
key(pb['upperarm_l'],20,(0.2,-0.65,-0.1)); key(pb['lowerarm_l'],20,(0.0,1.0,0.0)); key(pb['upperarm_r'],20,(0.55,0.95,0.2)); key(pb['lowerarm_r'],20,(0.0,-1.25,0.0))
key(pb['upperarm_l'],28,(0.25,-0.6,-0.1)); key(pb['lowerarm_l'],28,(0.0,0.95,0.0)); key(pb['upperarm_r'],28,(0.2,0.5,0.1)); key(pb['lowerarm_r'],28,(0.0,-0.8,0.0))
export(arm,meshes,'Reload_Weapon_Custom.fbx',36)

# vault low/high, 30 frames each
for name,height in [('Vault_Low_Custom.fbx',45),('Vault_High_Custom.fbx',100)]:
    arm,meshes=setup(); bpy.context.view_layer.objects.active=arm; arm.select_set(True); act=bpy.data.actions.new(name.replace('.fbx','')); arm.animation_data_create(); arm.animation_data.action=act; pb=arm.pose.bones
    key(pb['root'],1,loc=(0,0,0)); key(pb['root'],8,loc=(0,0,height*0.35)); key(pb['root'],16,loc=(0,0,height)); key(pb['root'],24,loc=(0,0,height*0.35)); key(pb['root'],30,loc=(0,0,0))
    key(pb['upperarm_l'],1,(0.15,-0.6,-0.1)); key(pb['lowerarm_l'],1,(0,0.9,0)); key(pb['upperarm_r'],1,(0.15,0.6,0.1)); key(pb['lowerarm_r'],1,(0,-0.9,0))
    key(pb['upperarm_l'],8,(-0.5,-1.0,-0.25)); key(pb['lowerarm_l'],8,(0,1.4,0)); key(pb['upperarm_r'],8,(-0.5,1.0,0.25)); key(pb['lowerarm_r'],8,(0,-1.4,0))
    key(pb['upperarm_l'],16,(-0.7,-1.1,-0.2)); key(pb['lowerarm_l'],16,(0,1.55,0)); key(pb['upperarm_r'],16,(-0.7,1.1,0.2)); key(pb['lowerarm_r'],16,(0,-1.55,0))
    key(pb['upperarm_l'],24,(0.1,-0.65,-0.1)); key(pb['lowerarm_l'],24,(0,1.0,0)); key(pb['upperarm_r'],24,(0.1,0.65,0.1)); key(pb['lowerarm_r'],24,(0,-1.0,0))
    export(arm,meshes,name,30)
