import bpy, os
from mathutils import Euler
MAN='E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/KinemIQ_Mannequin.fbx'; OUT='E:/Game/Pubg/DropZonePrototype/SourceAssets/KinemIQ/Generated'; os.makedirs(OUT,exist_ok=True)
variants=[('Rifle',36,1.0),('Shotgun',48,1.25),('Sniper',60,1.5)]
for name,end,scale in variants:
 bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=MAN); arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE'); meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']; arm.animation_data_create(); arm.animation_data.action=bpy.data.actions.new('Reload_'+name+'_Custom'); pb=arm.pose.bones
 def k(b,f,r=None,l=None):
  if r is not None: b.rotation_mode='XYZ'; b.rotation_euler=Euler(r,'XYZ'); b.keyframe_insert('rotation_euler',frame=f)
  if l is not None: b.location=l; b.keyframe_insert('location',frame=f)
 for f in (1,end):
  k(pb['root'],f,l=(0,0,0)); k(pb['upperarm_l'],f,(.15,-.55,-.1)); k(pb['lowerarm_l'],f,(0,.85,0)); k(pb['upperarm_r'],f,(.15,.55,.1)); k(pb['lowerarm_r'],f,(0,-.85,0))
 a=int(end*.28); b=int(end*.55); c=int(end*.78)
 k(pb['upperarm_l'],a,(.45,-.95,-.2)); k(pb['lowerarm_l'],a,(0,1.35,0)); k(pb['upperarm_r'],a,(.2,.35,.1)); k(pb['lowerarm_r'],a,(0,-.55,0))
 k(pb['upperarm_l'],b,(.2,-.65,-.1)); k(pb['lowerarm_l'],b,(0,1.0,0)); k(pb['upperarm_r'],b,(.55,.95,.2)); k(pb['lowerarm_r'],b,(0,-1.25,0))
 k(pb['upperarm_l'],c,(.25,-.6,-.1)); k(pb['lowerarm_l'],c,(0,.95,0)); k(pb['upperarm_r'],c,(.2,.5,.1)); k(pb['lowerarm_r'],c,(0,-.8,0))
 bpy.ops.object.select_all(action='DESELECT'); arm.select_set(True); [m.select_set(True) for m in meshes]; bpy.context.view_layer.objects.active=arm; bpy.context.scene.frame_start=1; bpy.context.scene.frame_end=end
 bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,'Reload_'+name+'_Custom.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=True,bake_anim_use_all_bones=True,bake_anim_force_startend_keying=True,path_mode='COPY')
 print('WROTE',name)
