import unreal
unreal.log('MP '+str([x for x in dir(unreal.MaterialProperty) if 'BASE' in x.upper()]))
unreal.log('DOC '+str(unreal.MaterialEditingLibrary.connect_material_property.__doc__))
