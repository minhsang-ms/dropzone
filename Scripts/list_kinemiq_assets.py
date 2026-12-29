import unreal
reg=unreal.AssetRegistryHelpers.get_asset_registry()
for d in reg.get_assets_by_path('/Game/Characters/KinemIQ/AnimationsGLB',True):
 if d.asset_class_path.asset_name in ['AnimSequence','SkeletalMesh'] or 'Anim' in str(d.asset_class_path.asset_name):
  print(d.object_path, d.asset_class_path.asset_name)
