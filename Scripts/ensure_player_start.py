import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
starts=[a for a in actors if isinstance(a,unreal.PlayerStart)]
if not starts:
 a=unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-5200,850,3150), unreal.Rotator(0,0,0))
 a.set_actor_label('BattleRoyale_PlayerDropStart')
 unreal.log('Created player start')
else:
 starts[0].set_actor_location(unreal.Vector(-5200,850,3150),False,False)
 unreal.log('Moved existing player start')
unreal.EditorLevelLibrary.save_current_level()
