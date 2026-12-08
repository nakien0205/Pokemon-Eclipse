"""Save only the imported house assets and StartTown, then restore background throttling."""
import json


def run():
    def call(name, args):
        return execute_tool(name, json.dumps(args))['returnValue']

    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})
    assets = call('editor_toolset.toolsets.asset.AssetTools.find_assets', {
        'folder_path': '/Game/Environment/StartTown/MC_House_Seabreeze', 'name': '', 'recursive': True})
    assert len(assets) == 697, len(assets)
    packages = assets + ['/Game/Maps/Overworld/StartTown']
    saved = call('editor_toolset.toolsets.asset.AssetTools.save_assets', {'asset_paths': packages})
    restored = call('ConfigSettingsToolset.ConfigSettingsToolset.SetSectionProperties', {
        'containerName': 'Editor', 'categoryName': 'General', 'sectionName': 'EditorPerformanceSettings',
        'propertiesJson': json.dumps({'bThrottleCPUWhenNotForeground': True})})
    assert saved and restored
    return {'saved': saved, 'packages': packages, 'background_throttle_restored': restored,
            'pie_running': False, 'visual_review': 'Pending restored editor window'}
