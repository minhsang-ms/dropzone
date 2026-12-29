import unreal
MAP='/Game/Maps/BattleRoyaleFinal'
world=unreal.EditorLoadingAndSavingUtils.load_map(MAP)
base='/Game/Materials/Map/'
mats={n:unreal.load_asset(base+n) for n in ['Wall','Roof','Road','Ground','Tree','Loot']}
for n,mat in mats.items():
    if not mat: continue
    exprs=unreal.MaterialEditingLibrary.get_material_expressions(mat)
    if exprs:
        try: unreal.MaterialEditingLibrary.connect_material_property(exprs[0], '', unreal.MaterialProperty.MP_BASE_COLOR)
        except Exception as e: unreal.log_warning('CONNECT '+n+' '+str(e))
    unreal.EditorAssetLibrary.save_asset(base+n)
actors=unreal.EditorLevelLibrary.get_all_level_actors()
count=0
for a in actors:
    comp=a.get_component_by_class(unreal.StaticMeshComponent)
    if not comp: continue
    label=a.get_actor_label()
    low=label.lower()
    mat=mats['Wall']
    if any(k in low for k in ['road','bridge','sea']): mat=mats['Road']
    elif any(k in low for k in ['roof','dropplane','vehicle']): mat=mats['Roof']
    elif any(k in low for k in ['tree','hill','island']): mat=mats['Tree']
    elif 'loot' in low: mat=mats['Loot']
    elif any(k in low for k in ['ground','land']): mat=mats['Ground']
    if mat:
        slots=max(1,comp.get_num_materials())
        for i in range(slots): comp.set_material(i,mat)
        count+=1
unreal.EditorLoadingAndSavingUtils.save_map(world,MAP)
unreal.EditorAssetLibrary.save_directory('/Game/Materials/Map',False,True)
unreal.log('ASSIGNED MAP MATERIALS '+str(count))
