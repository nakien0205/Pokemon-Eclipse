"""Render the source's front and reverse sides without saving preview-only changes."""

from pathlib import Path
import bpy


def render_views():
    source=Path(bpy.data.filepath)
    output=source.parent
    scene=bpy.context.scene
    for camera,filename in [('Preview_ThreeQuarter',source.stem+'_Preview.png'),
                            ('Preview_Rear',source.stem+'_Rear.png')]+ \
                           ([(name,source.stem+'_'+name.removeprefix('Preview_')+'.png')
                             for name in ['Preview_JointDetail','Preview_RoofDetail']]
                            if source.stem.endswith('_v3') else []):
        scene.camera=bpy.data.objects[camera]
        scene.render.filepath=str(output/filename)
        bpy.ops.render.render(write_still=True)
        print('RENDERED',filename,flush=True)


if __name__=='__main__':
    render_views()
