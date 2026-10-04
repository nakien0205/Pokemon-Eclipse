"""Apply the Blueprint's authored sprite transform to its placed editor instance."""
import unreal


bp = unreal.load_asset("/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC")
subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
templates = []
for handle in subsystem.k2_gather_subobject_data_for_blueprint(bp):
    data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
    obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
    if isinstance(obj, unreal.PaperFlipbookComponent):
        templates.append(obj)
assert len(templates) == 1
template = templates[0]
bp.modify()
template.modify()
location = template.get_editor_property("relative_location")
rotation = template.get_editor_property("relative_rotation")
scale = template.get_editor_property("relative_scale3d")
template.set_relative_location(location, False, True)
template.set_relative_rotation(rotation, False, True)
template.set_relative_scale3d(scale)
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if actor.get_actor_label() != "Worker_NPC":
        continue
    actor.modify()
    for component in actor.get_components_by_class(unreal.PaperFlipbookComponent):
        component.modify()
        component.set_relative_location(location, False, True)
        component.set_relative_rotation(rotation, False, True)
        component.set_relative_scale3d(scale)
unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().mark_package_dirty()
