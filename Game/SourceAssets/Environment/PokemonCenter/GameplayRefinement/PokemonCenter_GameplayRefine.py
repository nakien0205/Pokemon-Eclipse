"""Refine the accepted exterior using only the owner's upper gameplay images.

Run in background Blender. The accepted source is read-only; outputs are separate.
Geometry helpers retain independently editable objects, unit scale and face UVs.
"""
import math
from pathlib import Path
import sys
import bpy

ROOT=Path(__file__).resolve().parent
BASE=ROOT.parent/'SketchfabBackbone'
sys.path.insert(0,str(BASE))
import PokemonCenter_BackboneGeometry as B
G=B.G


def palette():
    colors={'Cream':'f5eddb','Ivory':'fff9eb','White':'f2fffc','Base':'c3e0df',
            'BaseShade':'9ebfbe','RoofRed':'ef234e','RoofEdge':'c91940',
            'RoofSeam':'ff5d75','DoorRed':'e31a48','DoorShadow':'bd1638',
            'Timber':'80502e','TimberLight':'b27b44','Glass':'d1eff9',
            'GlassHighlight':'e5fbff','GlassShade':'abd8e9',
            'Cyan':'50e3df','CyanShade':'24aab4','SignFrame':'344e52'}
    for role,color in colors.items():
        mat=bpy.data.materials.get('PCSV_'+role)
        if not mat:
            mat=bpy.data.materials['PCSV_Cream'].copy()
            mat.name='PCSV_'+role
        rgb=[int(color[i:i+2],16)/255 for i in (0,2,4)]
        rgb=[x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4 for x in rgb]
        mat.diffuse_color=(*rgb,1)
        node=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        node.inputs['Base Color'].default_value=(*rgb,1)
        node.inputs['Roughness'].default_value=.58 if role.startswith('Glass') else .72
        if role.startswith('Glass') or role=='Cyan':
            node.inputs['Emission Color'].default_value=(*rgb,1)
            node.inputs['Emission Strength'].default_value=.45 if role.startswith('Glass') else .40
    return {m.name.removeprefix('PCSV_'):m for m in bpy.data.materials if m.name.startswith('PCSV_')}


def window_details(scene,m):
    c=B.collection(scene,'PCSV_GameplayWindowDividers')
    for side in (-1,1):
        label='Left' if side<0 else 'Right'
        for j,angle in enumerate((67.5*side,112.5*side),1):
            stem='PCSV_'+label+'Bay_'+str(j)
            B.facade_box(stem+'_MiddleMullion',angle,3.997,1.88*.82,
                         .065,2.46*.82,.065,m['Timber'],c)
            for k,(left,right) in enumerate(((-1.53,-.045),(.045,1.53)),1):
                shape=[(left,1.18*.82),(left,3.055*.82),
                       (right,3.055*.82),(right,2.77*.82)]
                B.facade_prism(stem+'_PaneHighlight_'+str(k),shape,angle,
                               3.948,.005,m['GlassHighlight'],c)
            # The lower strip in the game is glass, not an opaque yellow panel.
            # Its rail is already independently editable in the accepted source.
    masonry=B.collection(scene,'PCSV_GameplayWallCourses')
    for j,z in enumerate((.78,1.18,1.58,1.98,2.38)):
        for side in (-1,1):
            B.facade_box('PCSV_WallCourse_'+str(side)+'_'+str(j+1),side*22.5,
                         3.886,(z+.011)*.82,3.20,.022*.82,.012,m['Ivory'],masonry)


def door_motif(scene,m):
    c=B.collection(scene,'PCSV_GameplayDoorMotif')
    for side in (-1,1):
        label='Left' if side<0 else 'Right'
        angles=[.025+(math.pi/2-.025)*j/20 for j in range(21)]
        poly=[(side*r*math.cos(a),.34+r*math.sin(a))
              for r,seq in ((.66,angles),(.43,list(reversed(angles)))) for a in seq]
        G.front_prism('PCSV_DoorHalfBallArc_'+label,poly,-4.347,-4.334,m['White'],c)
        poly=[(side*.018,.34)]+[(side*(.018+.205*math.cos(a)),.34+.205*math.sin(a))
                                  for a in angles]
        G.front_prism('PCSV_DoorHalfBallCenter_'+label,poly,-4.347,-4.334,m['White'],c)
    for side in ('Left','Right'):
        scene.objects['PCSV_DoorPushPlate_'+side].data.materials[0]=m['White']


def canopy_details(scene,m):
    c=B.collection(scene,'PCSV_GameplayCanopyTrim')
    def accepted_height(z):
        return z*.82 if z<=3.48 else 3.48*.82+(z-3.48)*.88
    arch=[(1.47*math.cos(i*math.pi/32),accepted_height(2.93+1.17*math.sin(i*math.pi/32)))
          for i in range(33)]
    G.front_prism('PCSV_CanopyRedOuterSkin',arch,-4.615,-4.285,m['DoorRed'],c)
    # Round logo rather than the vertically compressed symbol from the base.
    center=3.49*.82
    G.front_disk('PCSV_FrontEmblemPaleBacking',0,center,.475,-4.681,.014,m['White'],c)
    G.front_ring('PCSV_FrontEmblemPaleRim',0,center,.478,.458,-4.687,.012,m['Base'],c)
    for obj in bpy.data.collections['PCSV_FacadeEmblem'].objects:
        inv=obj.matrix_world.inverted()
        for v in obj.data.vertices:
            p=obj.matrix_world@v.co
            original_z=p.z/.82 if p.z<=3.48*.82 else 3.48+(p.z-3.48*.82)/.88
            p.z=center+original_z-3.49
            v.co=inv@p
    for side in (-1,1):
        post=scene.objects['PCSV_CanopyPost_'+str(side)]
        post.data.materials[0]=m['DoorRed']
        for v in post.data.vertices:
            v.co.x*=1.30
            v.co.y*=1.30
        G.slab('PCSV_CanopyPostBrownFoot_'+str(side),
               [(x+side*1.29,y-4.51) for x,y in B.outline(.105,12,0)],
               .35*.82,.58*.82,m['TimberLight'],c)
    # Shallow cream fan seams: visible facade detail, not a changed roof profile.
    for side in (-1,1):
        for j,(x,z) in enumerate(((.87,3.13),(1.19,2.86)),1):
            G.beam('PCSV_CanopyFanSeam_'+str(side)+'_'+str(j),
                   (side*.58,-4.666,3.08),(side*x,-4.666,z-.44),
                   .015,m['Cream'],c)


def build():
    source=BASE/'PokemonCenter_SketchfabBackbone.blend'
    output=ROOT/'PokemonCenter_GameplayRefined.blend'
    if output.exists() and '--replace-generated' not in sys.argv:
        raise FileExistsError('Preserve edits; explicitly authorize regeneration of '+str(output))
    bpy.ops.wm.open_mainfile(filepath=str(source))
    scene=bpy.data.scenes['PCSV_Exterior']
    bpy.context.window.scene=scene
    bpy.context.view_layer.update()
    m=palette()
    window_details(scene,m)
    door_motif(scene,m)
    canopy_details(scene,m)
    scene['ReferenceScope']='Owner supplied gameplay images, upper screens only; accepted backbone retained.'
    scene['ReviewStatus']='Gameplay facade refinement awaiting owner review; backbone accepted 2026-09-20.'
    sys.path.insert(0,str(ROOT))
    import PokemonCenter_GameplayReview as review
    review.configure(scene)
    bpy.ops.wm.save_as_mainfile(filepath=str(output))
    print('SAVED',str(output))


if __name__=='__main__':
    build()
