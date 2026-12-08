"""Measure plot terrain with the house's obsolete collision disabled."""
import json


def run():
    def call(name, args):
        return execute_tool(name, json.dumps(args))['returnValue']

    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})
    actor = DATA['actor']
    actor_tools = 'editor_toolset.toolsets.actor.ActorTools.'
    objects = 'editor_toolset.toolsets.object.ObjectTools.'
    components = call(actor_tools+'get_components', {'actor': actor})
    assert len(components) == len(DATA['parts'])+1
    root = call(actor_tools+'get_root_component', {'actor': actor})
    assert call(objects+'set_properties', {'instance': root, 'values': json.dumps({
        'bodyInstance': {'collisionEnabled': 'NoCollision', 'collisionProfileName': 'NoCollision',
                         'bSimulatePhysics': False}})})
    sample = next(c for c in components if 'Seabreeze_' in c['refPath'])
    results = []
    for x, y in [(1050, -1700), (700, -1700), (1400, -1700),
                 (1000, -2050), (1000, -1350), (400, -1806.6)]:
        distance = call('editor_toolset.toolsets.scene.SceneTools.trace_world', {
            'start': {'x': x, 'y': y, 'z': 1000}, 'end': {'x': x, 'y': y, 'z': 0}})
        results.append({'x': x, 'y': y, 'distance': distance,
                        'z': 1000-distance if distance is not None else None})
    return {'root': root, 'ground': results, 'sample': sample,
            'sample_properties': call(objects+'get_properties', {'instance': sample,
                'properties': ['staticMesh', 'relativeLocation', 'relativeScale3D', 'bodyInstance', 'bVisible']})}
