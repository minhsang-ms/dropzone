import unreal, math, random

# Original 8 km-class island blockout with a coherent town and road layout.
MAP = '/Game/Maps/BattleRoyaleFinal'
CUBE = '/Engine/BasicShapes/Cube.Cube'
PLANE = '/Engine/BasicShapes/Plane.Plane'
CYLINDER = '/Engine/BasicShapes/Cylinder.Cylinder'
HOUSE_ASSET = '/Game/Environment/House_Soviet/StaticMeshes/House_Soviet.House_Soviet'
TREE_ASSET = '/Game/Environment/Tree_Pine/StaticMeshes/Tree_Pine.Tree_Pine'
APARTMENT_ASSET = '/Game/Environment/Apartment_3F/StaticMeshes/Apartment_3F.Apartment_3F'
VEHICLE_ASSET = '/Game/Environment/Vehicle_Sedan/StaticMeshes/Vehicle_Sedan.Vehicle_Sedan'

if unreal.EditorAssetLibrary.does_asset_exist(MAP):
    world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
else:
    world = unreal.EditorLevelLibrary.new_level(MAP)
if not world:
    raise RuntimeError('Could not open the battle royale map')
# Clear the existing level in-place. This avoids the commandlet validation race
# that occurs when deleting and recreating a package in one editor session.
for existing in list(unreal.EditorLevelLibrary.get_all_level_actors()):
    unreal.EditorLevelLibrary.destroy_actor(existing)

cube_mesh = unreal.load_asset(CUBE)
plane_mesh = unreal.load_asset(PLANE)
cylinder_mesh = unreal.load_asset(CYLINDER)
house_mesh = unreal.load_asset(HOUSE_ASSET)
tree_mesh = unreal.load_asset(TREE_ASSET)
apartment_mesh = unreal.load_asset(APARTMENT_ASSET)
vehicle_mesh = unreal.load_asset(VEHICLE_ASSET)

def spawn(cls, loc, scale=(1, 1, 1), label='', mesh=None, rot=(0, 0, 0), tags=None):
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(*rot))
    if not actor:
        unreal.log_error('spawn failed ' + label)
        return None
    actor.set_actor_scale3d(unreal.Vector(*scale))
    if label:
        actor.set_actor_label(label)
    if mesh is not None:
        comp = actor.get_component_by_class(unreal.StaticMeshComponent)
        if comp:
            comp.set_static_mesh(mesh)
            if tags and 'DropPlane' in tags:
                comp.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
    if tags:
        for tag in tags:
            actor.tags.append(tag)
    return actor

def cube(loc, scale, label, rot=(0, 0, 0), tags=None):
    return spawn(unreal.StaticMeshActor, loc, scale, label, cube_mesh, rot, tags)

def road(x, y, sx, sy, label, rot=0):
    return cube((x, y, 35), (sx, sy, 0.06), label, rot=(0, 0, rot))

def house(cx, cy, name, sx=3.4, sy=2.8, angle=0):
    if house_mesh:
        spawn(unreal.StaticMeshActor, (cx, cy, 0), (1, 1, 1), name + '_DetailedHouse', house_mesh, rot=(0, 0, angle))
    else:
        cube((cx, cy, 45), (sx, sy, 0.22), name + '_Floor', rot=(0, 0, angle))
    cube((cx - 95, cy - 55, 90), (0.28, 0.28, 0.18), name + '_Loot_Gun', tags=['Loot', 'Loot_Gun'])
    cube((cx + 80, cy + 35, 88), (0.18, 0.18, 0.18), name + '_Loot_Med', tags=['Loot', 'Loot_Med'])
    cube((cx - 150, cy + 120, 90), (0.20, 0.20, 0.18), name + '_Loot_Ammo', tags=['Loot', 'Loot_Ammo'])
    cube((cx + 145, cy - 110, 90), (0.20, 0.20, 0.18), name + '_Loot_Armor', tags=['Loot', 'Loot_Armor'])
    cube((cx + 10, cy - 130, 90), (0.16, 0.16, 0.18), name + '_Loot_Attachment', tags=['Loot', 'Loot_Attachment'])
    cube((cx - 10, cy + 140, 90), (0.16, 0.16, 0.18), name + '_Loot_Melee', tags=['Loot', 'Loot_Melee'])
    cube((cx + 160, cy + 135, 90), (0.16, 0.16, 0.18), name + '_Loot_Grenade', tags=['Loot', 'Loot_Grenade'])

