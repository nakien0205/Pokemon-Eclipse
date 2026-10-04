"""Finish coast extent, pixel sampling, and non-walkable decorative surfaces."""
# Uses compose_exterior.py helpers.


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning',{})['returnValue']
    source='D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/StartTown/'
    for name in ['Beach','ShoreFoam','WetSand']:
        existing=call('editor_toolset.toolsets.asset.AssetTools.find_assets',{'folder_path':ROOT+'/'+name,
            'name':'SM_StartTown_'+name+'Extended','recursive':False})['returnValue']
        if not existing:
            call('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file',{
                'folder_path':ROOT+'/'+name,'asset_name':'SM_StartTown_'+name+'Extended',
                'source_file':source+'SM_StartTown_'+name+'.fbx','import_materials':False,
                'import_textures':False,'combine_meshes':True})
        actor=next(a for a in find('ST_'+name) if label(a)=='ST_'+name)
        comp=next(c for c in components(actor) if 'StaticMeshComponent' in c['refPath'])
        oldmesh={'refPath':ROOT+'/'+name+'/SM_StartTown_'+name+'.SM_StartTown_'+name}
        newmesh={'refPath':ROOT+'/'+name+'/SM_StartTown_'+name+'Extended.SM_StartTown_'+name+'Extended'}
        slots=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_material_slots',{'mesh':oldmesh})['returnValue']
        for slot in slots:
            mat=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_material',{'mesh':oldmesh,'slot_name':slot})['returnValue']
            call('editor_toolset.toolsets.static_mesh.StaticMeshTools.set_material',{'mesh':newmesh,'slot_name':slot,'material':mat})
        props(comp,{'staticMesh':newmesh})
    textures=call('editor_toolset.toolsets.asset.AssetTools.find_assets',{
        'folder_path':ROOT,'name':'','recursive':True,
        'asset_type':{'refPath':'/Script/Engine.Texture2D'}})['returnValue']
    for path in textures:
        props({'refPath':path+'.'+path.rsplit('/',1)[-1]},{'filter':'TF_Nearest'})
    no_collision=['ST_Sea3D','ST_ShoreFoam','ST_WetSand','ST_Beach',
        'ST_ObservatoryDome','ST_TelescopeMount','ST_TelescopeTube','ST_TelescopeLens']
    for name in no_collision:
        for actor in find(name):
            if label(actor)!=name:continue
            for comp in components(actor):
                if 'StaticMeshComponent' in comp['refPath']:
                    props(comp,{'bUseDefaultCollision':False,
                        'bodyInstance':{'collisionProfileName':'NoCollision','collisionEnabled':'NoCollision'}})
    return {'textures_nearest':textures,'decorative_no_collision':no_collision}
