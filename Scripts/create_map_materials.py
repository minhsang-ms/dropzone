import unreal
asset_tools=unreal.AssetToolsHelpers.get_asset_tools()

def make_mat(name,color):
    path='/Game/Materials/Map/'+name
    if unreal.EditorAssetLibrary.does_asset_exist(path): return unreal.load_asset(path)
    mat=asset_tools.create_asset(name,'/Game/Materials/Map',unreal.Material,unreal.MaterialFactoryNew())
    expr=unreal.MaterialExpressionVectorParameter(mat)
    expr.set_editor_property('parameter_name','Color')
    expr.set_editor_property('default_value',unreal.LinearColor(*color))
    try:
        mat.set_editor_property('base_color',expr)
    except Exception as e:
        unreal.log_warning('BASE '+name+' '+str(e))
    unreal.EditorAssetLibrary.save_asset(path)
    return mat
for n,c in [('Wall',(0.32,0.38,0.45,1)),('Roof',(0.12,0.16,0.20,1)),('Road',(0.06,0.07,0.08,1)),('Ground',(0.18,0.27,0.12,1)),('Tree',(0.08,0.22,0.06,1)),('Loot',(0.85,0.18,0.03,1))]: make_mat(n,c)
unreal.log('MATERIALS DONE')
