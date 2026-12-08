"""Inspect imported assets and prove mesh scale and local-pivot correspondence."""
import json


def run():
    def call(name, args):
        return execute_tool(name, json.dumps(args))['returnValue']

    asset_tools = 'editor_toolset.toolsets.asset.AssetTools.'
    mesh_tools = 'editor_toolset.toolsets.static_mesh.StaticMeshTools.'
    objects = 'editor_toolset.toolsets.object.ObjectTools.'
    folder = '/Game/Environment/StartTown/MC_House_Seabreeze'
    assets = call(asset_tools+'find_assets', {'folder_path': folder, 'name': '', 'recursive': True})
    classes = {}
    properties = {}
    for path in assets:
        asset = {'refPath': path+'.'+path.split('/')[-1]}
        asset_type = call(asset_tools+'get_asset_class', {'asset_path': path})
        classes.setdefault(asset_type, []).append(asset)
        if asset_type not in properties:
            properties[asset_type] = call(objects+'list_properties', {'instance': asset})
    meshes = []
    errors = []
    for part in DATA['parts']:
        name = 'SM_Seabreeze_' + part['name']
        mesh = {'refPath': folder+'/'+name+'.'+name}
        bounds = call(mesh_tools+'get_bounds', {'mesh': mesh})
        triangles = call(mesh_tools+'get_triangle_count', {'mesh': mesh, 'lod_index': 0})
        expected = [(part['bounds'][1][i]-part['bounds'][0][i])*100 for i in range(3)]
        dimensions = [bounds['max'][k]-bounds['min'][k] for k in ['x', 'y', 'z']]
        if max(abs(a-b) for a, b in zip(expected, dimensions)) >= .02:
            errors.append({'name': part['name'], 'expected': expected, 'received': dimensions})
        if max(abs(bounds['max'][k]+bounds['min'][k]) for k in ['x', 'y', 'z']) >= .02:
            errors.append({'name': part['name'], 'error': 'pivot_not_centred'})
        if triangles != part['triangles']:
            errors.append({'name': part['name'], 'error': 'triangle_count'})
        meshes.append({'name': part['name'], 'mesh': mesh, 'bounds': bounds, 'triangles': triangles})
    first = meshes[0]['mesh']
    slots = call(mesh_tools+'get_material_slots', {'mesh': first})
    materials = [call(mesh_tools+'get_material', {'mesh': first, 'slot_name': slot}) for slot in slots]
    return {'classes': classes, 'class_properties': properties, 'meshes': meshes, 'errors': errors,
            'example_materials': materials,
            'box_properties': call(objects+'list_properties', {'instance': {'refPath': '/Script/Engine.BoxComponent'}})}
