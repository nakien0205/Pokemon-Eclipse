import json


def invoke(toolset, method, arguments):
    return execute_tool(toolset + '.' + method, json.dumps(arguments))['returnValue']


def run():
    scene = 'editor_toolset.toolsets.scene.SceneTools'
    actor_tools = 'editor_toolset.toolsets.actor.ActorTools'
    objects = 'editor_toolset.toolsets.object.ObjectTools'
    blueprints = 'editor_toolset.toolsets.blueprint.BlueprintTools'
    result = {'level': invoke(scene, 'get_current_level', {}), 'actors': []}
    for name in ['']:
        actors = invoke(scene, 'find_actors', {'name': name, 'actor_type': {'refPath': '/Script/Engine.Character'}, 'tag': '', 'collision_channels': []})
        for actor in actors:
            components = invoke(actor_tools, 'get_components', {'actor': actor})
            result['actors'].append({
                'actor': actor, 'label': invoke(actor_tools, 'get_label', {'actor': actor}), 'class': invoke(objects, 'get_class', {'instance': actor}),
                'transform': invoke(actor_tools, 'get_actor_transform', {'actor': actor}),
                'components': [{'ref': component, 'class': invoke(objects, 'get_class', {'instance': component})} for component in components]})
    worker = {'refPath': '/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC.BP_Worker_NPC'}
    result['worker_parent'] = invoke(blueprints, 'get_parent', {'blueprint': worker})
    result['worker_graphs'] = invoke(blueprints, 'list_graphs', {'blueprint': worker})
    preset = {'refPath': '/Game/Blueprints/Overworld/NPCs/BP_WorkerDialogueComponent.BP_WorkerDialogueComponent'}
    result['dialogue_parent'] = invoke(blueprints, 'get_parent', {'blueprint': preset})
    return result
