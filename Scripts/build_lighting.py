import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
result=sub.build_light_maps()
unreal.log('LIGHTING_BUILD_RESULT '+str(result))
unreal.EditorLevelLibrary.save_current_level()

