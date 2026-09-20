"""Non-cropped review cameras and renders for the gameplay facade refinement."""
from pathlib import Path
import sys
import bpy
from mathutils import Vector

ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT.parent/'SketchfabBackbone'))
from PokemonCenter_BackboneReview import aim,frame_view


def configure(scene):
    views={'Front':(0,-20,8.5),'ThreeQuarter':(-11,-17,10),
           'Side':(-21,0,9),'Rear':(0,21,9)}
    for name,pos in views.items():
        camera=scene.objects['PCSV_Review_'+name]
        camera.data.type='PERSP'
        camera.data.lens=48
        camera.location=pos
        aim(camera,(0,-.4,2.45))
    top=scene.objects['PCSV_Review_Top']
    top.data.ortho_scale=15.6
    aim(top,(0,-.7,0))
    scene.render.resolution_x=1100
    scene.render.resolution_y=900
    scene.camera=scene.objects['PCSV_Review_ThreeQuarter']
    frame_view(scene)


def render(scene,names):
    configure(scene)
    for name in names:
        scene.camera=scene.objects['PCSV_Review_'+name]
        scene.render.filepath=str(ROOT/('PokemonCenter_GameplayRefined_'+name+'.png'))
        bpy.ops.render.render(write_still=True,scene=scene.name)
    scene.camera=scene.objects['PCSV_Review_ThreeQuarter']


if __name__=='__main__':
    names=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else ['Front','ThreeQuarter','Side','Rear','Top']
    render(bpy.data.scenes['PCSV_Exterior'],names)
