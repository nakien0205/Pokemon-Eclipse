"""Save, export, validate, and preview task-owned Blender environment meshes."""
import json
from pathlib import Path
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[3] / 'SourceAssets' / 'Environment' / 'StartTown'


def material(name, color, texture=None):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    bsdf.inputs['Base Color'].default_value = (*color, 1)
    bsdf.inputs['Roughness'].default_value = .88
    if texture:
        image = bpy.data.images.load(str(texture), check_existing=True)
        image.pack()
        node = mat.node_tree.nodes.new('ShaderNodeTexImage')
        node.image = image
        node.interpolation = 'Closest'
        mat.node_tree.links.new(node.outputs['Color'], bsdf.inputs['Base Color'])
    return mat


def mesh(name, vertices, faces, mat, uv_scale=1):
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], faces)
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    data.materials.append(mat)
    uv = data.uv_layers.new(name='UVMap')
    for poly in data.polygons:
        axes = (0, 1) if abs(poly.normal.z) > .5 else ((0, 2) if abs(poly.normal.y) > .5 else (1, 2))
        for loop in poly.loop_indices:
            co = data.vertices[data.loops[loop].vertex_index].co
            uv.data[loop].uv = (co[axes[0]] / uv_scale, co[axes[1]] / uv_scale)
    return obj


def box(name, center, size, mat):
    bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(mat)
    return obj


def export_group(name, objects):
    ROOT.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.fbx(filepath=str(ROOT / (name + '.fbx')), use_selection=True,
        object_types={'MESH'}, apply_unit_scale=True, global_scale=1,
        axis_forward='-Y', axis_up='Z', bake_anim=False, path_mode='COPY', embed_textures=True)
    return {'name': name, 'parts': len(objects),
        'vertices': sum(len(o.data.vertices) for o in objects),
        'triangles': sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in objects),
        'uv_meshes': sum(bool(o.data.uv_layers) for o in objects),
        'zero_area_faces': sum(sum(p.area < 1e-10 for p in o.data.polygons) for o in objects)}


def preview(name, location, target, ortho, resolution=(1200, 900)):
    scene = bpy.context.scene
    bpy.ops.object.camera_add(location=location)
    camera = bpy.context.object
    camera.name = 'Preview_Camera'
    camera.rotation_euler = (Vector(target)-camera.location).to_track_quat('-Z','Y').to_euler()
    camera.data.type = 'ORTHO'
    camera.data.ortho_scale = ortho
    scene.camera = camera
    bpy.ops.object.light_add(type='SUN', location=(0,0,20))
    sun = bpy.context.object
    sun.name = 'Preview_Sun'
    sun.rotation_euler = (.45,-.45,-.35)
    sun.data.energy = 2.0
    sun.data.angle = .25
    scene.world.color = (.35,.4,.45)
    scene.render.engine = 'BLENDER_EEVEE'
    scene.render.resolution_x, scene.render.resolution_y = resolution
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.filepath = str(ROOT / (name + '_Preview.png'))
    scene.view_settings.view_transform = 'Standard'
    scene.render.film_transparent = False
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / (name + '.blend')))
    bpy.ops.render.render(write_still=True)


def validate_saved(name, entries):
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / (name + '.blend')))
    saved = [o for o in bpy.data.objects if o.type == 'MESH']
    validation = {'blender': bpy.app.version_string, 'reopened': True,
        'source_mesh_count': len(saved), 'exports': entries, 'fbx_roundtrip': []}
    for entry in entries:
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=str(ROOT / (entry['name'] + '.fbx')))
        imported = [o for o in bpy.data.objects if o not in before and o.type == 'MESH']
        validation['fbx_roundtrip'].append({'name':entry['name'],'parts':len(imported),
            'uv_meshes':sum(bool(o.data.uv_layers) for o in imported),
            'dimensions_m': [round(float(max((o.matrix_world @ Vector(c))[k] for o in imported for c in o.bound_box)
                - min((o.matrix_world @ Vector(c))[k] for o in imported for c in o.bound_box)),4) for k in range(3)]})
        for obj in imported:
            bpy.data.objects.remove(obj, do_unlink=True)
    (ROOT / (name + '_Validation.json')).write_text(json.dumps(validation, indent=2))
    print('SOURCE_VALIDATION=' + json.dumps(validation))
