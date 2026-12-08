"""Activate the replacement and fit independent simple collision to its geometry."""
import json


def run():
    def call(name, args):
        return execute_tool(name, json.dumps(args))['returnValue']

    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})
    actor_tools = 'editor_toolset.toolsets.actor.ActorTools.'
    objects = 'editor_toolset.toolsets.object.ObjectTools.'
    actor = DATA['actor']
    components = call(actor_tools+'get_components', {'actor': actor})
    parts = [c for c in components if c['refPath'].split('.')[-1].startswith('Seabreeze_')]
    assert len(parts) == len(DATA['parts'])
    root = call(actor_tools+'get_root_component', {'actor': actor})
    assert call(objects+'set_properties', {'instance': root, 'values': json.dumps({
        'staticMesh': {'refPath': ''}, 'mobility': 'Static',
        'bodyInstance': {'collisionEnabled': 'NoCollision', 'collisionProfileName': 'NoCollision',
                         'bSimulatePhysics': False}})})
    transform = call(actor_tools+'get_actor_transform', {'actor': actor})
    transform['scale'] = {'x': 1.3, 'y': 1.3, 'z': 1.3}
    assert call(actor_tools+'set_actor_transform', {'actor': actor, 'xform': transform})
    for component in parts:
        assert call(objects+'set_properties', {'instance': component,
                                              'values': json.dumps({'bVisible': True})})
    colliders = []
    for box in DATA['colliders']:
        component = call(actor_tools+'add_component', {'owner': actor,
            'component_type': {'refPath': '/Script/Engine.BoxComponent'}, 'name': box['name']})
        minimum, maximum = box['bounds']
        center = [(a+b)*.5 for a,b in zip(minimum, maximum)]
        values = {'relativeLocation': dict(zip(['x','y','z'], [center[0]*100,-center[1]*100,center[2]*100])),
            'relativeScale3D': {'x':1,'y':1,'z':1},
            'boxExtent': dict(zip(['x','y','z'], [(b-a)*50 for a,b in zip(minimum,maximum)])),
            'mobility': 'Static', 'bHiddenInGame': True, 'bVisible': True,
            'castShadow': False, 'bUseAsOccluder': False,
            'bVisibleInRayTracing': False, 'bVisibleInReflectionCaptures': False,
            'bCanEverAffectNavigation': True, 'bGenerateOverlapEvents': False,
            'bodyInstance': {'collisionProfileName':'BlockAll', 'collisionEnabled':'QueryAndPhysics',
                             'objectType':'ECC_WorldStatic', 'bSimulatePhysics':False}}
        assert call(objects+'set_properties', {'instance': component, 'values': json.dumps(values)})
        colliders.append({'component': component, 'bounds': box['bounds']})
    obsolete = DATA['obsolete_boundary']
    assert call(actor_tools+'get_label', {'actor': obsolete}) == 'ST_PlayerHouseInteriorBoundary'
    call('editor_toolset.toolsets.scene.SceneTools.remove_from_scene', {'actor': obsolete})
    return {'actor': actor, 'transform': transform, 'parts': len(parts), 'colliders': colliders,
            'removed_obsolete_boundary': obsolete}
