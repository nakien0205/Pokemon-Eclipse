"""Focused read-only checks of imported clips, Graphs and saved editor instance."""
import hashlib
import json
import struct
from pathlib import Path

import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools
from editor_toolset.toolsets.asset import AssetTools
from editor_toolset.toolsets.blueprint_dsl import Decompiler


SOURCE = Path('C:/Users/phong/Downloads/Solaris/characters/professor')
ROOT = '/Game/Art/Characters/Professor'
FOLDER = '/Game/Blueprints/Overworld/NPCs/'
EVIDENCE = Path(unreal.Paths.project_dir()) / '../production/evidence/professor-integration-20261004'


def flipbook(view, action):
    return unreal.load_asset(f'{ROOT}/Flipbooks/FB_Professor_{view}_{action}')


def transform_values(transform):
    return {'location': [transform.translation.x, transform.translation.y, transform.translation.z],
            'rotation': [transform.rotation.x, transform.rotation.y, transform.rotation.z, transform.rotation.w],
            'scale': [transform.scale3d.x, transform.scale3d.y, transform.scale3d.z]}


def nodes(bp, graph_name):
    graph = BlueprintTools.get_graph(bp, graph_name)
    return BlueprintTools.get_node_infos(BlueprintTools.find_nodes(graph, ''))


def pin(node, name, direction='input'):
    return next(p for p in getattr(node, direction + '_pins') if p.name == name)


def graph_text(bp, name):
    graph = BlueprintTools.get_graph(bp, name)
    local = {g.get_name().casefold() for g in BlueprintTools.list_graphs(bp)}
    def find_types(target, term, pins):
        if term.startswith('|') and term[1:].casefold() in local:
            return ['CallFunction' + term]
        return BlueprintTools.find_node_types(target, term, pins)
    return Decompiler(graph, BlueprintTools._get_node_info, lambda target: BlueprintTools.find_nodes(target),
                     find_node_types_fn=find_types).decompile()


def check_clips():
    imported = json.loads((EVIDENCE / 'import.json').read_text())
    for path, expected in imported['source_hashes'].items():
        assert hashlib.sha256(Path(path).read_bytes()).hexdigest() == expected, path
    manifest = json.loads((SOURCE / 'animations/animation-manifest.json').read_text())
    for view, expected in manifest['anchor_sha256'].items():
        assert hashlib.sha256((SOURCE / f'Professor_{view}_64x64_v1.png').read_bytes()).hexdigest() == expected
    results = []
    for clip in imported['flipbooks']:
        asset = flipbook(clip['view'], clip['action'])
        assert asset is not None
        timeline = []
        for key in asset.get_editor_property('key_frames'):
            sprite = key.get_editor_property('sprite')
            uv, size = sprite.get_editor_property('source_uv'), sprite.get_editor_property('source_dimension')
            assert uv.y == 0 and uv.x % 64 == 0 and (size.x, size.y) == (64, 64)
            timeline += [int(uv.x / 64)] * key.get_editor_property('frame_run')
            assert sprite.get_editor_property('pivot_mode') == unreal.SpritePivotMode.BOTTOM_CENTER
            assert sprite.get_editor_property('pixels_per_unreal_unit') == 1.0
            assert sprite.get_editor_property('sprite_collision_domain') == unreal.SpriteCollisionMode.NONE
            texture = sprite.get_editor_property('source_texture')
            assert texture.get_editor_property('filter') == unreal.TextureFilter.TF_NEAREST
            assert texture.get_editor_property('mip_gen_settings') == unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS
            assert texture.get_editor_property('compression_settings') == unreal.TextureCompressionSettings.TC_EDITOR_ICON
        assert timeline == clip['timeline'], (clip['view'], clip['action'])
        assert abs(asset.get_total_duration() - clip['duration']) < 0.00001
        assert asset.get_editor_property('frames_per_second') == 10
        results.append({'view': clip['view'], 'action': clip['action'], 'seconds': asset.get_total_duration(), 'ticks': len(timeline)})
    assert len(results) == 14
    for clip in manifest['clips']:
        file = SOURCE / clip['folder'] / f"Professor_{clip['view']}_{clip['action']}_Sheet_64x64.png"
        assert struct.unpack('>II', file.read_bytes()[16:24]) == (64 * clip['keyframes'], 64)
        record = next(c for c in imported['flipbooks'] if c['view'] == clip['view'] and c['action'] == clip['action'])
        assert record['timeline'] == clip['timeline_keyframes']
        if clip['action'].startswith('Scroll'):
            assert clip['scroll_seconds'] == 10 and clip['duration_seconds'] == 11.6
            assert clip['right_hand_retrieval'] and clip['both_hands_hold']
    return results, imported['assets']


