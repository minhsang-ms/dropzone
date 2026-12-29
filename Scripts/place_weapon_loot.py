import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
meshes={
    'Loot_Gun': unreal.load_asset('/Game/DropZone/Weapons/Imported/m24.m24'),
    'Loot_Ammo': unreal.load_asset('/Game/DropZone/Weapons/Imported/ammo_M_Magazine_0.ammo_M_Magazine_0'),
    'Loot_Attachment': unreal.load_asset('/Game/DropZone/Weapons/Imported/CQBSS_CQBSS_0.CQBSS_CQBSS_0'),
    'Loot_Melee': unreal.load_asset('/Game/DropZone/Weapons/Imported/Object_61.Object_61'),
    'Loot_Med': unreal.load_asset('/Engine/BasicShapes/Cylinder.Cylinder'),
    'Loot_Armor': unreal.load_asset('/Engine/BasicShapes/Sphere.Sphere'),
    'Loot_Grenade': unreal.load_asset('/Engine/BasicShapes/Sphere.Sphere'),
}
count=0
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    tags=[str(t) for t in a.tags]
    kind=next((t for t in meshes if t in tags),None)
    mesh=meshes.get(kind)
    if kind and mesh:
        comp=a.get_component_by_class(unreal.StaticMeshComponent)
        if comp:
            comp.set_static_mesh(mesh)
            comp.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
            scale={'Loot_Gun':4.5,'Loot_Ammo':1.8,'Loot_Attachment':1.3,'Loot_Melee':1.5,
                   'Loot_Med':0.5,'Loot_Armor':0.7,'Loot_Grenade':0.45}.get(kind,1.0)
            a.set_actor_scale3d(unreal.Vector(scale,scale,scale))
            a.set_actor_rotation(unreal.Rotator(0,45,0),False)
            count += 1
unreal.EditorLevelLibrary.save_current_level()
unreal.log('Placed 3D weapon and item meshes in '+str(count)+' loot locations')
