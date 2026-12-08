"""Check the reopened source and its actual FBX reimport, without touching Unreal."""

from collections import Counter
from pathlib import Path
import hashlib
import json
import math
import sys
import bpy
import bmesh
from io_scene_fbx import parse_fbx
from mathutils import Vector, kdtree
from mathutils.bvhtree import BVHTree

if str(Path(__file__).resolve().parent) not in sys.path:
    sys.path.insert(0,str(Path(__file__).resolve().parent))
from mesh_surface_contacts import inspect_contacts


def asset_objects(scene):
    return [o for o in scene.objects if o.type=='MESH'
            and not o.users_collection[0].name.startswith('90_')]


def world_corners(obj):
    uv=obj.data.uv_layers.active
    polygons=[]
    for polygon in obj.data.polygons:
        corners=[]
        for index in polygon.loop_indices:
            vertex=obj.data.vertices[obj.data.loops[index].vertex_index]
            corners.append(tuple(obj.matrix_world@vertex.co)+tuple(uv.data[index].uv))
        polygons.append(corners)
    return polygons


def validate():
    source=Path(bpy.data.filepath)
    output=source.parent
    scene=bpy.context.scene
    objects=asset_objects(scene)
    report={'asset':source.stem,'blender':bpy.app.version_string,'source_reopened':str(source),
            'checks':{},'mesh_errors':[],'roundtrip_errors':[],'tolerance_metres':0.0001}
    checks=report['checks']
    checks['saved_source_exists']=source.is_file()
    checks['source_scene_only']=len(bpy.data.scenes)==1
    checks['no_linked_reference_data']=not bpy.data.libraries
    checks['metre_units']=scene.unit_settings.system=='METRIC' and scene.unit_settings.scale_length==1
    checks['all_parts_independent']=all(o.parent is None and len(o.users_collection)==1 for o in objects)
    checks['all_scales_identity']=all(max(abs(s-1) for s in o.scale)<1e-6 for o in objects)
    checks['all_parts_visible']=all(not o.hide_render and not o.hide_viewport for o in objects)
    expected={o.name:world_corners(o) for o in objects}
    materials=Counter()
    for obj in objects:
        bm=bmesh.new()
        bm.from_mesh(obj.data)
        reasons=[]
        if any(not math.isfinite(value) for v in obj.data.vertices for value in v.co):
            reasons.append('nonfinite_vertex')
        if any(not e.is_manifold for e in bm.edges):
            reasons.append('open_or_nonmanifold_edges')
        if bm.calc_volume(signed=True)<=0:
            reasons.append('nonpositive_signed_volume')
        if any(f.calc_area()<1e-10 for f in bm.faces):
            reasons.append('degenerate_face')
        if not obj.data.uv_layers.active:
            reasons.append('missing_uv')
        elif any(not math.isfinite(v) for loop in obj.data.uv_layers.active.data for v in loop.uv):
            reasons.append('nonfinite_uv')
        if len(obj.data.materials)!=1 or obj.data.materials[0] is None:
            reasons.append('material_assignment')
        materials.update(m.name for m in obj.data.materials if m)
        if reasons:
            report['mesh_errors'].append({'object':obj.name,'errors':reasons})
        bm.free()
    checks['closed_positive_finite_meshes_with_uvs']=not report['mesh_errors']
    texture_checks=[]
    texture_paths=[]
    for material_name in materials:
        material=bpy.data.materials[material_name]
        nodes=[n for n in material.node_tree.nodes if n.type=='TEX_IMAGE']
        texture_checks.append(len(nodes)==1 and nodes[0].interpolation=='Closest')
        if nodes:
            image=nodes[0].image
            path=Path(bpy.path.abspath(image.filepath))
            texture_paths.append(path)
            texture_checks.append(bool(image.packed_file) and path.is_file()
                                  and image.packed_file.data==path.read_bytes())
    expected_surfaces=scene.get('surface_material_count',12)
    checks['all_expected_packed_nearest_surfaces']=len(materials)==expected_surfaces and all(texture_checks)
    report['source_objects']=len(objects)
    report['source_triangles']=sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in objects)
    all_points=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
    minimum=[min(p[i] for p in all_points) for i in range(3)]
    maximum=[max(p[i] for p in all_points) for i in range(3)]
    report['dimensions_metres']=[round(b-a,5) for a,b in zip(minimum,maximum)]
    report['ground_minimum_z']=minimum[2]
    checks['grounded_at_zero']=abs(minimum[2])<1e-5
    if scene.get('construction_rule'):
        contacts=inspect_contacts(scene)
        report['exposed_coplanar_conflicts']=len(contacts['exposed_coplanar_conflicts'])
        checks['no_exposed_coplanar_face_conflicts']=not contacts['exposed_coplanar_conflicts']
    if scene.get('ridge_seating_version')==1:
        vertices=[]
        faces=[]
        for obj in objects:
            if not obj.name.startswith('RoofCap_Ridge_'):
                continue
            start=len(vertices)
            vertices.extend(obj.matrix_world@v.co for v in obj.data.vertices)
            faces.extend(tuple(start+i for i in p.vertices) for p in obj.data.polygons)
        ridge=BVHTree.FromPolygons(vertices,faces,all_triangles=False)
        misses=[i for i in range(101) if ridge.ray_cast(Vector((-1.75+i*.035,-.35,4.74)),
                                                       Vector((0,1,0)),.7)[0] is None]
        report['ridge_gap_ray_samples']=101
        report['ridge_gap_ray_misses']=misses
        checks['reported_ridge_gap_blocked']=not misses
    imported=bpy.data.scenes.new('VALIDATION_FBX_IMPORT_ONLY')
    bpy.context.window.scene=imported
    before=set(bpy.data.objects)
    fbx=output/('SM_'+source.stem+'.fbx')
    bpy.ops.import_scene.fbx(filepath=str(fbx),use_image_search=True)
    bpy.context.view_layer.update()
    after=[o for o in bpy.data.objects if o not in before]
    actual={o.name:o for o in after if o.type=='MESH'}
    # Existing names in the same process receive Blender suffixes; recover exact exported identities.
    actual={name:next((o for o in actual.values() if o.name==name or
                      (o.name.startswith(name+'.') and o.name[len(name)+1:].isdigit())),None)
            for name in expected}
    checks['fbx_mesh_count']=len(after)==len(objects) and all(actual.values())
    max_error=0.0
    for name,polygons in expected.items():
        obj=actual[name]
        if obj is None:
            report['roundtrip_errors'].append({'object':name,'error':'missing_mesh'})
            continue
        received=world_corners(obj)
        if len(polygons)!=len(received):
            report['roundtrip_errors'].append({'object':name,'error':'polygon_count'})
            continue
        # Match polygon centres, then every world-space corner and UV. Vertex welding is immaterial.
        tree=kdtree.KDTree(len(received))
        for i,poly in enumerate(received):
            tree.insert(sum((Vector(p[:3]) for p in poly),Vector())/len(poly),i)
        tree.balance()
        matched=set()
        for polygon in polygons:
            center=sum((Vector(p[:3]) for p in polygon),Vector())/len(polygon)
            candidates=tree.find_range(center,.0002)
            best=None
            for _,index,_ in candidates:
                if index in matched or len(received[index])!=len(polygon):
                    continue
                errors=[min(max(abs(a-b) for a,b in zip(corner,other))
                            for other in received[index]) for corner in polygon]
                error=max(errors)
                if best is None or error<best[0]:
                    best=(error,index)
            if best is None or best[0]>.0001:
                report['roundtrip_errors'].append({'object':name,'error':'corner_or_uv_mismatch',
                                                   'maximum_error':None if best is None else best[0]})
                break
            matched.add(best[1])
            max_error=max(max_error,best[0])
    report['max_fbx_corner_uv_error']=max_error
    checks['fbx_world_corners_and_uvs_match']=not report['roundtrip_errors']
    checks['fbx_no_preview_stage']=not any(o.type!='MESH' or o.name.startswith('Preview') for o in after)
    # Read the FBX Video/Content payloads; filenames alone do not prove embedding.
    tree,_=parse_fbx.parse(str(fbx))
    embedded=[]
    def collect_content(element):
        if element.id==b'Video':
            embedded.extend(child.props[0] for child in element.elems
                            if child.id==b'Content' and child.props)
        for child in element.elems:
            collect_content(child)
    collect_content(tree)
    checks['fbx_embeds_all_textures']=all(path.read_bytes() in embedded for path in texture_paths)
    report['embedded_textures_compared']=len(texture_paths)
    imported_surfaces={m.name.split('.')[0]:m for obj in after for m in obj.data.materials if m}
    checks['fbx_material_images_linked']=all(any(node.type=='TEX_IMAGE' and node.image
                                                for node in mat.node_tree.nodes)
                                             for mat in imported_surfaces.values())
    report['all_passed']=all(checks.values())
    report['limits']=['Blender source and FBX validation only; no Unreal import or PIE.',
                      'Preview stage is excluded from the FBX.',
                      'Exterior only; no interior, gameplay, collision or placement acceptance.']
    report['files_sha256']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in [source,fbx]}
    (output/'validation.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'all_passed':report['all_passed'],'objects':len(objects),
                      'triangles':report['source_triangles'],'checks':checks,
                      'mesh_errors':report['mesh_errors'],'roundtrip_errors':report['roundtrip_errors'][:5]}))
    if not report['all_passed']:
        raise RuntimeError('Source validation failed; see validation.json')


if __name__=='__main__':
    validate()
