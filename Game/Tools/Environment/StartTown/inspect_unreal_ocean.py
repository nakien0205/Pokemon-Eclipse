"""Inspect native ocean authoring properties without entering PIE."""
import json


def call(name, args):
    return execute_tool(name, json.dumps(args))['returnValue']


def inspect(obj):
    schema = json.loads(call('editor_toolset.toolsets.object.ObjectTools.list_properties', {'instance': obj}))
    names = [k for k in schema if any(s in k.lower() for s in
        ['water', 'wave', 'zone', 'extent', 'landscape', 'depth', 'spline', 'material', 'collision', 'tessellation'])]
    props = json.loads(call('editor_toolset.toolsets.object.ObjectTools.get_properties',
        {'instance': obj, 'properties': names}))
    return {'object': obj, 'properties': props, 'schema': {k: schema[k] for k in names}}


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})
    result = []
    for term in ['UnrealOcean', 'WaterZone']:
        for actor in call('editor_toolset.toolsets.scene.SceneTools.find_actors',
                {'name': term, 'tag': '', 'collision_channels': []}):
            row = inspect(actor)
            row['components'] = [inspect(c) for c in call(
                'editor_toolset.toolsets.actor.ActorTools.get_components', {'actor': actor})]
            result.append(row)
    return {'actors': result}
