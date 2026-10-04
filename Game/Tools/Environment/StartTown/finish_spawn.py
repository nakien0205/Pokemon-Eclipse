"""Place the existing player capsule above the authored path."""
# Uses compose_exterior.py helpers.


def run():
    assert not call('EditorToolset.EditorAppToolset.IsPIERunning',{})['returnValue']
    changed=[]
    for name in ['StartTownPlayer','PlayerStart']:
        actor=next(a for a in find(name) if label(a)==name)
        move(actor,150,-1550,374)
        changed.append({'actor':name,'transform':transform(actor)})
    return {'changed':changed}
