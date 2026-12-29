import unreal
for name in ['/Game/Maps/Map_Arena0','/Game/Maps/Map_TestMap','/Game/Maps/DemoComplete']:
    if unreal.EditorAssetLibrary.does_asset_exist(name):
        unreal.EditorLevelLibrary.load_level(name)
        actors=unreal.EditorLevelLibrary.get_all_level_actors()
        print('MAP',name,'ACTORS',len(actors))
        from collections import Counter
        print(Counter([a.get_class().get_name() for a in actors]).most_common(20))
