"""Read editor-only camera and building settings for the owner's visual report."""
import json


def invoke(name, args):
    return execute_tool(name, json.dumps(args))['returnValue']


def properties(obj, names):
    schema = json.loads(invoke('editor_toolset.toolsets.object.ObjectTools.list_properties',
        {'instance': obj}))
    return json.loads(invoke('editor_toolset.toolsets.object.ObjectTools.get_properties',
        {'instance': obj, 'properties': [name for name in names if name in schema]}))


def run():
    assert not invoke('EditorToolset.EditorAppToolset.IsPIERunning', {})
    result = {}
    for name in ['StartTownCamera', 'ST_PlayerHouse', 'ST_RivalHouse', 'StartTownPlayer']:
        actors = invoke('editor_toolset.toolsets.scene.SceneTools.find_actors',
            {'name': name, 'tag': '', 'collision_channels': []})
        for actor in actors:
            label = invoke('editor_toolset.toolsets.actor.ActorTools.get_label', {'actor': actor})
            if label != name:
                continue
            record = {'actor': actor, 'transform': invoke(
                'editor_toolset.toolsets.actor.ActorTools.get_actor_transform', {'actor': actor})}
            if name == 'StartTownCamera':
                record['follow'] = properties(actor, ['followTarget', 'followEnabled',
                    'followX', 'followY', 'followZ', 'followInitialized', 'previousTargetLocation'])
            record['components'] = []
            for comp in invoke('editor_toolset.toolsets.actor.ActorTools.get_components', {'actor': actor}):
                if 'Proxy' in comp['refPath'] or 'Frustum' in comp['refPath']:
                    continue
                names = ['relativeLocation', 'relativeRotation', 'relativeScale3D', 'mobility',
                    'attachParent', 'bodyInstance', 'staticMesh', 'overrideMaterials']
                if comp['refPath'].endswith('.CameraComponent'):
                    names += ['projectionMode', 'orthoWidth', 'fieldOfView', 'bAutoCalculateOrthoPlanes',
                        'orthoNearClipPlane', 'orthoFarClipPlane', 'autoPlaneShift']
                record['components'].append({'component': comp, 'properties': properties(comp, names)})
            result[name] = record
    return result
