import unreal
bp=unreal.load_asset('/Game/Characters/KinemIQ/ABP_KinemIQ')
unreal.log('DIR '+str([x for x in dir(bp) if 'graph' in x.lower() or 'function' in x.lower()]))
unreal.log('CLASS '+bp.get_class().get_name())
