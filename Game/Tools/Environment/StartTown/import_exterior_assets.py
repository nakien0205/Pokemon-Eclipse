"""Import only the newly authored StartTown exterior meshes."""
import json

ROOT='/Game/Environment/StartTown'
SOURCE='D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/StartTown'
NAMES=['Beach','Sea3D','ShoreFoam','WetSand','Observatory','ObservatoryDome','TelescopeMount','TelescopeTube','TelescopeLens']


def import_mesh(name):
    return execute_tool('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file',json.dumps({
        'folder_path':ROOT+'/'+name,'asset_name':'SM_StartTown_'+name,
        'source_file':SOURCE+'/SM_StartTown_'+name+'.fbx','import_materials':True,
        'import_textures':True,'combine_meshes':True}))['returnValue']


def bounds(mesh):
    return execute_tool('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_bounds',json.dumps({'mesh':mesh}))['returnValue']


def run():
    result={}
    for name in NAMES:
        assets=import_mesh(name)
        result[name]={'assets':assets,'bounds':bounds(assets[0])}
    return result
