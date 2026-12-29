import unreal, random
MAP='/Game/Maps/BattleRoyaleFinal'
unreal.EditorLevelLibrary.load_level(MAP)
actors=unreal.EditorLevelLibrary.get_all_level_actors()
if any('MapDetailPass' in a.get_actor_label() for a in actors):
 unreal.log('Map detail already present')
else:
 tree=unreal.load_asset('/Game/Environment/Tree_Pine/StaticMeshes/Tree_Pine.Tree_Pine')
 rock=unreal.load_asset('/Engine/BasicShapes/Cylinder.Cylinder')
 def add(mesh,loc,scale,label):
  a=unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*loc),unreal.Rotator(0,0,0))
  a.set_actor_label(label); a.set_actor_scale3d(unreal.Vector(*scale)); a.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(mesh)
 for i,(x,y) in enumerate([(-4200,1800),(-3900,2300),(-3500,2700),(-2600,3000),(-1200,3000),(300,3000),(1500,3000),(3000,2700),(3900,2100),(4200,1200),(4200,-500),(3600,-1800),(2600,-2800),(900,-3400),(-900,-3400),(-2300,-2900),(-3600,-2200),(-4200,-900)]):
  if tree: add(tree,(x,y,0),(1.1+(i%3)*.2,1.1+(i%3)*.2,1.1+(i%3)*.2),'MapDetailPass_Tree_%02d'%i)
 for i,(x,y) in enumerate([(-3100,900),(-1500,900),(0,900),(1500,900),(3000,900),(-2000,-1200),(0,-1200),(2000,-1200)]):
  if rock: add(rock,(x,y,90),(.7,.7,.9),'MapDetailPass_Rock_%02d'%i)
unreal.EditorLevelLibrary.save_current_level()
unreal.log('Added map detail pass')
