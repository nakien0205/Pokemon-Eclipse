"""Save a separate, quieter material study while preserving the rejected first pass."""

from pathlib import Path
import shutil
import bpy


def linear_hex(value):
    values=[int(value[i:i+2],16)/255 for i in (0,2,4)]
    return tuple(v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in values)+(1,)


def revise_materials():
    source=Path(bpy.data.filepath)
    output=source.parent.parent/'MC_House_Seabreeze_v2'
    blend=output/'MC_House_Seabreeze_v2.blend'
    if blend.exists():
        raise RuntimeError('Keep existing material studies; do not replace one silently')
    textures=output/'textures'
    textures.mkdir(parents=True,exist_ok=True)
    for path in (source.parent/'textures').glob('*.png'):
        shutil.copy2(path,textures/path.name)
    generated=Path(r'C:\Users\phong\.codex\generated_images\01a168ba-3e61-79f2-a748-84f0031764af\exec-55c85e31-0f3e-4c8d-9596-20ff435e2473.png')
    shutil.copy2(generated,textures/'T_Seabreeze_roof.png')
    scene=bpy.context.scene
    scene.name='MC_House_Seabreeze_v2'
    scene['material_study']='Revision 2: roof image study, lower repetition, quiet walls, restrained highlights'
    scene['texture_provenance']='Original procedural textures with a new imagegen roof; reference atlas was style guidance only'
    colors={'plaster':('ddd2b6',.97),'ivory':('d6ceb3',.94),'timber':('6b543f',.50),
            'planks':('9a7953',.38),'stone':('909387',.65),'sandstone':('b7ad90',.90),
            'glass':('668797',.65),'teal':('4f7a73',.58),'teal_dark':('3c5f57',.65),
            'brass':('b18c4b',.86),'roof_cap':('a66846',.97)}
    for material in [m for m in bpy.data.materials if m.name.startswith('M_Seabreeze_')]:
        key=material.name.removeprefix('M_Seabreeze_')
        nodes=material.node_tree.nodes
        links=material.node_tree.links
        texture=next(n for n in nodes if n.type=='TEX_IMAGE')
        texture.image=bpy.data.images.load(str(textures/('T_Seabreeze_'+key+'.png')),check_existing=False)
        texture.image.pack()
        texture.image.filepath='//textures/T_Seabreeze_'+key+'.png'
        shader=next(n for n in nodes if n.type=='BSDF_PRINCIPLED')
        shader.inputs['Roughness'].default_value=1
        shader.inputs['Metallic'].default_value=0
        if 'Specular IOR Level' in shader.inputs:
            shader.inputs['Specular IOR Level'].default_value=0
        if key=='roof':
            uv=nodes.new('ShaderNodeTexCoord')
            uv.location=(-1050,100)
            scale=nodes.new('ShaderNodeVectorMath')
            scale.operation='MULTIPLY'
            scale.inputs[1].default_value=(128,128,1)
            scale.label='Logical pixel grid: 128 samples per texture'
            scale.location=(-850,100)
            floor=nodes.new('ShaderNodeVectorMath')
            floor.operation='FLOOR'
            floor.location=(-670,100)
            center=nodes.new('ShaderNodeVectorMath')
            center.operation='ADD'
            center.inputs[1].default_value=(.5,.5,0)
            center.location=(-500,100)
            divide=nodes.new('ShaderNodeVectorMath')
            divide.operation='MULTIPLY'
            divide.inputs[1].default_value=(1/128,1/128,1)
            divide.location=(-330,100)
            texture.location=(-130,100)
            shader.location=(420,100)
            links.new(uv.outputs['UV'],scale.inputs[0])
            links.new(scale.outputs[0],floor.inputs[0])
            links.new(floor.outputs[0],center.inputs[0])
            links.new(center.outputs[0],divide.inputs[0])
            links.new(divide.outputs[0],texture.inputs['Vector'])
            texture.label='New roof study: no boxed scratch motif'
        else:
            color,amount=colors[key]
            mix=nodes.new('ShaderNodeMixRGB')
            mix.blend_type='MIX'
            mix.label='Quiet material color / retained texture amount'
            mix.location=(-100,80)
            mix.inputs[0].default_value=amount
            mix.inputs[2].default_value=linear_hex(color)
            links.new(texture.outputs['Color'],mix.inputs[1])
            links.new(mix.outputs[0],shader.inputs['Base Color'])
    for obj in scene.objects:
        if obj.type!='MESH' or 'Roof' not in obj.name or 'Course' not in obj.name:
            continue
        uv=obj.data.uv_layers.active
        for loop_index,loop in enumerate(obj.data.loops):
            p=obj.matrix_world@obj.data.vertices[loop.vertex_index].co
            if obj.name.startswith('Veranda_'):
                u,v=(p.x+3.57)/3.94,(p.y+4.14)/1.71*.5
            else:
                side=obj.name.split('_')[1]
                if side in ('Front','Back'):
                    u=(p.x+3.94)/3.94
                    v=((p.y+3) if side=='Front' else (3-p.y))/3*5/6
                else:
                    u=(p.y+3)/3.94
                    v=(3.94-abs(p.x))/(3.94-1.92)*5/6
            uv.data[loop_index].uv=(u,v)
    scene.view_settings.exposure=-.3
    for obj in scene.objects:
        if obj.type=='LIGHT':
            obj.data.energy*=.8
    bpy.context.view_layer.update()
    for obj in scene.objects:
        obj.select_set(obj.type=='MESH' and not obj.name.startswith('Preview'))
    fbx=output/'SM_MC_House_Seabreeze_v2.fbx'
    bpy.ops.export_scene.fbx(filepath=str(fbx),use_selection=True,object_types={'MESH'},
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',
                             path_mode='COPY',embed_textures=True,bake_anim=False,add_leaf_bones=False)
    for obj in scene.objects:
        obj.select_set(False)
    scene.render.filepath=str(output/'MC_House_Seabreeze_v2_Preview.png')
    bpy.ops.wm.save_as_mainfile(filepath=str(blend))
    print('MATERIAL_STUDY_SAVED',blend,flush=True)


if __name__=='__main__':
    revise_materials()
