"""Attach one bounded batch of independent visual parts to the existing house."""
import json


def run():
    def call(name, args):
        return execute_tool(name, json.dumps(args))['returnValue']

    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})
    actor = DATA['actor']
    actor_tools = 'editor_toolset.toolsets.actor.ActorTools.'
    objects = 'editor_toolset.toolsets.object.ObjectTools.'
    assert call(actor_tools+'get_label', {'actor': actor}) == 'ST_PlayerHouse'
    existing = call(actor_tools+'get_components', {'actor': actor})
    names = [component['refPath'].split('.')[-1] for component in existing]
    result = []
    for part in DATA['parts']:
        name = 'Seabreeze_' + part['name']
        assert name not in names, name
        component = call(actor_tools+'add_component', {'owner': actor,
            'component_type': {'refPath': '/Script/Engine.StaticMeshComponent'}, 'name': name})
        location = dict(zip(['x', 'y', 'z'],
                           [part['center'][0]*100, -part['center'][1]*100, part['center'][2]*100]))
        values = {'staticMesh': part['mesh'], 'relativeLocation': location,
                  'relativeRotation': {'pitch': 0, 'yaw': 0, 'roll': 0},
                  'relativeScale3D': {'x': 1, 'y': 1, 'z': 1},
                  'mobility': 'Static', 'bVisible': False,
                  'bodyInstance': {'collisionEnabled': 'NoCollision', 'bSimulatePhysics': False}}
        assert call(objects+'set_properties', {'instance': component, 'values': json.dumps(values)})
        result.append({'name': part['name'], 'component': component, 'mesh': part['mesh']})
    return {'parts': result, 'actor': actor}
