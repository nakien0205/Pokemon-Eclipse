"""Import and place the four independently editable exterior path segments."""
# Uses compose_exterior.py helpers.


def run():
    result=[]
    source='D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/StartTown/'
    for name in ['PathCentral','PathHomeLane','PathRoute1','PathRoute2']:
        imported=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file',{
            'folder_path':ROOT+'/'+name,'asset_name':'SM_StartTown_'+name,
            'source_file':source+'SM_StartTown_'+name+'.fbx','import_materials':True,
            'import_textures':True,'combine_meshes':True})['returnValue']
        actor=add(ROOT+'/'+name+'/SM_StartTown_'+name,'ST_'+name,0,0,0,group='Paths')
        result.append({'imported':imported,'actor':actor})
    return {'paths':result}
