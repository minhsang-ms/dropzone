import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
navs=[a for a in unreal.EditorLevelLibrary.get_all_level_actors() if a.get_class().get_name()=='RecastNavMesh']
unreal.log('NAV COUNT '+str(len(navs)))
for nav in navs[:1]:
    for p in ['runtime_generation','b_force_rebuild_on_load','b_auto_draw','b_enable_drawing','b_enable_collisions','tile_size_uu','cell_size','cell_height','agent_radius','agent_height','agent_max_slope','agent_max_step_height']:
        try: unreal.log('PROP '+p+'='+str(nav.get_editor_property(p)))
        except Exception as e: unreal.log('FAIL '+p+' '+str(e))
