import unreal
paths=[
'/Game/Characters/KinemIQ/KinemIQ_Mannequin.KinemIQ_Mannequin',
'/Game/Characters/KinemIQ/Retargeted/SuperHero_Male.SuperHero_Male',
'/Game/Characters/KinemIQ/AnimationsGLB/Run_jog_forwards/SkeletalMeshes/Run_jog_forwardsArmature_KinemIQ_Mannequin_BaseLayer.Run_jog_forwardsArmature_KinemIQ_Mannequin_BaseLayer',
'/Game/Characters/KinemIQ/AnimationsGLB/Run_jog_forwards/SkeletalMeshes/SuperHero_Male.SuperHero_Male']
for p in paths:
 a=unreal.load_asset(p)
 unreal.log('ASSET '+p+' OBJ '+str(a))
 if a:
  unreal.log('CLASS '+a.get_class().get_name()+' props '+str([x for x in dir(a) if 'bound' in x.lower() or 'skeleton' in x.lower() or 'material' in x.lower()]))
  try: unreal.log('SKELETON '+str(a.get_editor_property('skeleton')))
  except Exception as e: unreal.log('SKERR '+str(e))
  try: unreal.log('BOUNDS '+str(a.get_bounds()))
  except Exception as e: unreal.log('BERR '+str(e))

for q in ['/Game/Characters/KinemIQ/KinemIQ_Mannequin.KinemIQ_Mannequin','/Game/Characters/KinemIQ/AnimationsGLB/Run_jog_forwards/SkeletalMeshes/SuperHero_Male.SuperHero_Male']:
 x=unreal.load_asset(q)
 unreal.log('MATS '+q+' '+str(len(x.get_editor_property('materials')) if x else -1))
