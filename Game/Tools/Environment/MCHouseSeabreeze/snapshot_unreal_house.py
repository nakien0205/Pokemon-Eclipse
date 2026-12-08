"""Record the editor-only house and surrounding actor state before replacement."""
import json


def run():
    def call(name, args):
        return execute_tool(name, json.dumps(args))['returnValue']

    actor_tools = 'editor_toolset.toolsets.actor.ActorTools.'
    objects = 'editor_toolset.toolsets.object.ObjectTools.'
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})
    level = call('editor_toolset.toolsets.scene.SceneTools.get_current_level', {})
    assert level == '/Game/Maps/Overworld/StartTown', level
    actors = call('editor_toolset.toolsets.scene.SceneTools.find_actors',
                  {'name': '', 'tag': '', 'collision_channels': []})
    records = []
    house = None
    for actor in actors:
        label = call(actor_tools+'get_label', {'actor': actor})
        row = {'actor': actor, 'label': label,
               'class': call(objects+'get_class', {'instance': actor}),
               'transform': call(actor_tools+'get_actor_transform', {'actor': actor})}
        records.append(row)
        if label == 'ST_PlayerHouse':
            assert house is None
            house = row.copy()
            house['components'] = call(actor_tools+'get_components', {'actor': actor})
            house['properties'] = call(objects+'get_properties',
                                       {'instance': actor, 'properties': ['tags']})
            house['component_details'] = []
            for component in house['components']:
                house['component_details'].append({
                    'component': component,
                    'properties': call(objects+'get_properties', {'instance': component,
                        'properties': ['staticMesh', 'relativeLocation', 'relativeRotation',
                                       'relativeScale3D', 'bodyInstance', 'mobility']})})
    assert house is not None
    return {'level': level, 'house': house, 'actors': records,
            'camera': call('EditorToolset.EditorAppToolset.GetCameraTransform', {}),
            'pie_running': False}
