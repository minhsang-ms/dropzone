import bpy, os, glob
src = r"E:\Game\Pubg\DropZonePrototype\Content\DropZone\Weapons\GLB"
out = r"E:\Game\Pubg\DropZonePrototype\SourceAssets\FBX"
os.makedirs(out, exist_ok=True)
for path in glob.glob(os.path.join(src, '*.glb')):
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    try:
        bpy.ops.import_scene.gltf(filepath=path)
        for obj in bpy.context.scene.objects:
            obj.select_set(True)
        name=os.path.splitext(os.path.basename(path))[0]
        fbx=os.path.join(out, name + '.fbx')
        bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, apply_unit_scale=True, add_leaf_bones=False, bake_space_transform=False, path_mode='COPY', embed_textures=True)
        print('EXPORTED', fbx)
    except Exception as e:
        print('FAILED', path, repr(e))
