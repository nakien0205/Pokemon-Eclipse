"""Prevent invisible movement blockers from contributing depth or shadow geometry."""
# Uses compose_exterior.py helpers.


def run():
    actors=call('editor_toolset.toolsets.scene.SceneTools.get_actors_in_folder',{
        'folder_path':'StartTown/Collision','recursive':True})['returnValue']
    repaired=[]
    for actor in actors:
        for comp in components(actor):
            if 'StaticMeshComponent' in comp['refPath']:
                props(comp,{'bVisible':False,'bHiddenInGame':True,'bRenderInMainPass':False,
                    'bRenderInDepthPass':False,'bUseAsOccluder':False,'castShadow':False})
        repaired.append(label(actor))
    return {'nonrendering_blockers':repaired}
