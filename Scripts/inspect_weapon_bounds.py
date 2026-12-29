import unreal
for p in ['/Game/DropZone/Weapons/Imported/m24.m24','/Game/DropZone/Weapons/Imported/Preview_M24_D.Preview_M24_D','/Game/DropZone/Weapons/Imported/MI_AWM.MI_AWM']:
 a=unreal.load_asset(p)
 unreal.log(str(p)+' '+str(a)+' type '+str(type(a)))
 if a and hasattr(a,'get_bounds'): unreal.log('bounds '+str(a.get_bounds().box_extent))
