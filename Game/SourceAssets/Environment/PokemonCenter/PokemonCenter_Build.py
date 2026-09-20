"""Rebuild the reference-led, complete Alolan Center exterior into a new scene.

Run inside Blender, never over an existing PC_Exterior scene. Coordinates are
meters; the entrance faces -Y. Back elevations and dimensions are interpretations.
"""
import math
from pathlib import Path
import sys
import bpy

ROOT=Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0,str(ROOT))
import PokemonCenter_Geometry as G
import PokemonCenter_Materials as M


def collection(scene,name):
    result=bpy.data.collections.new(name)
    scene.collection.children.link(result)
    return result


def body(scene,m):
    c=collection(scene,'PC_WallsAndFoundation')
    G.slab('PC_Foundation',G.rounded(9.8,6.8,2.05),0,.44,m['WallBase'],c)
    G.slab('PC_WallBody',G.rounded(9.6,6.6,2),.44,3.65,m['Wall'],c)
    for name,z,w,d,mat in [('BaseBead',.45,9.87,6.87,'White'),
                           ('SillBand',1.06,9.73,6.73,'Trim'),
                           ('Cornice',3.60,9.95,6.95,'Trim')]:
        G.slab('PC_'+name,G.rounded(w,d,2.04),z,z+.12,m[mat],c)
    # Deliberately sparse wall courses, separate from wall geometry.
    for i,z in enumerate((.72,.94)):
        G.slab('PC_BaseCourse_'+str(i+1),G.rounded(9.625,6.625,2),z,z+.025,m['WallBase'],c)


def windows(scene,m):
    c=collection(scene,'PC_WindowsAndFrames')
    outline=G.rounded(9.6,6.6,2,4)
    segments=[]
    for a,b in zip(outline,outline[1:]+outline[:1]):
        length=math.dist(a,b)
        divisions=max(1,round(length/1.12))
        for j in range(divisions):
            segments.append((tuple(a[k]+(b[k]-a[k])*j/divisions for k in (0,1)),
                             tuple(a[k]+(b[k]-a[k])*(j+1)/divisions for k in (0,1))))
    for i,(a,b) in enumerate(segments):
        x,y=(a[0]+b[0])/2,(a[1]+b[1])/2
        # Leave the entrance facade solid behind its door and two narrow windows.
        if y < -3.29:
            continue
        dx,dy=b[0]-a[0],b[1]-a[1]
        length=math.hypot(dx,dy)
        nx,ny=dy/length,-dx/length
        angle=math.atan2(dy,dx)
        x,y=x+nx*.055,y+ny*.055
        stem='PC_Window_%02d'%i
        G.box(stem+'_Glass',(x,y,2.27),(length-.10,.075,2.32),m['Glass'],c,angle)
        G.box(stem+'_LowerReflection',(x+nx*.05,y+ny*.05,1.43),
              (length-.13,.018,.45),m['GlassShade'],c,angle)
        for suffix,z,h in [('Header',3.47,.12),('Sill',1.09,.10),('Rail',1.65,.075)]:
            G.box(stem+'_'+suffix,(x+nx*.07,y+ny*.07,z),(length+.015,.105,h),m['Trim'],c,angle)
        for suffix,t in [('Left',-.5),('Right',.5)]:
            G.box(stem+'_'+suffix,(x+dx*t+nx*.055,y+dy*t+ny*.055,2.29),
                  (.075,.12,2.40),m['Trim'],c,angle)
        G.box(stem+'_Highlight',(x-dx*.19+nx*.046,y-dy*.19+ny*.046,2.83),
              (max(.10,length*.18),.012,.79),m['GlassLight'],c,angle)
    for side in (-1,1):
        x=side*2.27
        outline=[(x-.34,1.43),(x+.34,1.43),(x+.44,1.58),(x+.44,3.16),
                 (x+.29,3.38),(x-.29,3.38),(x-.44,3.16),(x-.44,1.58)]
        label='Left' if side<0 else 'Right'
        G.front_prism('PC_FacadeWindow_'+label+'_Frame',outline,-3.39,-3.28,m['Trim'],c)
        inner=[(x+(px-x)*.84,2.4+(pz-2.4)*.90) for px,pz in outline]
        G.front_prism('PC_FacadeWindow_'+label+'_Glass',inner,-3.414,-3.385,m['Glass'],c)
        G.box('PC_FacadeWindow_'+label+'_Rail',(x,-3.435,1.78),(.70,.035,.07),m['Trim'],c)


