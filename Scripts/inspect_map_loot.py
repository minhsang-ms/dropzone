import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
for a in actors:
    tags=[str(t) for t in a.tags]
    if any('Loot' in t for t in tags) or 'Loot' in a.get_name():
        unreal.log('LOOT '+a.get_name()+' '+str(a.get_actor_location())+' '+','.join(tags))
unreal.log('ACTORS '+str(len(actors)))
