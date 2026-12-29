import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
from collections import Counter
unreal.log('FINAL MAP ACTORS '+str(len(actors)))
unreal.log('SPAWN POINT CLASS COUNT '+str(sum(1 for a in actors if 'SpawnPoint' in a.get_class().get_name())))
unreal.log('PLANE PARTS '+str(sum(1 for a in actors if 'DropPlane' in [str(t) for t in a.tags])))
unreal.log('LOOT GUNS '+str(sum(1 for a in actors if 'Loot_Gun' in [str(t) for t in a.tags])))