ROOF_RINGS=[(10.10,7.10,2.10,3.99),(10.18,7.18,2.12,4.28),
            (10.00,7.06,2.08,4.65),(9.63,6.82,2.02,5.05),
            (9.10,6.40,1.90,5.44),(8.40,5.88,1.74,5.77),
            (7.65,5.32,1.53,5.97)]


def roof(scene,m):
    c=collection(scene,'PC_RoofAndCap')
    G.slab('PC_Roof_WhiteFascia',G.rounded(10.12,7.12,2.10),3.71,4.015,m['White'],c)
    G.slab('PC_Roof_FasciaShadow',G.rounded(10.13,7.13,2.10),3.73,3.80,m['Step'],c)
    rings=[[(x,y,z) for x,y in G.rounded(w,d,r)] for w,d,r,z in ROOF_RINGS]
    obj=G.loft('PC_Roof_RedShell',rings,m['Roof'],c)
    for key in ('RoofLower','RoofMid','RoofUpper'):
        obj.data.materials.append(m[key])
    n=len(rings[0])
    for p in obj.data.polygons:
        if p.index not in (0,len(obj.data.polygons)-1):
            level=(p.index-1)//n
            p.material_index=[1,0,0,2,2,3][level]
    seams=collection(scene,'PC_RoofPanelSeams')
    # Discrete panel joins follow the broad roof curvature; no noise blanket.
    for i in (0,3,6,7,10,13,14,17,20,21,24,27):
        for j in range(len(rings)-1):
            a,b=rings[j][i],rings[j+1][i]
            a=(a[0]*1.002,a[1]*1.002,a[2]+.012)
            b=(b[0]*1.002,b[1]*1.002,b[2]+.012)
            G.beam('PC_RoofSeam_%02d_%02d'%(i,j),a,b,.026,m['RoofSeam'],seams)
    G.slab('PC_RoofCap_BronzeSeat',G.rounded(7.94,5.59,1.61),5.94,6.07,m['TrimLight'],c)
    G.slab('PC_RoofCap_WhiteCurb',G.rounded(8.00,5.65,1.66),6.04,6.28,m['White'],c)
    G.slab('PC_RoofCap_CyanInset',G.rounded(7.67,5.32,1.5),6.28,6.34,m['RoofCap'],c)
    for side in (-1,1):
        x=side*3.55
        G.box('PC_RoofCap_CornerEnd_'+str(side),(x,-2.05,6.32),(.26,.57,.29),m['White'],c)


def entry(scene,m):
    c=collection(scene,'PC_EntranceArch')
    arch=[(-1.74,3.19),(-1.74,3.79),(-1.55,4.28),(-1.20,4.68),
          (-.69,5.07),(0,5.30),(.69,5.07),(1.20,4.68),(1.55,4.28),(1.74,3.79),(1.74,3.19)]
    G.front_prism('PC_Entrance_ArchTrim',arch,-3.91,-3.28,m['Trim'],c)
    inner=[(x*.925,3.20+(z-3.20)*.94) for x,z in arch]
    G.front_prism('PC_Entrance_PalePediment',inner,-3.934,-3.88,m['Wall'],c)
    for i in range(len(arch)-2):
        a,b=arch[i],arch[i+1]
        G.beam('PC_Arch_OuterRim_%02d'%i,(a[0],-3.96,a[1]),(b[0],-3.96,b[1]),.055,m['TrimLight'],c)
    for side in (-1,1):
        x=side*1.46
        G.box('PC_Entrance_Post_'+str(side),(x,-3.72,1.92),(.28,.46,2.94),m['Door'],c)
        G.box('PC_Entrance_PostFoot_'+str(side),(x,-3.72,.56),(.29,.47,.21),m['TrimLight'],c)
        G.box('PC_Entrance_PostHighlight_'+str(side),(x-.08,-3.96,1.99),(.048,.016,2.62),m['RoofUpper'],c)
    doors=collection(scene,'PC_Doors')
    for side in (-1,1):
        x=side*.655
        label='Left' if side<0 else 'Right'
        G.box('PC_Door_'+label,(x,-3.50,1.86),(1.285,.23,2.72),m['Door'],doors)
        G.box('PC_Door_'+label+'_Glass',(x,-3.63,2.83),(.88,.025,.64),m['GlassLight'],doors)
        G.box('PC_Door_'+label+'_PushPlate',(x,-3.665,2.25),(.89,.04,.13),m['White'],doors)
        # White arc split along the two independent door leaves.
        points=[]
        for r,indices in [(.99,range(13)),(.60,reversed(range(13)))]:
            for j in indices:
                a=(math.pi/2*j/12)+(0 if side>0 else math.pi/2)
                points.append((r*math.cos(a),.57+r*math.sin(a)))
        G.front_prism('PC_Door_'+label+'_LowerArc',points,-3.645,-3.622,m['White'],doors)
    G.box('PC_Door_CenterSeal',(0,-3.65,1.86),(.035,.028,2.72),m['DoorEdge'],doors)
    emblem=collection(scene,'PC_EntranceEmblem')
    G.front_disk('PC_Emblem_WhiteDisc',0,4.26,.77,-4.02,.085,m['White'],emblem)
    G.front_ring('PC_Emblem_OuterRing',0,4.26,.65,.54,-4.08,.04,m['Door'],emblem)
    G.box('PC_Emblem_Crossbar',(0,-4.105,4.26),(1.16,.035,.10),m['Door'],emblem)
    G.front_disk('PC_Emblem_ButtonWhite',0,4.26,.29,-4.14,.04,m['White'],emblem)
    G.front_ring('PC_Emblem_ButtonRing',0,4.26,.29,.205,-4.17,.025,m['Door'],emblem)


