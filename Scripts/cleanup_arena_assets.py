import unreal
unreal.EditorLevelLibrary.load_level('/Game/Maps/BattleRoyaleFinal')
for p in ['/Game/Maps/Map_Arena0','/Game/Maps/Map_TestMap','/Game/Maps/DropZone_Battle','/Game/Maps/DemoComplete','/Game/Maps/Menu','/Game/Maps/Brushes/Arena0_Brush_StaticMesh','/Game/Maps/Brushes/Box_Brush16_StaticMesh']:
    if unreal.EditorAssetLibrary.does_asset_exist(p):
        ok=unreal.EditorAssetLibrary.delete_asset(p)
        unreal.log('DELETE '+p+' '+str(ok))
unreal.EditorAssetLibrary.save_directory('/Game/Maps',False,True)
