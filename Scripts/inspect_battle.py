import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyale')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
from collections import Counter
unreal.log('BATTLE ACTORS '+str(len(actors)))
unreal.log(str(Counter([a.get_class().get_name() for a in actors]).most_common(20)))
unreal.log('ARENA SPAWNPOINTS '+str(len([a for a in actors if 'SpawnPoint' in a.get_class().get_name()])))
