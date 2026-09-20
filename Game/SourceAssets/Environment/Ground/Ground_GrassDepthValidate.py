"""Reopen, check, export, round-trip, and render the two turf-depth sources."""
import bpy
import bmesh
import hashlib
import json
from pathlib import Path
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
VARIANTS = ('Ground_TurfUpright', 'Ground_TurfRaisedPixels')


def bounds(obj):
    points = [obj.matrix_world @ v.co for v in obj.data.vertices]
    return [min(p[a] for p in points) for a in range(3)] + [max(p[a] for p in points) for a in range(3)]


def check_source(name, expected=None):
    objects = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    if expected is None:
        expected = 1138 if name.endswith('Upright') else 380
    assert len(objects) == expected, (name, len(objects))
    expected_bounds = {}
    total_triangles = 0
    for obj in objects:
        assert len(obj.data.uv_layers) == 1, obj.name
        assert all(abs(s-1) < 1e-6 for s in obj.scale), obj.name
        assert obj.data.users == 1, obj.name
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        assert all(f.calc_area() > 1e-10 for f in bm.faces), obj.name
        if not obj.name.endswith('_Surface'):
            assert all(e.is_manifold for e in bm.edges), obj.name
            assert bm.calc_volume(signed=True) > 0, obj.name
        else:
            assert len(bm.faces) == 1, obj.name
        bm.free()
        obj.data.calc_loop_triangles()
        total_triangles += len(obj.data.loop_triangles)
        extent = bounds(obj)
        assert min(extent[:2]) >= -2.00001 and max(extent[3:5]) <= 2.00001, (obj.name, extent)
        expected_bounds[obj.name] = extent
    return objects, expected_bounds, total_triangles


def export_and_roundtrip(name, objects, expected):
    scene = bpy.context.scene
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    path = ROOT/name/(name+'.fbx')
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True,
                             bake_anim=False, path_mode='COPY', embed_textures=True)
    check_scene = bpy.data.scenes.new(name+'_Roundtrip')
    bpy.context.window.scene = check_scene
    bpy.ops.import_scene.fbx(filepath=str(path))
    meshes = {o.name: o for o in check_scene.objects if o.type == 'MESH'}
    # Blender adds numeric suffixes because originals are still loaded.
    matched = {}
    for obj in meshes.values():
        key = obj.name.rsplit('.', 1)[0] if obj.name.rsplit('.', 1)[-1].isdigit() else obj.name
        assert key in expected, obj.name
        assert len(obj.data.uv_layers) == 1, obj.name
        assert len(obj.data.materials) > 0, obj.name
        assert max(abs(a-b) for a, b in zip(bounds(obj), expected[key])) < 2e-5, obj.name
        matched[key] = obj
    assert set(matched) == set(expected)
    for obj in matched.values():
        if obj.name.startswith(name+'_Surface'):
            images = [node.image for mat in obj.data.materials for node in mat.node_tree.nodes if node.type == 'TEX_IMAGE']
            assert images and all(image and image.has_data for image in images)
    bpy.context.window.scene = scene
    for obj in list(check_scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.data.scenes.remove(check_scene)
    return {'mesh_names_counts_bounds_uvs_materials_textures': 'PASS', 'meshes': len(matched)}


def previews(name):
    scene = bpy.context.scene
    directory = ROOT/name
    scene.render.filepath = str(directory/(name+'_Preview.png'))
    bpy.ops.render.render(write_still=True)
    camera = scene.camera
    camera.location = (.8, -1.1, .8)
    target = Vector((0, 0, .025))
    camera.rotation_euler = (target-camera.location).to_track_quat('-Z', 'Y').to_euler()
    camera.data.ortho_scale = 1.35
    scene.render.resolution_x, scene.render.resolution_y = 1100, 800
    scene.render.filepath = str(directory/(name+'_Detail.png'))
    bpy.ops.render.render(write_still=True)


def main():
    report = {}
    for name in VARIANTS:
        bpy.ops.wm.open_mainfile(filepath=str(ROOT/name/(name+'.blend')))
        assert bpy.context.scene.name == name
        assert all(image.packed_file for image in bpy.data.images if image.type == 'IMAGE')
        objects, expected, triangles = check_source(name)
        result = {'reopen': 'PASS', 'geometry_uv_scale_independence': 'PASS',
                  'mesh_count': len(objects), 'triangles': triangles,
                  'height_m': max(b[5] for b in expected.values()),
                  'flat_surface_intentionally_open': True}
        result['fbx_reimport'] = export_and_roundtrip(name, objects, expected)
        previews(name)
        report[name] = result
        (ROOT/'Ground_GrassDepthValidation.json').write_text(json.dumps(report, indent=2)+'\n')
        print('VALIDATED_VARIANT', name, flush=True)
    original = json.loads((ROOT/'Ground_GrassDepthBuild.json').read_text())['original_hashes']
    assert all(hashlib.sha256((ROOT/name).read_bytes()).hexdigest() == digest for name, digest in original.items())
    report['original_files_unchanged'] = True
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Ground_GrassDepthReview.blend'))
    assert len([o for o in bpy.context.scene.objects if o.type == 'MESH']) == 1518
    bpy.ops.render.render(write_still=True)
    report['review_reopen_mesh_count'] = 1518
    (ROOT/'Ground_GrassDepthValidation.json').write_text(json.dumps(report, indent=2)+'\n')
    print('GROUND_DEPTH_VALIDATION_PASS', flush=True)


if __name__ == '__main__':
    main()
