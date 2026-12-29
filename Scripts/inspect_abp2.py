import unreal
bp=unreal.load_asset('/Game/Characters/KinemIQ/ABP_KinemIQ')
for g in bp.get_animation_graphs():
 unreal.log('GRAPH '+str(g)+' class='+g.get_class().get_name())
 unreal.log('GD '+str([x for x in dir(g) if 'node' in x.lower() or 'graph' in x.lower()]))
 try:
  nodes=g.get_editor_property('nodes')
  unreal.log('NODES '+str(nodes))
 except Exception as e: unreal.log('ERR '+str(e))
