import unreal
unreal.log(str([x for x in dir(unreal.MaterialEditingLibrary) if 'connect' in x.lower() or 'expression' in x.lower()]))
