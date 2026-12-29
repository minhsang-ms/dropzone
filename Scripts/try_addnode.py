import unreal
bp=unreal.load_asset('/Game/Characters/KinemIQ/ABP_KinemIQ')
g=bp.get_animation_graphs()[0]
unreal.log('GRAPH METHODS '+str([x for x in dir(g) if 'call' in x.lower() or 'node' in x.lower()]))
node=unreal.AnimGraphNode_StateMachine()
try:
 unreal.log('CALL '+str(g.call_method('AddNode',node,True,False)))
except Exception as e: unreal.log_error('CALLERR '+str(e))
