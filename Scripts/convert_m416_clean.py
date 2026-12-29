import bpy, os
src=r"E:\Game\Pubg\DropZonePrototype\Content\DropZone\Weapons\GLB\m416.glb"
out=r"E:\Game\Pubg\DropZonePrototype\SourceAssets\FBX\m416_clean.fbx"
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=src)
for o in list(bpy.context.scene.objects):
    if o.name.lower().startswith('cube'):
        bpy.data.objects.remove(o, do_unlink=True)
for o in bpy.context.scene.objects: o.select_set(True)
bpy.ops.export_scene.fbx(filepath=out,use_selection=True,apply_unit_scale=True,add_leaf_bones=False,bake_space_transform=False,path_mode='COPY',embed_textures=True)
print('EXPORTED',out)
