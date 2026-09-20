"""Import only the approved runtime copies through Unreal's official tools."""
import json

ROOT='/Game/Environment/Ground/Wind'
SOURCE='D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/Ground'
VARIANTS={'Ground_TurfUpright':['Surface','Upright'], 'Ground_TurfRaisedPixels':['Surface','RaisedPixels'], 'Ground_TurfMixed':['Surface','Upright','RaisedPixels']}

def call(name,args):
    return execute_tool(name,json.dumps(args))

def exists(path):
    return call('editor_toolset.toolsets.asset.AssetTools.exists',{'path':path})['returnValue']

def load(path):
    return call('editor_toolset.toolsets.asset.AssetTools.load_asset',{'asset_path':path})['returnValue']

def texture(name,source):
    path=ROOT+'/Textures/'+name
    if exists(path):
        return load(path)
    return call('editor_toolset.toolsets.texture.TextureTools.import_file',{'folder_path':ROOT+'/Textures','asset_name':name,'source_file':source})['returnValue'][0]

def run():
    result={'textures':{},'meshes':{}}
    result['textures']['palette']=texture('T_GroundWindPalette',SOURCE+'/Wind/Ground_WindPalette.png')
    for variant,roles in VARIANTS.items():
        result['textures'][variant]=texture('T_'+variant+'_BaseColor',SOURCE+'/'+variant+'/'+variant+'_BaseColor.png')
        for role in roles:
            name='SM_'+variant+'_'+role
            path=ROOT+'/'+variant+'/'+name
            if exists(path):
                mesh=load(path)
            else:
                imported=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file',{'folder_path':ROOT+'/'+variant,'asset_name':name,'source_file':SOURCE+'/Wind/'+name+'.fbx','import_materials':False,'import_textures':False,'combine_meshes':True})['returnValue']
                mesh=imported[0]
            result['meshes'][name]={'asset':mesh,'bounds':call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_bounds',{'mesh':mesh})['returnValue'],'slots':call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_material_slots',{'mesh':mesh})['returnValue'],'triangles':call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_triangle_count',{'mesh':mesh})['returnValue']}
    result['texture_properties']=call('editor_toolset.toolsets.object.ObjectTools.list_properties',{'instance':result['textures']['palette']})['returnValue']
    result['mesh_properties']=call('editor_toolset.toolsets.object.ObjectTools.list_properties',{'instance':result['meshes']['SM_Ground_TurfUpright_Upright']['asset']})['returnValue']
    return result
