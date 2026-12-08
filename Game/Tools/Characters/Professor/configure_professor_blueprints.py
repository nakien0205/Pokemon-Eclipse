"""Author professor Character, inherited dialogue preset and independent notes."""
import json
from pathlib import Path

import unreal
from editor_toolset.toolsets.actor import ActorTools
from editor_toolset.toolsets.blueprint import BlueprintTools, ContainerType
from editor_toolset.toolsets.object import ObjectTools


FOLDER = '/Game/Blueprints/Overworld/NPCs'
ART = '/Game/Art/Characters/Professor/Flipbooks'
SHARED_DIALOGUE = '/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C'
REPORT = Path(unreal.Paths.project_dir()) / '../production/evidence/professor-integration-20261004/blueprint-authoring.json'
MESSAGES = [
    'Welcome to the world of Pok\u00e9mon! I am the Professor. Around here, curiosity is the first step of every great adventure.',
    'Pok\u00e9mon live alongside us as friends and partners. Each one has its own personality, and there is always something new to discover.',
    'Take your time exploring StartTown. Meet your neighbors, enjoy the sea breeze, and keep your eyes open. A new friend could be just around the corner!',
    'As for me? Field research, of course! ...All right, perhaps one more quick look at my phone. Then it is back to science!'
]


def create(name, parent):
    path = FOLDER + '/' + name
    bp = unreal.load_asset(path)
    if bp is None:
        bp = BlueprintTools.create(FOLDER, name, parent)
    assert BlueprintTools.get_parent(bp) == parent, path
    return bp


def value(bp, name, type_name, category, editable=False):
    if name not in BlueprintTools.list_variables(bp):
        BlueprintTools.add_variable(bp, name, type_name)
    BlueprintTools.set_variable_category(bp, name, category)
    BlueprintTools.set_variable_instance_editable(bp, name, editable)


def asset_array(bp, name, category):
    if name not in BlueprintTools.list_variables(bp):
        BlueprintTools.add_object_variable(bp, name, unreal.PaperFlipbook.static_class(), container_type=ContainerType.ARRAY)
    BlueprintTools.set_variable_category(bp, name, category)
    BlueprintTools.set_variable_instance_editable(bp, name, True)


def function(bp, name, parameter=None):
    if any(g.get_name() == name for g in BlueprintTools.list_graphs(bp)):
        return
    graph = BlueprintTools.add_function_graph(bp, name)
    if parameter:
        BlueprintTools.add_function_param(graph, parameter, 'int', True)


def clips(action, include_back=True):
    return [unreal.load_asset(f'{ART}/FB_Professor_{view}_{action}')
            if include_back or view != 'Back' else None for view in ('Front', 'Back', 'Left', 'Left')]


def properties(obj, values):
    ObjectTools.list_properties(obj)
    ObjectTools.set_properties(obj, json.dumps(values))


def compile(bp):
    BlueprintTools.compile_blueprint(bp, warnings_as_errors=True)


def component(bp, cls, name):
    path = bp.get_path_name() + '_C:' + name + '_GEN_VARIABLE'
    existing = unreal.find_object(None, path)
    if existing is not None:
        assert existing.get_class() == cls
        return existing
    return ActorTools.add_component(bp, cls, name)


