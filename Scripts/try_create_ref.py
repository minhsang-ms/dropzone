import unreal
bp=unreal.load_asset('/Game/Characters/KinemIQ/ABP_KinemIQ'); g=bp.get_animation_graphs()[0]; n=unreal.AnimStateNode()
for args in [(n,g),(g,n),(n,)]:
 try: unreal.log('TRY '+str(args)+' '+str(unreal.BlueprintEditorLibrary.create_node_from_reference(*args)))
 except Exception as e: unreal.log_error('ERR '+str(e))
