import unreal
for p in unreal.EditorAssetLibrary.list_assets('/Game/DropZone/Weapons/Imported', recursive=True, include_folder=False):
 a=unreal.load_asset(p)
 if a and a.get_class().get_name() in ['StaticMesh','SkeletalMesh']:
  unreal.log('MESH '+p+' '+a.get_class().get_name())
