"""Export owner-approved combined Unreal copies; preserve editable source parts."""
import bpy
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent
OUT = ROOT/'Wind'
VARIANTS = ('Ground_TurfUpright', 'Ground_TurfRaisedPixels', 'Ground_TurfMixed')
COLORS = [(52,106,39), (58,114,42), (66,124,47), (73,133,50),
          (83,144,55), (98,156,63), (115,166,72)]


def merge_export(objects, name, height):
    vertices, faces, shades = [], [], []
    for obj in objects:
        start = len(vertices)
        vertices.extend([tuple(obj.matrix_world @ vertex.co) for vertex in obj.data.vertices])
        for face in obj.data.polygons:
            faces.append(tuple(start+i for i in face.vertices))
            material = obj.data.materials[face.material_index]
            shades.append(int(material.name.split('GrassShade')[-1].split('.')[0]))
    mesh = bpy.data.meshes.new(name+'_Mesh')
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    uv = mesh.uv_layers.new(name='UVMap')
    colors = mesh.color_attributes.new(name='WindWeight', type='FLOAT_COLOR', domain='CORNER')
    zero_count = 0
    for face, shade in zip(mesh.polygons, shades):
        for loop in face.loop_indices:
            uv.data[loop].uv = ((shade+.5)/7, .5)
            z = mesh.vertices[mesh.loops[loop].vertex_index].co.z
            weight = max(0, min(1, z/height))**1.5
            colors.data[loop].color = (weight, weight, weight, 1)
            if z == 0:
                assert weight == 0
                zero_count += 1
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    mat = bpy.data.materials.new(name+'_Palette')
    mesh.materials.append(mat)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    path = OUT/(name+'.fbx')
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, bake_anim=False, colors_type='LINEAR')
    mesh.calc_loop_triangles()
    return {'file': str(path), 'source_parts':len(objects), 'vertices':len(vertices),
            'triangles':len(mesh.loop_triangles), 'root_corner_count':zero_count,
            'max_weight':max(c.color[0] for c in colors.data)}


def main():
    OUT.mkdir(exist_ok=True)
    manifest = {'variants':{}, 'original_sha256':{}, 'merge_exception':'Owner approved combining only Unreal grass copies per treatment on 2026-09-19.'}
    for variant in VARIANTS:
        source = ROOT/variant/(variant+'.blend')
        manifest['original_sha256'][str(source)] = hashlib.sha256(source.read_bytes()).hexdigest()
        bpy.ops.wm.open_mainfile(filepath=str(source))
        objects = [obj for obj in bpy.context.scene.objects if obj.type == 'MESH']
        surface = next(obj for obj in objects if obj.name.endswith('_Surface'))
        bpy.ops.object.select_all(action='DESELECT')
        surface.select_set(True)
        bpy.context.view_layer.objects.active = surface
        surface_path = OUT/('SM_'+variant+'_Surface.fbx')
        bpy.ops.export_scene.fbx(filepath=str(surface_path), use_selection=True, bake_anim=False)
        info = {'surface':str(surface_path), 'base_texture':str(ROOT/variant/(variant+'_BaseColor.png'))}
        for role, height in [('Upright', .078), ('RaisedPixels', .022)]:
            chosen = [obj for obj in objects if obj != surface and (('_Blade' in obj.name) == (role=='Upright'))]
            if chosen:
                info[role] = merge_export(chosen, 'SM_'+variant+'_'+role, height)
        manifest['variants'][variant] = info
    image = bpy.data.images.new('Ground_WindPalette', width=7, height=1, alpha=False)
    image.pixels.foreach_set([v for color in COLORS for v in (*[c/255 for c in color], 1)])
    image.filepath_raw = str(OUT/'Ground_WindPalette.png')
    image.file_format = 'PNG'
    image.save()
    assert all(hashlib.sha256(Path(path).read_bytes()).hexdigest() == digest for path,digest in manifest['original_sha256'].items())
    (OUT/'Ground_WindExport.json').write_text(json.dumps(manifest, indent=2)+'\n')
    print('GROUND_WIND_EXPORT_PASS', flush=True)


if __name__ == '__main__':
    main()
