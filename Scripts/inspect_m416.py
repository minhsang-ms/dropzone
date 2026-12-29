import bpy
bpy.ops.import_scene.gltf(filepath=r"E:\Game\Pubg\DropZonePrototype\Content\DropZone\Weapons\GLB\m416.glb")
for o in bpy.context.scene.objects:
    if o.type=='MESH': print(o.name, tuple(round(v,3) for v in o.dimensions))
