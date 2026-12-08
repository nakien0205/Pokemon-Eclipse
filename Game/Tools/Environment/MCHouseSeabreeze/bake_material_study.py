"""Bake native material colors to portable diffuse textures before FBX export."""

from pathlib import Path
import json
import bpy


def bake_study():
    source=Path(bpy.data.filepath)
    output=source.parent
    if source.stem!='MC_House_Seabreeze_v2':
        raise RuntimeError('This bake is scoped to the second material study')
    scene=bpy.context.scene
    graph_copy=output/'MC_House_Seabreeze_v2_MaterialGraphStudy.blend'
    if graph_copy.exists():
        raise RuntimeError('Material graph study already exists; inspect before rebaking')
    bpy.ops.wm.save_as_mainfile(filepath=str(graph_copy),copy=True)
    bake_scene=bpy.data.scenes.new('TEMP_MaterialBake')
    bake_scene.render.engine='CYCLES'
    bake_scene.cycles.samples=1
    bpy.context.window.scene=bake_scene
    data=bpy.data.meshes.new('TEMP_BakePlane_Mesh')
    data.from_pydata([(0,0,0),(1,0,0),(1,1,0),(0,1,0)],[],[(0,1,2,3)])
    uv=data.uv_layers.new(name='UV_Bake')
    for index,co in enumerate([(0,0),(1,0),(1,1),(0,1)]):
        uv.data[index].uv=co
    plane=bpy.data.objects.new('TEMP_BakePlane',data)
    bake_scene.collection.objects.link(plane)
    plane.select_set(True)
    bpy.context.view_layer.objects.active=plane
    records=[]
    materials=[m for m in bpy.data.materials if m.name.startswith('M_Seabreeze_')]
    for material in materials:
        key=material.name.removeprefix('M_Seabreeze_')
        plane.data.materials.clear()
        plane.data.materials.append(material)
        nodes=material.node_tree.nodes
        links=material.node_tree.links
        shader=next(n for n in nodes if n.type=='BSDF_PRINCIPLED')
        color_link=shader.inputs['Base Color'].links[0]
        color_socket=color_link.from_socket
        output_node=next(n for n in nodes if n.type=='OUTPUT_MATERIAL')
        emission=nodes.new('ShaderNodeEmission')
        links.new(color_socket,emission.inputs['Color'])
        links.new(emission.outputs[0],output_node.inputs['Surface'])
        image=bpy.data.images.new('T_Seabreeze_'+key+'_v2',width=128,height=128,alpha=False)
        image.colorspace_settings.name='sRGB'
        target=nodes.new('ShaderNodeTexImage')
        target.image=image
        nodes.active=target
        bpy.ops.object.bake(type='EMIT',margin=0,use_clear=True)
        path=output/'textures'/(image.name+'.png')
        image.file_format='PNG'
        image.filepath_raw=str(path)
        image.save()
        image.pack()
        image.filepath='//textures/'+path.name
        # FBX recognizes a direct image-to-base-color link, unlike an arbitrary native graph.
        nodes.clear()
        texture=nodes.new('ShaderNodeTexImage')
        texture.image=image
        texture.interpolation='Closest'
        texture.extension='REPEAT'
        texture.label='128px material study, baked from retained native graph'
        texture.location=(-350,50)
        shader=nodes.new('ShaderNodeBsdfPrincipled')
        shader.inputs['Roughness'].default_value=1
        shader.inputs['Specular IOR Level'].default_value=0
        shader.location=(0,50)
        output_node=nodes.new('ShaderNodeOutputMaterial')
        output_node.location=(350,50)
        links.new(texture.outputs['Color'],shader.inputs['Base Color'])
        links.new(shader.outputs[0],output_node.inputs['Surface'])
        records.append({'material':material.name,'texture':path.name,'resolution':[128,128]})
        print('BAKED',key,flush=True)
    bpy.context.window.scene=scene
    bpy.data.objects.remove(plane,do_unlink=True)
    bpy.data.meshes.remove(data)
    bpy.data.scenes.remove(bake_scene)
    for obj in scene.objects:
        obj.select_set(obj.type=='MESH' and not obj.name.startswith('Preview'))
    bpy.ops.export_scene.fbx(filepath=str(output/('SM_'+source.stem+'.fbx')),
                             use_selection=True,object_types={'MESH'},apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',
                             mesh_smooth_type='FACE',path_mode='COPY',embed_textures=True,
                             bake_anim=False,add_leaf_bones=False)
    for obj in scene.objects:
        obj.select_set(False)
    bpy.ops.wm.save_as_mainfile(filepath=str(source))
    (output/'material-study-provenance.json').write_text(json.dumps({
        'study':'v2, pending owner visual acceptance','preserved_graph_source':graph_copy.name,
        'roof_authorship':'Imagegen revision guided by the recovered atlas as a style reference',
        'other_surfaces':'Original v1 pixels, mixed with restrained material colors in native Blender nodes',
        'portable_bake':'Blender emission bake, 128x128, nearest sampling; source graph retained',
        'materials':records},indent=2)+'\n',encoding='utf-8')


if __name__=='__main__':
    bake_study()
