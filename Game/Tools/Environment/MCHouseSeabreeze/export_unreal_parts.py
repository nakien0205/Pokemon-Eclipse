"""Export saved owner-authored house parts with individual local pivots for Unreal."""
import hashlib
import json
from pathlib import Path
import bpy
from mathutils import Matrix, Vector


def export_parts():
    source = Path(bpy.data.filepath)
    assert source.stem == 'MC_House_Seabreeze_v3'
    output = source.parent / 'unreal-export'
    output.mkdir(exist_ok=True)
    original = bpy.context.scene
    parts = sorted((obj for obj in original.objects if obj.type == 'MESH'
                    and not obj.name.startswith('Preview')
                    and not any(c.name.startswith('90_') for c in obj.users_collection)),
                   key=lambda obj: obj.name)
    assert parts
    scene = bpy.data.scenes.new('Unreal_Local_Pivot_Export')
    bpy.context.window.scene = scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = 1.0
    manifest = {'source': str(source), 'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
                'units': 'metres', 'unreal_mapping': [100, -100, 100], 'parts': [], 'materials': {}}
    for obj in parts:
        world = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
        minimum = Vector(tuple(min(v[i] for v in world) for i in range(3)))
        maximum = Vector(tuple(max(v[i] for v in world) for i in range(3)))
        center = (minimum + maximum) * .5
        mesh = obj.data.copy()
        mesh.transform(Matrix.Translation(-center) @ obj.matrix_world)
        if obj.matrix_world.determinant() < 0:
            mesh.flip_normals()
        copy = bpy.data.objects.new('Export_' + obj.name, mesh)
        # Remove the source name only inside this disposable background process.
        name = obj.name
        obj.name = 'Source_' + name
        copy.name = name
        scene.collection.objects.link(copy)
        copy.select_set(True)
        manifest['parts'].append({'name': name, 'center': list(center),
            'bounds': [list(minimum), list(maximum)],
            'triangles': sum(len(p.vertices)-2 for p in mesh.polygons),
            'materials': [m.name for m in mesh.materials],
            'collections': [c.name for c in obj.users_collection]})
        for material in mesh.materials:
            if material.name in manifest['materials']:
                continue
            textures = [node for node in material.node_tree.nodes if node.type == 'TEX_IMAGE']
            assert len(textures) == 1
            node = textures[0]
            manifest['materials'][material.name] = {'texture': node.image.name,
                'file': bpy.path.abspath(node.image.filepath),
                'interpolation': node.interpolation}
    fbx = output / 'SM_SeabreezeParts.fbx'
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={'MESH'},
        apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', bake_space_transform=True,
        axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE',
        path_mode='COPY', embed_textures=True, bake_anim=False, add_leaf_bones=False)
    manifest['fbx'] = str(fbx)
    manifest['fbx_sha256'] = hashlib.sha256(fbx.read_bytes()).hexdigest()
    (output / 'parts.json').write_text(json.dumps(manifest, indent=2)+'\n', encoding='utf-8')
    print(json.dumps({'parts': len(parts), 'triangles': sum(p['triangles'] for p in manifest['parts']),
                      'source_sha256': manifest['source_sha256'], 'output': str(output)}))


export_parts()
