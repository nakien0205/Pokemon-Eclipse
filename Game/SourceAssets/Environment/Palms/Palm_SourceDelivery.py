"""Deliver and verify the two palms authored in the live Blender review file.

Run with Blender --background --factory-startup --python this_file.
Reads only Palm_DesignReview.blend; never reads the older tree family.
"""

import json
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
REVIEW = ROOT / "Palm_DesignReview.blend"
NAMES = ("Palm_CoconutUpright", "Palm_ShorelineSwept")


def bounds(objects):
    points = [o.matrix_world @ Vector(v) for o in objects for v in o.bound_box]
    return [[min(p[k] for p in points) for k in range(3)],
            [max(p[k] for p in points) for k in range(3)]]


def validate_meshes(objects):
    failures = []
    polygons = 0
    for obj in objects:
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        nonmanifold = sum(not edge.is_manifold for edge in bm.edges)
        degenerate = sum(face.calc_area() < 1e-10 for face in bm.faces)
        volume = bm.calc_volume(signed=True)
        polygons += len(bm.faces)
        bm.free()
        if nonmanifold or degenerate or volume <= 0 or not obj.data.uv_layers:
            failures.append(dict(name=obj.name, nonmanifold=nonmanifold,
                                 degenerate=degenerate, volume=volume))
    return dict(meshes=len(objects), polygons=polygons, failures=failures)


def frame_camera(objects):
    scene = bpy.context.scene
    cam = scene.camera
    rotation = cam.rotation_euler.to_quaternion()
    inverse = rotation.inverted()
    points = [inverse @ (o.matrix_world @ Vector(v))
              for o in objects for v in o.bound_box]
    low = Vector([min(p[k] for p in points) for k in range(3)])
    high = Vector([max(p[k] for p in points) for k in range(3)])
    target = rotation @ ((low + high) / 2)
    cam.location = target + rotation @ Vector((0, 0, 30))
    scene.render.resolution_x = 1100
    scene.render.resolution_y = 1300
    cam.data.ortho_scale = max(high.y-low.y, (high.x-low.x)*1300/1100)*1.15
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == "VIEW_3D":
                area.spaces.active.region_3d.view_location = target
                area.spaces.active.region_3d.view_rotation = rotation
                area.spaces.active.region_3d.view_distance = 17


def deliver(name):
    bpy.ops.wm.open_mainfile(filepath=str(REVIEW))
    scene = bpy.context.scene
    keep = bpy.data.collections[name]
    allowed = set(keep.all_objects) | set(bpy.data.collections["Palm_PreviewOnly"].all_objects)
    for obj in list(bpy.data.objects):
        if obj not in allowed:
            bpy.data.objects.remove(obj, do_unlink=True)
    tree_root = bpy.data.objects[name + "_Root"]
    tree_root.location = (0, 0, 0)
    bpy.context.view_layer.update()
    meshes = [o for o in keep.all_objects if o.type == "MESH"]
    source_check = validate_meshes(meshes)
    assert not source_check["failures"], source_check
    expected_bounds = bounds(meshes)
    expected_names = {o.name for o in meshes}
    expected_palette = {m.name: list(m.diffuse_color) for o in meshes for m in o.data.materials}
    frame_camera(meshes)
    folder = ROOT / name
    folder.mkdir(exist_ok=True)
    source = folder / (name + ".blend")
    export = folder / (name + ".fbx")
    scene.render.filepath = str(folder / (name + "_Preview.png"))
    bpy.ops.object.select_all(action="DESELECT")
    for obj in keep.all_objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = tree_root
    bpy.ops.export_scene.fbx(filepath=str(export), use_selection=True,
                             object_types={"MESH", "EMPTY"}, add_leaf_bones=False,
                             bake_anim=False, axis_forward="-Z", axis_up="Y",
                             mesh_smooth_type="FACE", path_mode="AUTO")
    bpy.ops.object.select_all(action="DESELECT")
    bpy.ops.wm.save_as_mainfile(filepath=str(source))
    bpy.ops.wm.open_mainfile(filepath=str(source))
    reopened = [o for o in bpy.data.collections[name].all_objects if o.type == "MESH"]
    assert {o.name for o in reopened} == expected_names
    bpy.ops.render.render(write_still=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(export))
    imported = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    bpy.context.view_layer.update()
    actual_bounds = bounds(imported)
    delta = max(abs(a-b) for ar, br in zip(expected_bounds, actual_bounds)
                for a, b in zip(ar, br))
    assert len(imported) == len(meshes)
    assert {o.name for o in imported} == expected_names
    assert delta < 0.001, delta
    assert all(o.data.uv_layers for o in imported)
    actual_palette = {m.name: list(m.diffuse_color) for o in imported for m in o.data.materials}
    palette_delta = max(abs(v[i]-actual_palette[n][i])
                        for n, v in expected_palette.items() for i in range(4))
    assert palette_delta < 0.001, palette_delta
    return dict(asset=name, source_reopened=True, source_check=source_check,
                fbx_meshes=len(imported), fbx_names_preserved=True,
                fbx_max_bounds_difference=delta, fbx_uvs_preserved=True,
                fbx_max_palette_difference=palette_delta,
                source=str(source), export=str(export))


if __name__ == "__main__":
    report = []
    for asset_name in NAMES:
        report.append(deliver(asset_name))
        (ROOT / "Palm_Validation.json").write_text(json.dumps(report, indent=2))
    print("PALM_DELIVERY_OK", json.dumps(report))
