import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/Map_Arena0')
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    if a.get_class().get_name()=='BP_EnemySpawnManager_C':
        print('MANAGER',a.get_name())
        for p in ['spawn_waves','level_to_complete','go_to_demo_on_complete']:
            try: print(p,a.get_editor_property(p))
            except Exception as e: print('ERR',p,e)
    if a.get_class().get_name()=='BP_SpawnPoint_C': print('SPAWN',a.get_name(),a.get_actor_location())
