"""Replace the floating shoreline strips with slope-aligned editable surf assets."""
# Uses compose_exterior.py helpers.


def run():
    result=[]
    for name,label_name in [('SwashFoam','ST_ShoreFoam'),('DampSand','ST_WetSand')]:
        assets=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file',{
            'folder_path':ROOT+'/'+name,'asset_name':'SM_StartTown_'+name,
            'source_file':'D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/StartTown/SM_StartTown_'+name+'.fbx',
            'import_materials':True,'import_textures':True,'combine_meshes':True})['returnValue']
        actor=next(a for a in find(label_name) if label(a)==label_name)
        comp=next(c for c in components(actor) if 'StaticMeshComponent' in c['refPath'])
        props(comp,{'staticMesh':assets[0],'bUseDefaultCollision':False,
            'bodyInstance':{'collisionProfileName':'NoCollision','collisionEnabled':'NoCollision'}})
        if name=='SwashFoam':
            slots=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_material_slots',{'mesh':assets[0]})['returnValue']
            call('editor_toolset.toolsets.static_mesh.StaticMeshTools.set_material',{'mesh':assets[0],
                'slot_name':slots[0],'material':{'refPath':ROOT+'/Sea3D/M_StartTown_Swash.M_StartTown_Swash'}})
        result.append({'actor':label_name,'mesh':assets[0]})
    return {'assigned':result}
