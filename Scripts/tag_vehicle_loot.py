import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
ammo=[a for a in actors if 'Loot_Ammo' in [str(t) for t in a.tags]]
med=[a for a in actors if 'Loot_Med' in [str(t) for t in a.tags]]
# Spread the new vehicle supplies across the existing loot clusters.
fuel_targets=ammo[::12]
repair_targets=med[5::12]
for a in fuel_targets:
    tags=[t for t in a.tags if str(t)!='Loot_Ammo']
    tags.append('Loot_Fuel')
    a.tags=tags
for a in repair_targets:
    tags=[t for t in a.tags if str(t)!='Loot_Med']
    tags.append('Loot_Repair')
    a.tags=tags
unreal.EditorLevelLibrary.save_current_level()
unreal.log('TAGGED FUEL '+str(len(fuel_targets))+' REPAIR '+str(len(repair_targets)))
