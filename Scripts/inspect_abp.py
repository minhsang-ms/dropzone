import unreal
bp=unreal.load_asset('/Game/Characters/KinemIQ/ABP_KinemIQ')
unreal.log('BP='+str(bp))
for g in bp.get_editor_property('function_graphs'):
    unreal.log('GRAPH '+str(g)+' class='+g.get_class().get_name())
    try:
      for n in g.get_editor_property('nodes'):
       unreal.log(' NODE '+str(n)+' class='+n.get_class().get_name())
       for p in n.get_editor_property('pins'):
        unreal.log('  PIN '+p.get_name()+' dir='+str(p.get_editor_property('direction')))
    except Exception as e: unreal.log_warning(str(e))
unreal.EditorAssetLibrary.save_asset('/Game/Characters/KinemIQ/ABP_KinemIQ')
