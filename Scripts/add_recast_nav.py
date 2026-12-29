import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
navs=[a for a in actors if a.get_class().get_name()=='RecastNavMesh']
unreal.log('NAV BEFORE '+str(len(navs)))
if not navs:
    nav=unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.RecastNavMesh, unreal.Vector(0,0,0), unreal.Rotator(0,0,0))
    unreal.log('NAV SPAWN '+str(nav))
    if nav:
        nav.set_actor_label('BattleRoyale_RecastNavMesh')
        for prop,val in [('runtime_generation',1),('tile_size_uu',544.0),('cell_size',1.0),('cell_height',1.0),('agent_radius',35.0),('agent_height',144.0)]:
            try:
                nav.set_editor_property(prop,val); unreal.log('SET '+prop)
            except Exception as e: unreal.log_warning('SETFAIL '+prop+' '+str(e))
unreal.EditorLevelLibrary.save_current_level()
