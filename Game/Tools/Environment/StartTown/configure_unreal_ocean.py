"""Fit Unreal's native ocean to the mesh beach and remove the replaced sea actors."""
# Uses compose_exterior.py helpers. Native ocean was placed through SceneTools.


def read(obj, names):
    return json.loads(call('editor_toolset.toolsets.object.ObjectTools.get_properties',
        {'instance': obj, 'properties': names})['returnValue'])


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning', {})['returnValue']
    ocean = next(a for a in find('ST_UnrealOcean') if label(a) == 'ST_UnrealOcean')
    ocean_props = read(ocean, ['splineComp', 'waterBodyComponent', 'waterWaves'])
    spline = ocean_props['splineComp']
    curves = read(spline, ['splineCurves'])['splineCurves']
    # The ocean renders outside this closed land outline. The beach mesh masks
    # the short underlap at its curved edge; the distant land remains excluded.
    corners = [(50000, -50000), (50000, 50000), (-2950, 50000), (-2950, -50000)]
    for point, (x, y) in zip(curves['position']['points'], corners):
        point.update({'outVal': {'x': x, 'y': y, 'z': 0}, 'interpMode': 'CIM_Linear',
            'arriveTangent': {'x': 0, 'y': 0, 'z': 0}, 'leaveTangent': {'x': 0, 'y': 0, 'z': 0}})
    props(spline, {'splineCurves': curves})
    comp = ocean_props['waterBodyComponent']
    props(comp, {'bAffectsLandscape': False, 'fixedWaterDepth': 1500,
        'targetWaveMaskDepth': 600, 'oceanExtents': {'x': 80000, 'y': 80000}})
    folder(ocean, 'Coast/NativeOcean')
    zone = read(comp, ['owningWaterZone'])['owningWaterZone']
    rename(zone, 'ST_OceanWaterZone')
    folder(zone, 'Coast/NativeOcean')
    move(zone, -12000, 0, -25)
    props(zone, {'zoneExtent': {'x': 80000, 'y': 80000}})
    beach = next(a for a in find('ST_Beach') if label(a) == 'ST_Beach')
    terrain = [c for c in components(beach) if c['refPath'].endswith('.BeachWaterTerrain')]
    if not terrain:
        terrain = [call('editor_toolset.toolsets.actor.ActorTools.add_component',
            {'owner': beach, 'component_type': {'refPath': '/Script/Water.WaterTerrainComponent'},
             'name': 'BeachWaterTerrain'})['returnValue']]
    props(terrain[0], {'waterZoneOverride': zone})
    removed = []
    for name in ['ST_Sea3D', 'ST_ShoreFoam', 'ST_WetSand']:
        for actor in find(name):
            if label(actor) == name:
                remove(actor)
                removed.append(name)
    return {'ocean': ocean, 'zone': zone, 'terrain': terrain, 'removed': removed,
        'settings': read(comp, ['bAffectsLandscape', 'waterMaterial', 'targetWaveMaskDepth',
            'fixedWaterDepth', 'oceanExtents']), 'waves': ocean_props['waterWaves']}
