"""Make the player house a fixed world building, matching the rival house."""
# Uses compose_exterior.py helpers.


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})['returnValue']
    actor = next(a for a in find('ST_PlayerHouse') if label(a) == 'ST_PlayerHouse')
    component = next(c for c in components(actor) if 'StaticMeshComponent' in c['refPath'])
    body = json.loads(call('editor_toolset.toolsets.object.ObjectTools.get_properties',
        {'instance': component, 'properties': ['bodyInstance']})['returnValue'])['bodyInstance']
    body.update({'bSimulatePhysics': False, 'objectType': 'ECC_WorldStatic',
        'collisionProfileName': 'BlockAll'})
    props(component, {'bodyInstance': body, 'mobility': 'Static'})
    return {'actor': actor, 'settings': call('editor_toolset.toolsets.object.ObjectTools.get_properties',
        {'instance': component, 'properties': ['bodyInstance', 'mobility']})}
