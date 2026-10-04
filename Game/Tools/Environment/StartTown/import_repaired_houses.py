"""Import and assign StartTown-specific corrected house mesh versions."""
# Uses compose_exterior.py helpers.


def run():
    results=[]
    source='D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/StartTown/'
    for name,source_name,actor_name in [
        ('HouseProportionalRepaired','HouseProportionalRepaired','ST_PlayerHouse'),
        ('HouseCompactRepaired','HouseCompactRepaired','ST_RivalHouse'),
        ('ObservatoryClosedRoof','Observatory','ST_Observatory')]:
        path=ROOT+'/'+name+'/SM_StartTown_'+name
        existing=call('editor_toolset.toolsets.asset.AssetTools.find_assets',{
            'folder_path':ROOT+'/'+name,'name':'SM_StartTown_'+name,'recursive':False})['returnValue']
        if not existing:
            call('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file',{
                'folder_path':ROOT+'/'+name,'asset_name':'SM_StartTown_'+name,
                'source_file':source+'SM_StartTown_'+source_name+'.fbx',
                'import_materials':True,'import_textures':True,'combine_meshes':True})
        mesh={'refPath':path+'.SM_StartTown_'+name}
        actor=next(a for a in find(actor_name) if label(a)==actor_name)
        comp=next(c for c in components(actor) if 'StaticMeshComponent' in c['refPath'])
        props(comp,{'staticMesh':mesh})
        results.append({'actor':actor_name,'mesh':mesh})
    return {'assigned':results}
