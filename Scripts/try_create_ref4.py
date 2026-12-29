import unreal
bp=unreal.load_asset('/Game/Characters/KinemIQ/ABP_KinemIQ'); g=bp.get_animation_graphs()[0]; n=unreal.AnimStateNode()
for loc in [unreal.Vector2D(100,100),(100,100),unreal.IntPoint(100,100)]:
 try: unreal.log('TRY '+str(unreal.BlueprintEditorLibrary.create_node_from_reference(g,n,loc)))
 except Exception as e: unreal.log_error('ERR '+str(e))
