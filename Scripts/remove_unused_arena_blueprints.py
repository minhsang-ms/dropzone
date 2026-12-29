import unreal
unused = [
 '/Game/Blueprints/Enemy/BP_EnemySpawnManager',
 '/Game/Blueprints/Enemy/BP_SpawnPoint',
 '/Game/Blueprints/Enemy/BP_EnemyNavigationPoint',
 '/Game/Blueprints/Enemy/BP_PlayerDamageZone',
 '/Game/Blueprints/Enemy/Enemies/BP_LineMover',
 '/Game/Blueprints/Enemy/Enemies/BP_Stationary',
 '/Game/Blueprints/Enemy/Enemies/BP_Suicider',
 '/Game/Blueprints/Enemy/AIControllers/BP_LineMover_AIController',
 '/Game/Blueprints/Enemy/AIControllers/BP_Stationary_AIController',
 '/Game/Blueprints/Enemy/AIControllers/BP_Suicider_AIController',
 '/Game/Blueprints/Level/BP_JumpPad',
 '/Game/Blueprints/Level/BP_TestInteraction',
 '/Game/Blueprints/Traps/BP_SpikeTrap',
]
for path in unused:
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.log('REMOVE '+path+' '+str(unreal.EditorAssetLibrary.delete_asset(path)))
unreal.EditorAssetLibrary.save_directory('/Game/Blueprints', False, True)
