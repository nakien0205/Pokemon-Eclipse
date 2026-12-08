"""Create restrained pixel surface finishes with no depicted construction parts."""

from pathlib import Path
import math
import bpy


# Explicit sRGB pigment palette matching the darker owner-selected render.
COLORS={'plaster':'b8a477','ivory':'ab9d73','timber':'25170d','planks':'523116',
        'stone':'474a3e','sandstone':'796b47','glass':'223e4f','teal':'14322c',
        'teal_dark':'0c1d18','brass':'704312','mortar':'242620',
        'clay0':'672311','clay1':'702812','clay2':'7a2d16','clay3':'6d2511','clay4':'7f3017'}


def make_finishes(directory):
    directory=Path(directory)
    directory.mkdir(parents=True,exist_ok=True)
    materials={}
    for name,hex_color in COLORS.items():
        base=[int(hex_color[i:i+2],16)/255 for i in (0,2,4)]
        pixels=[]
        for y in range(64):
            for x in range(64):
                # Broad, quiet pigment / grain clusters, never tile, brick or board outlines.
                grain=math.sin(x/11+math.sin(y/13)) if name not in ('timber','planks','teal','teal_dark') \
                      else math.sin(y/2.2+math.sin(x/17)*.55)
                level=0 if grain<-.4 else (1 if grain<.65 else 2)
                amplitude=.008 if name in ('plaster','ivory','glass','brass') else .018
                srgb=[max(0,min(1,v+(level-1)*amplitude)) for v in base]
                # Generated image storage writes these sRGB samples directly to PNG.
                # Converting them to linear here would darken them a second time on load.
                pixels.extend(srgb+[1])
        image_name='T_SeabreezeV3_'+name
        previous=bpy.data.images.get(image_name)
        if previous:
            previous.name=image_name+'_PreviousPalette'
        image=bpy.data.images.new(image_name,width=64,height=64,alpha=False)
        image.colorspace_settings.name='sRGB'
        image.pixels.foreach_set(pixels)
        image.file_format='PNG'
        path=directory/(image.name+'.png')
        image.filepath_raw=str(path)
        image.save()
        image.pack()
        image.filepath=str(path)
        if previous:
            previous.user_remap(image)
            bpy.data.images.remove(previous)
        material=bpy.data.materials.get('M_SeabreezeV3_'+name) or bpy.data.materials.new('M_SeabreezeV3_'+name)
        material.use_nodes=True
        nodes=material.node_tree.nodes
        shader=next(n for n in nodes if n.type=='BSDF_PRINCIPLED')
        shader.inputs['Roughness'].default_value=1
        shader.inputs['Specular IOR Level'].default_value=0
        texture=next((node for node in nodes if node.type=='TEX_IMAGE'),None) or nodes.new('ShaderNodeTexImage')
        texture.image=image
        texture.interpolation='Closest'
        texture.extension='REPEAT'
        texture.label='Surface finish only: no tile, brick, plank or trim depicted'
        texture.location=(-350,50)
        material.node_tree.links.new(texture.outputs['Color'],shader.inputs['Base Color'])
        material['surface_rule']='Construction parts are geometry; texture describes only their material finish'
        materials[name]=material
    return materials