def warehouse(cx, cy, name):
    cube((cx, cy, 45), (5.8, 3.6, 0.22), name + '_Floor')
    cube((cx, cy - 180, 260), (5.8, 0.18, 4.1), name + '_Wall_S')
    cube((cx, cy + 180, 260), (5.8, 0.18, 4.1), name + '_Wall_N')
    cube((cx - 290, cy, 260), (0.18, 3.6, 4.1), name + '_Wall_W')
    cube((cx + 290, cy, 260), (0.18, 3.6, 4.1), name + '_Wall_E')
    cube((cx, cy, 590), (6.0, 3.8, 0.18), name + '_Roof')
    cube((cx - 110, cy - 70, 95), (0.28, 0.28, 0.18), name + '_Loot_Gun', tags=['Loot', 'Loot_Gun'])
    cube((cx + 100, cy - 70, 95), (0.20, 0.20, 0.18), name + '_Loot_Ammo', tags=['Loot', 'Loot_Ammo'])
    cube((cx - 210, cy + 60, 95), (0.20, 0.20, 0.18), name + '_Loot_Armor', tags=['Loot', 'Loot_Armor'])
    cube((cx + 210, cy + 60, 95), (0.16, 0.16, 0.18), name + '_Loot_Attachment', tags=['Loot', 'Loot_Attachment'])

def town(cx, cy, name, cols=3, rows=2, spacing=720):
    road(cx, cy, (cols * spacing) / 100.0, 0.55, name + '_Road')
    for row in range(rows):
        for col in range(cols):
            ox = (col - (cols - 1) / 2.0) * spacing
            oy = (row - (rows - 1) / 2.0) * 620
            house(cx + ox + random.uniform(-80, 80), cy + oy + random.uniform(-70, 70),
                  '%s_House_%02d' % (name, row * cols + col), angle=random.choice([0, 90]))

# Water and two connected land masses. The southern island is the military area.
spawn(unreal.StaticMeshActor, (0, 0, -145), (105, 105, 0.05), 'Sea', plane_mesh)
spawn(unreal.StaticMeshActor, (0, 850, -75), (46, 38, 0.72), 'ErangelLike_MainIsland', cylinder_mesh)
spawn(unreal.StaticMeshActor, (0, -3150, -75), (25, 18, 0.72), 'MilitaryIsland', cylinder_mesh)

# Main roads, a river crossing, and the bridge to the military island.
road(0, 850, 40, 0.7, 'Road_Main_EastWest')
road(0, 850, 0.7, 38, 'Road_Main_NorthSouth')
road(-2550, 850, 0.55, 18, 'Road_West_Coast')
road(2600, 850, 0.55, 18, 'Road_East_Coast')
road(0, -2050, 2.2, 0.45, 'Bridge_to_MilitaryIsland')
road(0, -3150, 20, 0.55, 'Military_MainRoad')
road(-1750, -900, 0.45, 12, 'Road_Central_West')
road(1850, -200, 0.45, 12, 'Road_Central_East')

# Vehicle spawn markers along the road network.
for i, (x, y, rot) in enumerate([(-2100, 850, 0), (1200, 850, 0), (0, -1200, 90), (2300, -950, 90), (-2700, -1150, 0)]):
    if vehicle_mesh:
        spawn(unreal.StaticMeshActor, (x, y, 95), (1, 1, 1), 'Vehicle_%02d' % i, vehicle_mesh, rot=(0, 0, rot), tags=['Vehicle'])
    else:
        cube((x, y, 95), (1.8, 0.9, 0.45), 'Vehicle_%02d' % i, rot=(0, 0, rot), tags=['Vehicle'])

