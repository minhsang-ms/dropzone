import unreal
bp=unreal.load_asset('/Game/Characters/KinemIQ/ABP_KinemIQ')
g=bp.get_animation_graphs()[0]
ns=g.get_graph_nodes_of_class(unreal.AnimGraphNode_StateMachine)
unreal.log('SMCOUNT '+str(len(ns)))
for n in ns:
 unreal.log('NODE '+str(n)+' props '+str([x for x in dir(n) if 'graph' in x.lower() or 'state' in x.lower()]))
 try: unreal.log('EDITORGRAPH '+str(n.get_editor_property('editor_state_machine_graph')))
 except Exception as e: unreal.log('ERR '+str(e))