def run():
    # Only resume incomplete authoring of this task's three exact assets.
    assert not REPORT.exists(), 'Blueprint authoring already completed.'
    dialogue = create('BP_ProfessorDialogueComponent', unreal.load_class(None, SHARED_DIALOGUE))
    compile(dialogue)
    defaults = BlueprintTools.get_default_object(dialogue)
    properties(defaults, {'facingIndex': 0})
    defaults.set_editor_property('Messages', MESSAGES)
    defaults.set_editor_property('NeutralFlipbooks', clips('Neutral'))
    defaults.set_editor_property('TalkFlipbooks', clips('Talk'))
    compile(dialogue)
    assert unreal.EditorAssetLibrary.save_loaded_asset(dialogue, only_if_is_dirty=False)

    notes = create('BP_ProfessorWhistleNotes', unreal.Actor.static_class())
    note_sprite = component(notes, unreal.PaperFlipbookComponent.static_class(), 'NotesSprite')
    asset_array(notes, 'NotesByFacing', 'Whistle Notes')
    value(notes, 'AuthoredNotesScale', 'Vector', 'Notes State')
    function(notes, 'PlayNotes', 'Facing')
    function(notes, 'StopNotes')
    BlueprintTools.add_component_bound_event(note_sprite, 'OnFinishedPlaying', BlueprintTools.get_graph(notes, 'EventGraph'))
    compile(notes)
    note_defaults = BlueprintTools.get_default_object(notes)
    note_defaults.set_editor_property('NotesByFacing', clips('RainbowNotes', False))
    properties(note_sprite, {
        'sourceFlipbook': {'refPath': f'{ART}/FB_Professor_Front_RainbowNotes.FB_Professor_Front_RainbowNotes'},
        'relativeLocation': {'x': 0, 'y': 0, 'z': 0},
        'relativeRotation': {'pitch': 0, 'yaw': 90, 'roll': 0},
        'relativeScale3D': {'x': 3.2, 'y': 3.2, 'z': 3.2},
        'mobility': 'Movable', 'bVisible': True, 'bHiddenInGame': True,
        'bGenerateOverlapEvents': False, 'castShadow': False, 'playRate': 1.0,
        'translucencySortPriority': 1})
    note_sprite.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    compile(notes)

    professor = create('BP_Professor_NPC', unreal.Character.static_class())
    sprite = component(professor, unreal.PaperFlipbookComponent.static_class(), 'ProfessorSprite')
    component(professor, dialogue.generated_class(), 'NPCDialogue')
    anchor = component(professor, unreal.SceneComponent.static_class(), 'TextboxAnchor')
    anchor.set_editor_property('component_tags', [unreal.Name('TextboxAnchor')])
    anchor.set_relative_location(unreal.Vector(0, 0, 100), False, False)
    effects = component(professor, unreal.ChildActorComponent.static_class(), 'WhistleNotes')
    effects.set_child_actor_class(notes.generated_class())
    effects.set_relative_location(unreal.Vector(0, 0, -104), False, False)
    value(professor, 'IdlePauseSeconds', 'float', 'Idle Animation', True)
    value(professor, 'NextIdleIndex', 'int', 'Idle State')
    value(professor, 'ConversationWasActive', 'bool', 'Idle State')
    for name in ('WhistleByFacing', 'ScrollSmileByFacing', 'ScrollOhReallyByFacing'):
        asset_array(professor, name, 'Idle Animation')
    for name in ('PlayNextIdle', 'RestoreNeutral', 'UpdateConversationIdle', 'PlayWhistleNotes', 'StopWhistleNotes'):
        function(professor, name)
    BlueprintTools.add_component_bound_event(sprite, 'OnFinishedPlaying', BlueprintTools.get_graph(professor, 'EventGraph'))
    compile(professor)
    properties(BlueprintTools.get_default_object(professor), {'idlePauseSeconds': 3.0,
        'nextIdleIndex': 0, 'conversationWasActive': False})
    for action in ('Whistle', 'ScrollSmile', 'ScrollOhReally'):
        BlueprintTools.get_default_object(professor).set_editor_property(action + 'ByFacing', clips(action, False))
    properties(sprite, {
        'sourceFlipbook': {'refPath': f'{ART}/FB_Professor_Front_Neutral.FB_Professor_Front_Neutral'},
        'relativeLocation': {'x': 0, 'y': 0, 'z': -104},
        'relativeRotation': {'pitch': 0, 'yaw': 90, 'roll': 0},
        'relativeScale3D': {'x': 3.2, 'y': 3.2, 'z': 3.2},
        'mobility': 'Movable', 'bVisible': True, 'bHiddenInGame': False,
        'bGenerateOverlapEvents': False, 'castShadow': False, 'playRate': 1.0})
    sprite.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    compile(professor)
    for bp in (notes, professor):
        assert unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    REPORT.write_text(json.dumps({'blueprints': [bp.get_path_name() for bp in (dialogue, notes, professor)],
        'shared_parent': SHARED_DIALOGUE, 'messages': MESSAGES, 'component_refs': {
            'professor_sprite': sprite.get_path_name(), 'notes_sprite': note_sprite.get_path_name(),
            'notes_child': effects.get_path_name(), 'textbox_anchor': anchor.get_path_name()}}, indent=2))


run()
