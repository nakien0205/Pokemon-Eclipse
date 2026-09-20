"""Reopen and validate the coastal sources and their FBX exports in Blender."""
import json
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
SHAPES = ("Straight", "ConvexCurve", "ConcaveCurve", "Corner", "PierEdge")
NAMES = [f"Shoreline_{shape}_{treatment}" for shape in SHAPES
         for treatment in ("Clean", "WetFoam")]
NAMES += ["Beach_Sand_Open", "Beach_Sand_GrassEdge", "Water_Nearshore", "Water_Open"]


def inspect_mesh(ob):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    result = {
        "name": ob.name,
        "vertices": len(bm.verts),
        "faces": len(bm.faces),
        "non_manifold_edges": sum(not e.is_manifold for e in bm.edges),
        "degenerate_faces": sum(f.calc_area() < 1e-10 for f in bm.faces),
        "volume": bm.calc_volume(signed=True),
        "uv_layers": len(ob.data.uv_layers),
        "unit_scale": all(abs(v - 1) < 1e-5 for v in ob.scale),
        "unparented": ob.parent is None,
    }
    bm.free()
    assert result["non_manifold_edges"] == 0, result
    assert result["degenerate_faces"] == 0 and result["volume"] > 0, result
    assert result["uv_layers"] and result["unit_scale"] and result["unparented"], result
    assert len(ob.data.materials), ob.name
    return result


def dimensions(ob):
    coords = [ob.matrix_world @ Vector(v) for v in ob.bound_box]
    return [max(v[i] for v in coords) - min(v[i] for v in coords) for i in range(3)]


def verify_asset(name):
    source = ROOT / name / (name + ".blend")
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
    assert name in bpy.data.scenes, name
    scene = bpy.data.scenes[name]
    bpy.context.window.scene = scene
    # Normalize library-style sources to documents with an active asset scene.
    if not scene.get("CoastDocumentNormalized", False):
        for extra in list(bpy.data.scenes):
            if extra != scene and not extra.objects:
                bpy.data.scenes.remove(extra)
        scene["CoastDocumentNormalized"] = True
        bpy.ops.wm.save_as_mainfile(filepath=str(source), check_existing=False, compress=True)
        bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
        assert bpy.context.scene.name == name, (name, "active scene")
        scene = bpy.context.scene
    meshes = [ob for ob in scene.objects if ob.get("SourceRole") == "Asset"]
    expected_count = 3 if name.endswith("WetFoam") else 1
    assert len(meshes) == expected_count, (name, len(meshes))
    result = {"name": name, "source_reopened": True,
              "meshes": [inspect_mesh(ob) for ob in meshes]}
    expected = {}
    for ob in meshes:
        images = [n.image for m in ob.data.materials for n in m.node_tree.nodes
                  if n.type == "TEX_IMAGE"]
        assert images and all(im and im.packed_file for im in images), ob.name
        assert all(Path(bpy.path.abspath(im.filepath)).is_file() for im in images), ob.name
        expected[ob.name] = {"dimensions": dimensions(ob), "volume":
                             next(m["volume"] for m in result["meshes"] if m["name"] == ob.name)}
    sand = next((ob for ob in meshes if ob.name.endswith("_SandBody")), None)
    sand_vertices = [list(v.co) for v in sand.data.vertices] if sand else None
    scene.render.filepath = str(ROOT / name / (name + "_Preview.png"))
    bpy.ops.render.render(write_still=True)
    assert Path(scene.render.filepath).stat().st_size > 1000
    # Remove only this background process's reopened data before FBX import.
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT / name / (name + ".fbx")), use_anim=False)
    imported = [ob for ob in scene.objects if ob.type == "MESH"]
    assert len(imported) == expected_count, (name, "FBX mesh count", len(imported))
    import_results = []
    for ob in imported:
        assert ob.name in expected, ob.name
        check = inspect_mesh(ob)
        dims = dimensions(ob)
        assert all(abs(a-b) < 0.0001 for a, b in zip(dims, expected[ob.name]["dimensions"])), (ob.name, dims)
        assert abs(check["volume"] - expected[ob.name]["volume"]) < 0.0001, ob.name
        images = [n.image for m in ob.data.materials for n in m.node_tree.nodes
                  if n.type == "TEX_IMAGE"]
        assert images and all(im and im.has_data for im in images), ob.name
        check["dimensions_match"] = True
        check["textures_loaded"] = True
        import_results.append(check)
    result["fbx_reimport"] = import_results
    return result, sand_vertices


def main():
    report = {"blender_version": bpy.app.version_string, "assets": [], "passed": False}
    sand = {}
    for name in NAMES:
        result, vertices = verify_asset(name)
        report["assets"].append(result)
        sand[name] = vertices
        print("COAST_ASSET_PASS", name, flush=True)
    for shape in SHAPES:
        assert sand[f"Shoreline_{shape}_Clean"] == sand[f"Shoreline_{shape}_WetFoam"], shape
    report["identical_clean_wet_sand_pairs"] = len(SHAPES)
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / "Coast_Review.blend"), load_ui=False, use_scripts=False)
    assert all(name in bpy.data.scenes for name in NAMES)
    assert "Coast_Review" in bpy.data.scenes and "Coast_TreatmentComparison" in bpy.data.scenes
    report["review_reopened"] = True
    report["passed"] = True
    report["asset_count"] = len(report["assets"])
    report["asset_mesh_count"] = sum(len(a["meshes"]) for a in report["assets"])
    (ROOT / "Coast_Validation.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print("COAST_ALL_PASS", report["asset_count"], report["asset_mesh_count"], flush=True)


if __name__ == "__main__":
    main()
