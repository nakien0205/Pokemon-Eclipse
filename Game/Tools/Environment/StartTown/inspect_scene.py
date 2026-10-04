"""Read the existing StartTown scene through registered editor tools."""
import json


def find_actors():
    return execute_tool('editor_toolset.toolsets.scene.SceneTools.find_actors',
        json.dumps({'name': '', 'tag': '', 'collision_channels': []}))['returnValue']


def label(actor):
    return execute_tool('editor_toolset.toolsets.actor.ActorTools.get_label', json.dumps({'actor': actor}))['returnValue']


def transform(actor):
    return execute_tool('editor_toolset.toolsets.actor.ActorTools.get_actor_transform', json.dumps({'actor': actor}))['returnValue']


def bounds(actor):
    return execute_tool('editor_toolset.toolsets.actor.ActorTools.get_actor_bounds', json.dumps({'actor': actor}))['returnValue']


def components(actor):
    return execute_tool('editor_toolset.toolsets.actor.ActorTools.get_components', json.dumps({'actor': actor}))['returnValue']


def run():
    result = {'actors': [], 'turf_count': 0}
    for actor in find_actors():
        name = label(actor)
        if 'Turf' in name or 'GroundTile' in name:
            result['turf_count'] += 1
            if result['turf_count'] > 1:
                continue
        result['actors'].append({'actor': actor, 'label': name, 'transform': transform(actor),
            'bounds': bounds(actor), 'components': components(actor)})
    return result
