import json
from pathlib import Path
import unreal
from editor_toolset.toolsets.blueprint import BlueprintTools

folder = '/Game/Blueprints/Overworld/NPCs/'
bp = unreal.load_asset(folder + 'BP_ProfessorDialogueComponent')
defaults = BlueprintTools.get_default_object(bp)
messages = list(defaults.get_editor_property('Messages'))
messages[0] = 'Welcome to the world of Pok\u00e9mon! I am the Professor. Around here, curiosity is the first step of every great adventure.'
messages[1] = 'Pok\u00e9mon live alongside us as friends and partners. Each one has its own personality, and there is always something new to discover.'
defaults.set_editor_property('Messages', messages)
BlueprintTools.compile_blueprint(bp, warnings_as_errors=True)
assert list(BlueprintTools.get_default_object(bp).get_editor_property('Messages')) == messages
assert unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
actor_bp = unreal.load_asset(folder + 'BP_Professor_NPC')
BlueprintTools.compile_blueprint(actor_bp, warnings_as_errors=True)
assert unreal.EditorAssetLibrary.save_loaded_asset(actor_bp, only_if_is_dirty=False)
actor = next(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if a.get_actor_label() == 'Proffesor')
component = actor.get_component_by_class(bp.generated_class())
assert list(component.get_editor_property('Messages')) == messages
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
Path(unreal.Paths.project_dir(), '../production/evidence/professor-integration-20261004/message-encoding.json').write_text(json.dumps({'messages': messages, 'verified_native_values': True}))
