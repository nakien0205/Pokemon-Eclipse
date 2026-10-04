"""Check saved StartTown composition and editor-world collision without PIE."""
# Uses compose_exterior.py helpers.


def trace(start,end):
    return call('editor_toolset.toolsets.scene.SceneTools.trace_world',{
        'start':dict(zip(['x','y','z'],start)),
        'end':dict(zip(['x','y','z'],end))}).get('returnValue')


def getprops(obj,keys):
    result=call('editor_toolset.toolsets.object.ObjectTools.get_properties',{
        'instance':obj,'properties':keys})['returnValue']
    return json.loads(result) if isinstance(result,str) else result


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning',{})['returnValue']
    actors={label(a):a for a in find()}
    floor=[]
    points=[('stair_'+str(i),-1150+i*60,0,20*(i+1)) for i in range(13)]
    points += [('beach_landing',-1300,0,0),('upper_landing',-250,0,280),
        ('home_lane',0,1000,284),('rival_lane',0,-1000,284),
        ('central_lane',1500,0,280),('route1',2900,-2000,287),
        ('route2',2900,2000,290),('beach_open',-2200,1300,0)]
    for name,x,y,expected in points:
        d=trace((x,y,expected+90),(x,y,expected-100))
        actual=None if d is None else expected+90-d
        floor.append({'name':name,'expected_z':expected,'actual_z':actual,
            'passed':actual is not None and abs(actual-expected)<2})
    walls=[]
    segments=[('route1_gate',(3450,-2400,370),(3800,-2400,370)),
        ('route2_gate',(3450,2400,370),(3800,2400,370)),
        ('water_edge',(-2900,0,100),(-3300,0,100)),
        ('terrace_drop',(-200,1000,360),(-450,1000,360)),
        ('west_side',(0,-3600,360),(0,-4000,360)),
        ('east_side',(0,3600,360),(0,4000,360))]
    for name,start,end in segments:
        d=trace(start,end)
        walls.append({'name':name,'hit_distance':d,'passed':d is not None and d>0})
    clear=[]
    for name,start,end in [('beach_walk',(-2200,500,90),(-1400,500,90)),
        ('central_walk',(0,0,370),(2150,0,370)),
        ('home_lane_walk',(0,-2100,370),(0,2100,370))]:
        d=trace(start,end)
        clear.append({'name':name,'hit_distance':d,'passed':d is None})
    player=actors['StartTownPlayer']
    player_components={c['refPath']:getprops(c,['relativeLocation','relativeRotation','relativeScale3D'])
        for c in components(player) if not c['refPath'].endswith('.CharMoveComp')}
    camera=actors['StartTownCamera']
    camera_comp=next(c for c in components(camera) if c['refPath'].endswith('.CameraComponent'))
    ocean=actors['ST_UnrealOcean']
    ocean_props=getprops(ocean,['waterBodyComponent','waterWaves'])
    water=ocean_props['waterBodyComponent']
    water_props=getprops(water,['waterMaterial','owningWaterZone','bAffectsLandscape'])
    wave_asset=getprops(ocean_props['waterWaves'],['waterWavesAsset'])
    return {'pie_running':False,'actor_count':len(actors),
        'placeholders_remaining':[n for n in actors if n.startswith('Step10_')],
        'houses':[n for n in actors if n in ['ST_PlayerHouse','ST_RivalHouse','ST_Observatory']],
        'floor':floor,'walls':walls,'clear_walks':clear,
        'collision_checks_passed':all(r['passed'] for r in floor+walls+clear),
        'player_transform':transform(player),'player_components':player_components,
        'camera_transform':transform(camera),
        'camera':getprops(camera_comp,['projectionMode','fieldOfView']),
        'sea':{'actor':ocean,'component':water_props,'waves':wave_asset,
            'replaced_actors_remaining':[n for n in ['ST_Sea3D','ST_ShoreFoam','ST_WetSand'] if n in actors]},
        'limitation':'Editor line traces are not a player capsule movement or PIE test.'}
