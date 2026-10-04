"""Read dimensions and material slots needed for exterior placement."""
import json


def load(path):
    return execute_tool('editor_toolset.toolsets.asset.AssetTools.load_asset',json.dumps({'asset_path':path}))['returnValue']


def bounds(mesh):
    return execute_tool('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_bounds',json.dumps({'mesh':mesh}))['returnValue']


def slots(mesh):
    return execute_tool('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_material_slots',json.dumps({'mesh':mesh}))['returnValue']


def run():
    root='/Game/Environment/HauoliOutskirts/'
    names=['Paths/Path_Straight','Paths/Path_Corner','Paths/Path_Junction',
        'Trees/SM_Tropical_Canopy','Palms/Palm_CoconutUpright','Palms/Palm_ShorelineSwept',
        'RocksCliffs/Cliff_LedgeStraight','RocksCliffs/Rock_BoulderSmall',
        'Fences/Fence_GateClosed','Fences/Fence_WoodStraight','Bushes/Bush_Round']
    result={}
    for name in names[:-1]:
        short=name.split('/')[-1]
        mesh=load(root+name+'/'+(short if short.startswith('SM_') else 'SM_'+short))
        result[name]={'asset':mesh,'bounds':bounds(mesh),'slots':slots(mesh)}
    return result
