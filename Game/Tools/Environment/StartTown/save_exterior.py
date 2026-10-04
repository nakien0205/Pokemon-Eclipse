"""Save only the task-owned exterior assets and StartTown map."""
import json


def find_assets():
    return execute_tool('editor_toolset.toolsets.asset.AssetTools.find_assets',json.dumps({
        'folder_path':'/Game/Environment/StartTown','name':'','recursive':True}))['returnValue']


def save_assets(paths):
    return execute_tool('editor_toolset.toolsets.asset.AssetTools.save_assets',json.dumps({'asset_paths':paths}))['returnValue']


def is_dirty(path):
    return execute_tool('editor_toolset.toolsets.asset.AssetTools.is_dirty',json.dumps({'asset_path':path}))['returnValue']


def run():
    paths=find_assets()+['/Game/Maps/Overworld/StartTown']
    saved=save_assets(paths)
    return {'saved':saved,'asset_count':len(paths),'dirty':[p for p in paths if is_dirty(p)]}
