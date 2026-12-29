import bpy
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
def mat(n,c):
 m=bpy.data.materials.new(n); m.diffuse_color=(*c,1); m.use_nodes=True; b=m.node_tree.nodes.get('Principled BSDF') or m.node_tree.nodes.new('ShaderNodeBsdfPrincipled'); b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=.55; return m
body=mat('Vehicle paint',(.08,.12,.16)); glass=mat('Vehicle glass',(.02,.12,.18)); tire=mat('Rubber',(.01,.01,.01)); rim=mat('Rim',(.35,.38,.4))
def cube(loc,scale,ma,bev=.05):
 bpy.ops.mesh.primitive_cube_add(location=loc); o=bpy.context.object; o.scale=scale; bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); o.data.materials.append(ma); mod=o.modifiers.new('Bevel','BEVEL'); mod.width=bev; mod.segments=2
for loc,sc in [((0,0,0.8),(2.4,1.15,.45)),((0,.0,1.35),(1.35,.95,.35)),((1.3,0,1.3),(.45,.85,.28))]: cube(loc,sc,body)
cube((0,0,1.55),(1.05,.82,.18),glass)
for x in (-1.5,1.5):
 for y in (-1.12,1.12):
  bpy.ops.mesh.primitive_cylinder_add(vertices=16,radius=.42,depth=.28,location=(x,y,.45),rotation=(1.5708,0,0)); o=bpy.context.object; o.data.materials.append(tire)
  bpy.ops.mesh.primitive_cylinder_add(vertices=16,radius=.22,depth=.3,location=(x,y,.45),rotation=(1.5708,0,0)); o=bpy.context.object; o.data.materials.append(rim)
bpy.ops.object.select_all(action='SELECT'); bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]; bpy.ops.object.join(); bpy.context.object.name='Vehicle_Sedan'; bpy.ops.export_scene.gltf(filepath=r'E:\Game\Pubg\DropZonePrototype\SourceAssets\Environment\Vehicle_Sedan.glb',export_format='GLB',export_apply=True)