def check_graphs(professor, notes):
    graphs = {}
    for bp in (professor, notes):
        local = {g.get_name().casefold() for g in BlueprintTools.list_graphs(bp)}
        texts = {g.get_name(): graph_text(bp, g.get_name()) for g in BlueprintTools.list_graphs(bp)}
        for graph in BlueprintTools.list_graphs(bp):
            for node in BlueprintTools.find_nodes(graph, ''):
                info = BlueprintTools._get_node_info(node)
                assert 'BPWorkerNPC' not in info.type_id, info.type_id
                if isinstance(node, unreal.K2Node_CallFunction) and info.type_id.startswith('|') and info.type_id[1:].casefold() in local:
                    target = pin(info, 'self')
                    assert target.type_id == 'Self Object Reference' and not target.connected_pins and not target.value
        graphs[bp.get_name()] = texts
    events = nodes(professor, 'EventGraph')
    for name in ('EventBeginPlay', 'OnFinishedPlaying(ProfessorSprite)', 'EventTick'):
        node = next(n for n in events if n.type_id.endswith('|' + name))
        assert any(p.connected_pins for p in node.output_pins if p.type_id.casefold() == 'exec'), name
    for name in ('EventBeginPlay', 'OnFinishedPlaying(NotesSprite)'):
        node = next(n for n in nodes(notes, 'EventGraph') if n.type_id.endswith('|' + name))
        assert any(p.connected_pins for p in node.output_pins if p.type_id.casefold() == 'exec'), name
    for graph in ('PlayNextIdle', 'RestoreNeutral'):
        loops = [n for n in nodes(professor, graph) if n.type_id.lower().endswith('|setlooping')]
        assert len(loops) == 1 and pin(loops[0], 'bNewLooping').value.lower() == 'false'
    restore = graph_text(professor, 'RestoreNeutral').lower()
    assert 'getconversationactive' in restore and 'getfacingindex' in restore and '!= _facingindex 1' in restore
    assert 'cleartimerbyfunctionname' in restore and 'settimerbyfunctionname' in restore
    update = graph_text(professor, 'UpdateConversationIdle').lower()
    assert all(s in update for s in ['getconversationactive', 'setconversationwasactive', 'cleartimerbyfunctionname', 'stopwhistlenotes', 'restoreneutral'])
    # Ending/interrupting notes cannot overwrite the character's Talk sprite.
    assert 'professorsprite' not in update
    for name, hidden in [('PlayNotes', 'false'), ('StopNotes', 'true')]:
        node = next(n for n in nodes(notes, name) if n.type_id.lower().endswith('|sethiddeningame'))
        assert pin(node, 'NewHidden').value.lower() == hidden
    note_play = graph_text(notes, 'PlayNotes').lower()
    assert 'setrelativescale3d' in note_play and '== facing 3' in note_play
    assert 'getauthorednotesscale' in note_play and '!= facing 1' in note_play
    return graphs


