import os, unreal
for p in [r'E:\Game\Pubg\DropZonePrototype\Content\Maps\Map_TestMap.umap', r'E:\Game\Pubg\DropZonePrototype\Content\Maps\DropZone_Battle.umap', r'E:\Game\Pubg\DropZonePrototype\Content\Maps\BattleRoyale.umap']:
    if os.path.exists(p):
        os.remove(p)
        unreal.log('REMOVED FILE '+p)
