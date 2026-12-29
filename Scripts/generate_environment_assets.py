import bpy, math, os
from mathutils import Vector
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
for datablocks in (bpy.data.meshes, bpy.data.curves, bpy.data.materials, bpy.data.cameras, bpy.data.lights):
    pass

def mat(name, color, rough=0.7, metallic=0.0):
    m=bpy.data.materials.new(name); m.diffuse_color=(*color,1); m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF') or m.node_tree.nodes.new('ShaderNodeBsdfPrincipled'); bs.inputs['Base Color'].default_value=(*color,1); bs.inputs['Roughness'].default_value=rough; bs.inputs['Metallic'].default_value=metallic
    return m
wall=mat('Painted plaster',(0.55,0.58,0.58)); roof=mat('Roof tiles',(0.12,0.14,0.16)); wood=mat('Wood',(0.24,0.10,0.04)); glass=mat('Window glass',(0.03,0.16,0.22),0.2); metal=mat('Metal',(0.16,0.18,0.19),0.35,0.5); grass=mat('Grass',(0.08,0.22,0.06)); trunk=mat('Trunk',(0.20,0.08,0.03)); leaf=mat('Leaves',(0.04,0.28,0.06))

def cube(name, loc, scale, material, bevel=0.0):
    bpy.ops.mesh.primitive_cube_add(location=loc); o=bpy.context.object; o.name=name; o.scale=scale; bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); o.data.materials.append(material)
    if bevel:
        mod=o.modifiers.new('Soft edges','BEVEL'); mod.width=bevel; mod.segments=3
    return o
# house body, doorway, roof, windows, steps
cube('HouseBody',(0,0,1.5),(3.4,2.8,1.5),wall,0.12)
cube('Door',(0,-2.84,1.2),(0.55,0.10,1.15),wood,0.04)
for x in (-2.0,2.0): cube('Window',(x,-2.86,1.75),(0.65,0.06,0.52),glass,0.05)
for x in (-2.0,2.0): cube('WindowSide',(x,2.86,1.75),(0.65,0.06,0.52),glass,0.05)
cube('Porch',(0,-3.3,0.18),(1.35,0.65,0.16),wood,0.05)
# gabled roof built from two sloped slabs
for y,ang in [(-1.35,-math.radians(28)),(1.35,math.radians(28))]:
    o=cube('Roof',(0,y,3.65),(3.85,1.55,0.16),roof,0.06); o.rotation_euler[0]=ang
# chimney and antenna detail
cube('Chimney',(2.1,1.4,4.4),(0.35,0.35,0.7),wood,0.04)
# small fence
for x in (-4.5,-3.5,-2.5,2.5,3.5,4.5): cube('FencePost',(x,-4.2,0.65),(0.08,0.08,0.65),wood,0.03)
cube('FenceRail',(0,-4.2,0.55),(4.6,0.06,0.06),wood,0.02)
# export house
out=r'E:\Game\Pubg\DropZonePrototype\SourceAssets\Environment\House_Soviet.glb'
bpy.ops.object.select_all(action='SELECT'); bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]; bpy.ops.object.join(); bpy.context.object.name='House_Soviet'
bpy.ops.export_scene.gltf(filepath=out, export_format='GLB', export_apply=True)
# tree scene
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
cube('Trunk',(0,0,2.0),(0.32,0.32,2.0),trunk,0.08)
for loc,scale in [((0,0,4.2),(1.8,1.8,1.5)),((0.6,0,5.5),(1.35,1.35,1.2)),((-0.6,0,5.4),(1.25,1.25,1.1))]:
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=1, location=loc); o=bpy.context.object; o.name='Foliage'; o.scale=scale; bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); o.data.materials.append(leaf)
out2=r'E:\Game\Pubg\DropZonePrototype\SourceAssets\Environment\Tree_Pine.glb'
bpy.ops.object.select_all(action='SELECT'); bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]; bpy.ops.object.join(); bpy.context.object.name='Tree_Pine'
bpy.ops.export_scene.gltf(filepath=out2, export_format='GLB', export_apply=True)
