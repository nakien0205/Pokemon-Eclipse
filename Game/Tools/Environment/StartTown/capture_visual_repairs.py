"""Capture close editor views and a timed surf sequence without entering PIE."""
import base64,json,time,argparse
from pathlib import Path
from editor_rpc import tool
LAST_VIEW=None


def invoke(toolset,name,args):
    r=tool('call_tool',{'toolset_name':toolset,'tool_name':name,'arguments':args})
    if r.get('isError'):raise RuntimeError(r)
    return json.loads(r['content'][0]['text']).get('returnValue')


def capture(path,location,rotation):
    global LAST_VIEW
    assert not invoke('EditorToolset.EditorAppToolset','IsPIERunning',{})
    transform={'location':dict(zip(['x','y','z'],location)),
        'rotation':dict(zip(['pitch','yaw','roll'],rotation)), 'scale':{'x':1,'y':1,'z':1}}
    if LAST_VIEW!=(location,rotation):
        invoke('EditorToolset.EditorAppToolset','SetCameraTransform',{'transform':transform})
        time.sleep(1)
        LAST_VIEW=(location,rotation)
    r=invoke('EditorToolset.EditorAppToolset','CaptureViewport',{
        'captureTransform':transform,
        'annotations':{'gridSpacing':0,'gridExtent':0,'gridHeight':0,'maxLabelDistance':0,
            'classFilter':{'refPath':''},'maxLabels':0},'bShowUI':False})
    path.write_bytes(base64.b64decode(r['image']['data']))


def main():
    p=argparse.ArgumentParser(); p.add_argument('--motion',action='store_true')
    p.add_argument('--native-ocean',action='store_true'); args=p.parse_args()
    root=Path('production/evidence/starttown-visual-repair-20260930'); root.mkdir(parents=True,exist_ok=True)
    if not args.motion:
        views={'roof-side':((-1700,-3800,1050),(-10,90,0)),
            'roof-reverse':((-1700,0,1150),(-16,-90,0)),
            'garage':((550,-2170,490),(-4,0,0)),
            'terrace':((-900,500,800),(-31,24,0)),
            'junction':((-600,0,1300),(-48,0,0))}
        for name,(location,rotation) in views.items():capture(root/(name+'.png'),location,rotation)
    else:
        frames=root/('native-ocean-frames' if args.native_ocean else 'surf-frames'); frames.mkdir(exist_ok=True)
        timing=[]; start=time.monotonic()
        for i in range(24):
            timing.append(time.monotonic()-start)
            capture(frames/('%02d.png'%i),(-5300,1000,160) if args.native_ocean else (-4300,600,1000),
                (-4,170,0) if args.native_ocean else (-24,-18,0))
            time.sleep(.25)
        (root/('native-ocean-timing.json' if args.native_ocean else 'surf-timing.json')).write_text(
            json.dumps({'editor_only':True,'seconds':timing},indent=2))
    print(root)


if __name__=='__main__':main()
