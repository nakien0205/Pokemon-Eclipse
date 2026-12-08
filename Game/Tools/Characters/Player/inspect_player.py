"""Record the authored player and legacy art references without changing them."""
import json
from pathlib import Path
import unreal

REPORT = Path(unreal.Paths.project_dir()).parent / 'production/evidence/player-replacement-20261011'
REPORT.mkdir(parents=True, exist_ok=True)
BP = unreal.load_asset('/Game/Art/trainer/idle/BP_Trainer')
CDO = unreal.get_default_object(BP.generated_class())
EDITOR = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ACTORS = EDITOR.get_all_level_actors()
PLAYER = next(a for a in ACTORS if a.get_actor_label() == 'StartTownPlayer')


def describe(obj):
    values = {}
    for name in dir(obj):
        if any(word in name.lower() for word in ('idle', 'walk', 'run', 'stride', 'sprite', 'flipbook', 'facing', 'speed')):
            try:
                value = obj.get_editor_property(name)
                values[name] = value.get_path_name() if isinstance(value, unreal.Object) else str(value)
            except Exception:
                pass
    return values


def components(actor):
    return [{'path': c.get_path_name(), 'class': c.get_class().get_name(),
             'transform': str(c.get_relative_transform()), 'properties': describe(c)}
            for c in actor.get_components_by_class(unreal.SceneComponent)]


assets = []
for path in unreal.EditorAssetLibrary.list_assets('/Game/Art/trainer', recursive=True):
    asset = unreal.load_asset(path)
    if asset is None:
        unreal.log_warning('Not a loadable asset: ' + path)
        continue
    entry = {'path': asset.get_path_name(), 'class': asset.get_class().get_name(),
             'referencers': list(unreal.EditorAssetLibrary.find_package_referencers_for_asset(path, False))}
    if isinstance(asset, unreal.PaperSprite):
        entry['sprite'] = {n: str(asset.get_editor_property(n)) for n in
                           ('source_dimension', 'pixels_per_unreal_unit', 'pivot_mode', 'custom_pivot_point')}
    if isinstance(asset, unreal.PaperFlipbook):
        entry['fps'] = asset.get_editor_property('frames_per_second')
        entry['duration'] = asset.get_total_duration()
    assets.append(entry)
data = {'world': unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name(),
        'blueprint': describe(CDO), 'cdo_components': components(CDO),
        'player': PLAYER.get_path_name(), 'player_transform': str(PLAYER.get_actor_transform()),
        'player_properties': describe(PLAYER), 'player_components': components(PLAYER),
        'actors': {a.get_path_name(): [a.get_actor_label(), a.get_class().get_path_name(),
                                      str(a.get_actor_transform())] for a in ACTORS},
        'assets': assets,
        'dirty_packages': [p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()]}
(REPORT / 'before.json').write_text(json.dumps(data, indent=2))
unreal.log('Player inspection written to ' + str(REPORT / 'before.json'))
