import unreal
for c in ['AnimGraphNode_StateMachine','AnimStateNode','AnimStateConduitNode','AnimationStateMachineGraph','AnimGraphNode_SequencePlayer','AnimStateTransitionNode']:
 cls=getattr(unreal,c,None)
 unreal.log(c+'='+str(cls))
 if cls: unreal.log(str([x for x in dir(cls) if not x.startswith('_')]))