def run():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    assert world.get_name() == 'StartTown'
    clips, assets = check_clips()
    professor_bp = unreal.load_asset(FOLDER + 'BP_Professor_NPC')
    notes_bp = unreal.load_asset(FOLDER + 'BP_ProfessorWhistleNotes')
    preset = unreal.load_asset(FOLDER + 'BP_ProfessorDialogueComponent')
    assert BlueprintTools.get_parent(professor_bp) == unreal.Character.static_class()
    assert BlueprintTools.get_parent(preset).get_path_name() == '/Game/Blueprints/Overworld/Dialogue/BP_NPCDialogueComponent.BP_NPCDialogueComponent_C'
    graphs = check_graphs(professor_bp, notes_bp)
    placement = json.loads((EVIDENCE / 'placement.json').read_text())
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    matches = [a for a in actors if a.get_actor_label() == placement['label']]
    assert len(matches) == 1
    professor = matches[0]
    assert professor.get_class() == professor_bp.generated_class()
    assert transform_values(professor.get_actor_transform()) == placement['transform']
    current = {a.get_path_name(): a for a in actors}
    for path, before in placement['other_actors'].items():
        actor = current[path]
        assert transform_values(actor.get_actor_transform()) == before['transform'], path
        assert actor.get_class().get_path_name() == before['class'] and actor.get_actor_label() == before['label']
    sprites = professor.get_components_by_class(unreal.PaperFlipbookComponent)
    assert len(sprites) == 1 and sprites[0].get_name() == 'ProfessorSprite'
    sprite = sprites[0]
    assert sprite.get_editor_property('source_flipbook') == flipbook('Front', 'Neutral')
    assert sprite.get_editor_property('visible') and not sprite.get_editor_property('hidden_in_game') and not sprite.is_playing()
    dialogue = professor.get_component_by_class(preset.generated_class())
    assert dialogue is not None and len(dialogue.get_editor_property('Messages')) == 4
    for name, action in [('NeutralFlipbooks', 'Neutral'), ('TalkFlipbooks', 'Talk')]:
        assert list(dialogue.get_editor_property(name)) == [flipbook(v, action) for v in ('Front', 'Back', 'Left', 'Left')]
    for action in ('Whistle', 'ScrollSmile', 'ScrollOhReally'):
        assert list(professor.get_editor_property(action + 'ByFacing')) == [flipbook('Front', action), None, flipbook('Left', action), flipbook('Left', action)]
    child = professor.get_component_by_class(unreal.ChildActorComponent)
    assert child is not None and child.get_editor_property('child_actor_class') == notes_bp.generated_class()
    notes_actor = child.get_editor_property('child_actor')
    assert notes_actor is not None
    notes_sprite = notes_actor.get_component_by_class(unreal.PaperFlipbookComponent)
    assert notes_sprite.get_editor_property('source_flipbook') == flipbook('Front', 'RainbowNotes')
    assert notes_sprite.get_editor_property('visible') and notes_sprite.get_editor_property('hidden_in_game')
    assert not notes_sprite.is_playing() and notes_sprite.get_playback_position_in_frames() == 24
    anchors = professor.get_components_by_tag(unreal.SceneComponent, 'TextboxAnchor')
    assert len(anchors) == 1 and anchors[0].get_editor_property('relative_location').z == 100
    packages = [a.split('.')[0] for a in assets] + [bp.get_path_name().split('.')[0] for bp in (professor_bp, notes_bp, preset)] + ['/Game/Maps/Overworld/StartTown']
    dirty = [p for p in packages if AssetTools.is_dirty(p)]
    assert not dirty, dirty
    (EVIDENCE / 'validation.json').write_text(json.dumps({'passed': True, 'scope': 'Saved editor authoring only; owner PIE pending',
        'clips': clips, 'saved_packages': len(packages), 'actor': professor.get_path_name(), 'transform': placement['transform'],
        'inherited_dialogue_messages': list(dialogue.get_editor_property('Messages')),
        'notes_actor': notes_actor.get_path_name(), 'unrelated_actor_count_preserved': len(placement['other_actors']), 'graphs': graphs}, indent=2))
    unreal.log('Professor focused non-PIE validation passed.')


run()