def steps(scene,m):
    c=collection(scene,'PC_EntryPlatformAndSteps')
    for label,w,d,z0,z1,mat in [('LowerStep',4.42,2.25,.00,.17,'Step'),
                              ('LowerTread',4.43,2.26,.17,.215,'White'),
                              ('UpperStep',4.02,1.88,.215,.39,'Step'),
                              ('EntryPlatform',4.03,1.89,.39,.445,'White')]:
        outline=[(x,y-3.55) for x,y in G.rounded(w,d,.88)]
        G.slab('PC_'+label,outline,z0,z1,m[mat],c)


def sign(scene,m):
    c=collection(scene,'PC_CyanSign')
    G.box('PC_Sign_Housing',(-3.04,-3.74,4.08),(2.20,.24,.92),m['SignFrame'],c)
    G.box('PC_Sign_CyanFace',(-3.04,-3.878,4.08),(1.96,.036,.69),m['Sign'],c)
    G.box('PC_Sign_UpperGlint',(-3.04,-3.901,4.36),(1.94,.01,.035),m['GlassLight'],c)
    G.front_ring('PC_Sign_IconRing',-3.69,4.08,.205,.153,-3.92,.02,m['White'],c,24)
    G.box('PC_Sign_IconBar',(-3.69,-3.934,4.08),(.35,.014,.036),m['White'],c)
    G.front_disk('PC_Sign_IconButton',-3.69,4.08,.069,-3.954,.015,m['White'],c)
    # Tiny invented glyph strokes; screenshot text is unreadable, not transcribed.
    for i in range(5):
        x=-3.20+i*.25
        for j,(dx,dz,w,h) in enumerate([(-.05,0,.045,.20),(0,.08,.13,.04),(.045,-.04,.04,.12)]):
            G.box('PC_Sign_Glyph_%d_%d'%(i,j),(x+dx,-3.915,4.08+dz),(w,.018,h),m['White'],c)
    for side in (-1,1):
        G.box('PC_Sign_Bracket_'+str(side),(-3.04+side*.77,-3.52,3.70),(.12,.30,.48),m['SignFrame'],c)


def build():
    if bpy.data.scenes.get('PC_Exterior'):
        raise RuntimeError('PC_Exterior already exists; rebuild in a fresh Blender file to preserve edits.')
    scene=bpy.data.scenes.new('PC_Exterior')
    bpy.context.window.scene=scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=1
    scene['Evidence']='Owner supplied 3 gameplay screenshots, upper screens only.'
    scene['Interpretation']='Dimensions; roof cap depth; full rear and rear window cadence; unreadable sign glyphs.'
    scene['AuthoringScope']='Exterior only. Source review pending. Entrance faces -Y.'
    materials=M.create()
    for fn in (body,windows,roof,entry,steps,sign):
        fn(scene,materials)
    print('Built',len(scene.objects),'independently selectable mesh objects')
    return scene,materials


if __name__=='__main__':
    build()
