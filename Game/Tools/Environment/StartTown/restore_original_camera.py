"""Restore the pre-exterior camera view, translated with the player's new spawn."""
# Uses compose_exterior.py helpers. Values recovered from StartTown.before.umap.


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})['returnValue']
    player = next(a for a in find('StartTownPlayer') if label(a) == 'StartTownPlayer')
    camera = next(a for a in find('StartTownCamera') if label(a) == 'StartTownCamera')
    position = transform(player)['location']
    move(camera, position['x'] - 312.7876096865393, position['y'],
        position['z'] + 225.69444311897803 - 89.65, pitch=-25)
    component = next(c for c in components(camera) if c['refPath'].endswith('.CameraComponent'))
    props(component, {'projectionMode': 'Perspective', 'orthoWidth': 1536, 'fieldOfView': 90})
    return {'camera': camera, 'transform': transform(camera),
        'settings': call('editor_toolset.toolsets.object.ObjectTools.get_properties',
            {'instance': component, 'properties': ['projectionMode', 'orthoWidth', 'fieldOfView']})}
