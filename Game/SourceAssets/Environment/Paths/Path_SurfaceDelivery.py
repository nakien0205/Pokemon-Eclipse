"""Save, reopen, export and verify the current refined Path source in Blender."""
import json
import re
from pathlib import Path

import bpy
import bmesh
from mathutils import Vector

ROOT = Path(r'D:\Python\Projects\Pokemon Solarus\Game\SourceAssets\Environment\Paths')


def mesh_signature(obj):
    mesh=obj.data
    return {
        'vertices':[tuple(v.co) for v in mesh.vertices],
        'faces':[tuple(p.vertices) for p in mesh.polygons],
        'matrix':[list(row) for row in obj.matrix_world],
        'uv':[[tuple(x.uv) for x in layer.data] for layer in mesh.uv_layers],
    }


def bounds(obj):
    points=[obj.matrix_world @ Vector(c) for c in obj.bound_box]
    return [min(p[i] for p in points) for i in range(3)]+[max(p[i] for p in points) for i in range(3)]


def deliver_current():
    window=bpy.context.window_manager.windows[0]
    scene=window.scene
    scene.view_layers[0].update()
    asset=scene.name
    meshes=[o for o in scene.objects if o.type=='MESH']
    details=[o for o in meshes if 'DetailRole' in o]
    assert len(details)==14, (asset,len(details))
    base=[o for o in meshes if o not in details]
    signatures={o.name:mesh_signature(o) for o in base}
    backup=ROOT/'Path_BeforeSurfaceRefinement'/asset/(asset+'.blend')
    with bpy.data.libraries.load(str(backup),link=False) as (src,dst):
        dst.objects=list(signatures)
    for name,original in zip(signatures,dst.objects):
        assert original is not None and mesh_signature(original)==signatures[name], 'Base changed: '+name
        bpy.data.objects.remove(original,do_unlink=True)

    surface=next(o for o in base if o.name.endswith('_Surface'))
    source_bounds={o.name:bounds(o) for o in meshes}
    geometry=[]
    min_offset,max_offset=100,-100
    for obj in meshes:
        bm=bmesh.new();bm.from_mesh(obj.data)
        bad_edges=sum(not e.is_manifold for e in bm.edges)
        bad_faces=sum(f.calc_area()<1e-10 for f in bm.faces)
        volume=bm.calc_volume(signed=True);bm.free()
        assert bad_edges==0 and bad_faces==0 and volume>0, (obj.name,bad_edges,bad_faces,volume)
        assert obj.data.uv_layers and all(abs(x-1)<1e-6 for x in obj.scale)
        geometry.append({'name':obj.name,'vertices':len(obj.data.vertices),'volume':volume})
        if obj in details:
            for v in obj.data.vertices:
                p=surface.matrix_world.inverted() @ obj.matrix_world @ v.co
                hit,point,normal,_=surface.ray_cast(Vector((p.x,p.y,3)),Vector((0,0,-1)))
                assert hit and normal.z>0.1, 'Unsupported detail: '+obj.name
                delta=p.z-point.z
                min_offset=min(min_offset,delta);max_offset=max(max_offset,delta)
            assert min_offset>=-.0071 and max_offset<=.0771, (min_offset,max_offset)

    scene.render.filepath=str(ROOT/asset/(asset+'_Preview.png'))
    path=ROOT/asset/(asset+'.blend')
    with bpy.context.temp_override(window=window,scene=scene):
        bpy.ops.wm.save_as_mainfile(filepath=str(path))
    bpy.ops.wm.open_mainfile(filepath=str(path))
    window=bpy.context.window_manager.windows[0];scene=window.scene
    assert len([o for o in scene.objects if o.type=='MESH'])==len(meshes)
    for name,sig in signatures.items():
        assert mesh_signature(scene.objects[name])==sig
    meshes=[o for o in scene.objects if o.type=='MESH']
    area=next(a for a in window.screen.areas if a.type=='VIEW_3D')
    region=next(r for r in area.regions if r.type=='WINDOW')
    with bpy.context.temp_override(window=window,area=area,region=region,scene=scene,
                                   selected_objects=meshes,selected_editable_objects=meshes):
        bpy.ops.export_scene.fbx(filepath=str(ROOT/asset/(asset+'.fbx')),use_selection=True,
                                 object_types={'MESH'},bake_anim=False,add_leaf_bones=False,
                                 path_mode='COPY',embed_textures=True)
        bpy.ops.render.render(write_still=True)

    temporary=bpy.data.scenes.new(asset+'_ExportVerification')
    window.scene=temporary
    with bpy.context.temp_override(window=window,area=area,region=region,scene=temporary):
        bpy.ops.import_scene.fbx(filepath=str(ROOT/asset/(asset+'.fbx')))
    imported=[o for o in temporary.objects if o.type=='MESH']
    temporary.view_layers[0].update()
    assert len(imported)==len(meshes)
    largest_error=0
    for original in meshes:
        stem=re.sub(r'\.\d+$','',original.name)
        candidates=[o for o in imported if re.sub(r'\.\d+$','',o.name)==stem]
        assert len(candidates)==1,original.name
        obj=candidates[0]
        error=max(abs(a-b) for a,b in zip(bounds(obj),source_bounds[original.name]))
        largest_error=max(largest_error,error)
        assert error<1e-4 and obj.data.uv_layers, (obj.name,error)
        assert len(obj.data.materials)==len(original.data.materials)
        assert len(obj.data.polygons)==len(original.data.polygons)
        for a,b in zip(obj.data.polygons,original.data.polygons):
            assert a.material_index==b.material_index
    used_materials={m for o in meshes+imported for m in o.data.materials if m and m.use_nodes}
    used_images={n.image for m in used_materials for n in m.node_tree.nodes if n.type=='TEX_IMAGE' and n.image}
    assert used_images and all(img.has_data for img in used_images)
    for obj in list(temporary.objects):
        bpy.data.objects.remove(obj,do_unlink=True)
    window.scene=scene;bpy.data.scenes.remove(temporary)
    report={'asset':asset,'source_reopened':True,'original_meshes_unchanged':list(signatures),
            'meshes':geometry,'detail_count':len(details),'surface_offset_range':[min_offset,max_offset],
            'fbx_mesh_count':len(imported),'fbx_max_bounds_error':largest_error,
            'fbx_uv_materials_faces_verified':True,'preview':scene.render.filepath}
    (ROOT/asset/(asset+'_SurfaceValidation.json')).write_text(json.dumps(report,indent=2))
    return {k:v for k,v in report.items() if k!='meshes'}
