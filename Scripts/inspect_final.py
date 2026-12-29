import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
from collections import Counter
unreal.log('FINAL ACTORS '+str(len(actors)))
unreal.log(str(Counter([a.get_class().get_name() for a in actors]).most_common(30)))
unreal.log('MANAGERS '+str([(a.get_name(),a.get_class().get_name()) for a in actors if 'Spawner' in a.get_class().get_name() or 'Manager' in a.get_class().get_name()]))
