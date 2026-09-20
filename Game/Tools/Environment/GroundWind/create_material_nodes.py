"""Official Unreal MCP orchestration: initialize the bounded Ground wind graph."""
import json

def call(tool, args):
    return execute_tool(tool, json.dumps(args))

def material(name):
    return call('editor_toolset.toolsets.material.MaterialTools.create_material', {'folder_path':'/Game/Environment/Ground/Wind/Materials','asset_name':name})['returnValue']

def expression(owner, kind, x, y):
    return call('editor_toolset.toolsets.material.MaterialTools.add_expression', {'material_or_function':owner,'expression_class':{'refPath':'/Script/Engine.MaterialExpression'+kind},'x':x,'y':y})['returnValue']

def properties(obj):
    return call('editor_toolset.toolsets.object.ObjectTools.list_properties', {'instance':obj})['returnValue']

def save(paths):
    return call('editor_toolset.toolsets.asset.AssetTools.save_assets', {'asset_paths':paths})['returnValue']

def run():
    root='/Game/Environment/Ground/Wind/Materials/'
    assert not call('editor_toolset.toolsets.asset.AssetTools.exists', {'path':root+'M_GroundGrassWind'})['returnValue']
    mat=material('M_GroundGrassWind')
    nodes={}
    for key,kind,x,y in [('palette','TextureSampleParameter2D',-700,-500),('roughness','ScalarParameter',-300,-350),('weight','VertexColor',-1000,300),('strength','ScalarParameter',-1000,0),('speed','ScalarParameter',-1000,150),('wind','MaterialFunctionCall',-350,100)]:
        nodes[key]=expression(mat,kind,x,y)
    result={'material':mat,'nodes':nodes,'properties':{key:properties(node) for key,node in nodes.items()},'material_properties':properties(mat)}
    assert save([root+'M_GroundGrassWind'])
    return result
