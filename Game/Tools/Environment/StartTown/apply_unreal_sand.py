"""Assign a locally editable instance of Epic's installed Landmass sand material."""
# Uses compose_exterior.py helpers.


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})['returnValue']
    beach = next(a for a in find('ST_Beach') if label(a) == 'ST_Beach')
    comp = next(c for c in components(beach) if 'StaticMeshComponent' in c['refPath'])
    instance = {'refPath': ROOT+'/Beach/MI_StartTown_UnrealSand.MI_StartTown_UnrealSand'}
    props(comp, {'overrideMaterials': [instance]})
    return {'beach': beach, 'material': instance,
        'properties': call('editor_toolset.toolsets.object.ObjectTools.get_properties',
            {'instance': instance, 'properties': ['parent', 'scalarParameterValues', 'vectorParameterValues']}),
        'editable_parameters': call('editor_toolset.toolsets.material_instance.MaterialInstanceTools.list_parameters',
            {'material': instance})}
