import bpy, math
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
def mat(name,c):
 m=bpy.data.materials.new(name); m.diffuse_color=(*c,1); m.use_nodes=True; b=m.node_tree.nodes.get('Principled BSDF') or m.node_tree.nodes.new('ShaderNodeBsdfPrincipled'); b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=.65; return m
wall=mat('Apartment plaster',(.48,.50,.52)); roof=mat('Roof',(.12,.14,.16)); glass=mat('Glass',(.03,.15,.2)); metal=mat('Rail',(.12,.12,.12))
def cube(loc,scale,ma):
 bpy.ops.mesh.primitive_cube_add(location=loc); o=bpy.context.object; o.scale=scale; bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); o.data.materials.append(ma)
# 3 floors with floor slabs, perimeter walls, windows, stair flights
for f in range(3):
 z=f*3.2+0.15; cube((0,0,z),(4.2,3.2,.15),wall)
 base=f*3.2+1.7
 cube((0,3.05,base),(4.2,.15,1.55),wall); cube((-4.05,0,base),(.15,3.2,1.55),wall); cube((4.05,0,base),(.15,3.2,1.55),wall)
 cube((-2.0,-3.05,base),(1.5,.15,1.55),wall); cube((2.0,-3.05,base),(1.5,.15,1.55),wall)
 for x in (-2.8,-1.2,1.2,2.8): cube((x,-3.2,base+.25),(.38,.05,.55),glass)
 for x in (-2.8,-1.2,1.2,2.8): cube((x,3.2,base+.25),(.38,.05,.55),glass)
# rooftop and stairwell
cube((0,0,9.65),(4.35,3.35,.2),roof)
for f in range(2):
 for i in range(6):
  cube((-2.8+i*.55,-1.7,f*3.2+0.35+i*.25),(.28,.75,.12),metal)
bpy.ops.object.select_all(action='SELECT'); bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]; bpy.ops.object.join(); bpy.context.object.name='Apartment_3F'; bpy.ops.export_scene.gltf(filepath=r'E:\Game\Pubg\DropZonePrototype\SourceAssets\Environment\Apartment_3F.glb',export_format='GLB',export_apply=True)
