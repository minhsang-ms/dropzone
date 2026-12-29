import unreal
path=r"E:\Game\Pubg\DropZonePrototype\SourceAssets\FBX\m416_clean.fbx"
t=unreal.AssetImportTask(); t.filename=path; t.destination_path='/Game/DropZone/Weapons/ImportedSkeletalClean'; t.automated=True; t.save=True
o=unreal.FbxImportUI(); o.import_mesh=True; o.import_materials=True; o.import_textures=True; o.import_as_skeletal=True; o.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH; t.options=o
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); unreal.EditorAssetLibrary.save_directory('/Game/DropZone/Weapons/ImportedSkeletalClean',False,True); unreal.log('Clean M416 imported')
