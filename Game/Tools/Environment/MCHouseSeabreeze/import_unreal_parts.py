"""Import the centred mesh export without merging independent house parts."""
import json


def run():
    def call(name, args):
        return execute_tool(name, json.dumps(args))['returnValue']

    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})
    folder = '/Game/Environment/StartTown/MC_House_Seabreeze'
    assert not call('editor_toolset.toolsets.asset.AssetTools.find_assets',
                    {'folder_path': folder, 'name': '', 'recursive': True})
    imported = call('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file', {
        'folder_path': folder, 'asset_name': 'SM_Seabreeze', 'source_file': DATA['fbx'],
        'import_materials': True, 'import_textures': True, 'combine_meshes': False})
    return {'imported': imported, 'folder': folder}
