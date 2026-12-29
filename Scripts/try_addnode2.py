import unreal
bp=unreal.load_asset('/Game/Characters/KinemIQ/ABP_KinemIQ'); g=bp.get_animation_graphs()[0]; node=unreal.AnimGraphNode_StateMachine()
for args in [((node,True,False),),([node,True,False],),(node,)]:
 try: unreal.log('TRY '+str(args)+' => '+str(g.call_method('AddNode',*args)))
 except Exception as e: unreal.log_error('ERR '+str(e))