# Distinct landing choices distributed around the island.
town(-2550, 1850, 'NorthHarbor', 3, 2)
town(-700, 1350, 'HillTown', 3, 2)
town(-1050, -250, 'CentralFarm', 4, 2)
town(2200, 1900, 'EastCity', 3, 2)
town(2450, -950, 'SouthEastTown', 3, 2)
town(-2700, -1150, 'WestPort', 3, 2)
warehouse(-3200, 2050, 'NorthHarbor_Warehouse')
warehouse(2800, 1900, 'EastCity_Warehouse')
warehouse(1550, -3050, 'Military_Warehouse_A')
warehouse(-1450, -3050, 'Military_Warehouse_B')

for i, (x, y, s) in enumerate([(-3600, 700, 8), (-1700, 2850, 10), (1200, 2700, 9), (3500, 700, 8), (1800, -1750, 9), (-2700, -1900, 7)]):
    spawn(unreal.StaticMeshActor, (x, y, 120), (s, s, 1.8), 'Hill_%02d' % i, cylinder_mesh)

if tree_mesh:
    for i, (x, y, scale) in enumerate([
        (-3300, 1300, 1.0), (-3000, 2600, 1.2), (-1800, 2300, 0.9),
        (-1300, 1800, 1.1), (1400, 2400, 1.2), (3200, 1500, 0.9),
        (3000, -400, 1.1), (1800, -1500, 1.2), (-2200, -1400, 1.0),
        (-3400, -800, 1.1), (900, -2800, 1.0), (-900, -2800, 1.2)]):
        spawn(unreal.StaticMeshActor, (x, y, 0), (scale, scale, scale), 'Tree_%02d' % i, tree_mesh)

if apartment_mesh:
    for i, (x, y, angle) in enumerate([(-1800, 1500, 0), (1700, 1850, 90), (2100, -850, 0), (-2350, -1150, 90)]):
        spawn(unreal.StaticMeshActor, (x, y, 0), (1, 1, 1), 'Apartment_3F_%02d' % i, apartment_mesh, rot=(0, 0, angle))

# Transport plane route. The C++ manager moves all tagged parts as one plane.
cube((-5200, 850, 3150), (8.0, 1.2, 0.45), 'DropPlane_Body', tags=['DropPlane'])
cube((-5050, 850, 3160), (1.5, 5.0, 0.12), 'DropPlane_Wing', tags=['DropPlane'])
cube((-5500, 850, 3180), (1.2, 2.0, 0.25), 'DropPlane_Tail', tags=['DropPlane'])
cube((-5850, 850, 3150), (1.0, 0.9, 0.35), 'DropPlane_Nose', tags=['DropPlane'])

spawn(unreal.PlayerStart, (0, 850, 2600), (1, 1, 1), 'BattleRoyale_PlayerDropStart', rot=(0, 90, 0))
manager_class = unreal.load_class(None, '/Script/BoomerShooter.EnemySpawnerManager')
if manager_class:
    spawn(manager_class, (0, 850, 0), (1, 1, 1), 'BattleRoyale_MatchManager')
spawn(unreal.NavMeshBoundsVolume, (0, 850, 0), (52, 48, 6), 'BattleRoyale_Navigation')

sun = spawn(unreal.DirectionalLight, (-3000, -3000, 5000), (1, 1, 1), 'BattleRoyale_Sun', rot=(-45, -35, 0))
if sun:
    comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    if comp: comp.set_editor_property('intensity', 7.0)
sky = spawn(unreal.SkyLight, (0, 850, 1200), (1, 1, 1), 'BattleRoyale_SkyLight')
if sky:
    comp = sky.get_component_by_class(unreal.SkyLightComponent)
    if comp: comp.set_editor_property('intensity', 1.0)
spawn(unreal.SkyAtmosphere, (0, 850, 0), (1, 1, 1), 'BattleRoyale_Atmosphere')
fog = spawn(unreal.ExponentialHeightFog, (0, 850, 0), (1, 1, 1), 'BattleRoyale_Fog')
if fog:
    comp = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    if comp: comp.set_editor_property('fog_density', 0.004)

unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
unreal.EditorAssetLibrary.save_directory('/Game/Maps', False, True)
unreal.log('Created island battle royale level with towns, bridges, roads, loot and aircraft route')
