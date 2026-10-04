"""Separate the cliff cap from grass and path crossing surfaces."""
# Uses compose_exterior.py helpers.


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning',{})['returnValue']
    cliffs=[]
    for actor in find('ST_TerraceCliff_'):
        t=transform(actor); p=t['location']
        move(actor,p['x'],p['y'],0,90,(2,2,255/129))
        cliffs.append(label(actor))
    # Separate the planar road intersections by 3cm. Each road stays editable;
    # height changes are below the existing 45cm step limit.
    paths=[]
    for name,z in [('ST_PathCentral',0),('ST_PathHomeLane',3),('ST_PathRoute1',6),('ST_PathRoute2',9)]:
        exact=[a for a in find(name) if label(a)==name]
        if exact:
            move(exact[0],0,0,z); paths.append({'name':name,'z_offset':z})
    return {'cliff_top_cm':255,'grass_base_cm':260,'cliffs':cliffs,'paths':paths}
