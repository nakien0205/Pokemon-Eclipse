"""Build two editable turf-depth variants from the existing seeded ground motif.

Run in Blender with Alola_ground.blend loaded. The original scene and files are
read-only inputs. Output files are deliberately not overwritten by this recipe.
"""
import bpy
import bmesh
import hashlib
import json
import math
import random
from pathlib import Path
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
PIXEL = 4.0 / 256
PALETTE = [(52, 106, 39), (58, 114, 42), (66, 124, 47),
           (73, 133, 50), (83, 144, 55), (98, 156, 63), (115, 166, 72)]
MOTIF = [(0, 0, 1), (1, 1, 2), (1, 2, 4), (2, 3, 5),
         (3, 2, 4), (4, 3, 5), (4, 4, 5)]
VARIANTS = ('Ground_TurfUpright', 'Ground_TurfRaisedPixels')


def original_field():
    """Replay the existing texture recipe, retaining motif ownership per pixel."""
    rng = random.Random(107)
    field = [[3] * 256 for _ in range(256)]
    for _ in range(750):
        x, y = rng.randrange(256), rng.randrange(256)
        width, height = rng.randrange(3, 14), rng.randrange(2, 9)
        shade = rng.choice([1, 2, 2, 3, 3, 4, 4])
        for dy in range(height):
            trim = int(dy in (0, height - 1))
            for dx in range(trim, width - trim):
                field[(y + dy) % 256][(x + dx) % 256] = shade
    anchors, owner = [], {}
    for index in range(380):
        x, y = rng.randrange(256), rng.randrange(256)
        anchors.append((x, y))
        for dx, dy, shade in MOTIF:
            owner[((x + dx) % 256, (y + dy) % 256)] = (index, shade)
    return field, anchors, owner


def linear_color(rgb):
    values = [c / 255 for c in rgb]
    return tuple(c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4
                 for c in values) + (1,)


def palette_material(name, rgb):
    mat = bpy.data.materials.new(name)
    node = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    node.inputs['Base Color'].default_value = linear_color(rgb)
    node.inputs['Roughness'].default_value = 1
    node.inputs['Specular IOR Level'].default_value = .12
    mat.diffuse_color = linear_color(rgb)
    return mat


def make_mesh(name, vertices, faces, collection, materials, shades=None):
    mesh = bpy.data.meshes.new(name + '_Mesh')
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    for mat in materials:
        mesh.materials.append(mat)
    if shades:
        for polygon, shade in zip(mesh.polygons, shades):
            polygon.material_index = shade
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    uv = mesh.uv_layers.new(name='UVMap')
    for polygon in mesh.polygons:
        axis = max(range(3), key=lambda a: abs(polygon.normal[a]))
        axes = [a for a in range(3) if a != axis]
        for loop_id in polygon.loop_indices:
            co = mesh.vertices[mesh.loops[loop_id].vertex_index].co
            uv.data[loop_id].uv = (co[axes[0]], co[axes[1]])
    obj = bpy.data.objects.new(name, mesh)
    collection.objects.link(obj)
    obj['export_asset'] = True
    return obj


def add_column(vertices, faces, shades, x, y, height, shade):
    """A closed solid cell; cells remain separate editable mesh islands."""
    offset = len(vertices)
    vertices.extend([(x, y, 0), (x+PIXEL, y, 0),
                     (x+PIXEL, y+PIXEL, 0), (x, y+PIXEL, 0),
                     (x, y, height), (x+PIXEL, y, height),
                     (x+PIXEL, y+PIXEL, height), (x, y+PIXEL, height)])
    faces.extend([tuple(offset+i for i in f) for f in
                  [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4),
                   (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]])
    shades.extend([shade] * 6)


def make_blade(name, collection, materials, height, lean):
    """Extrude one stepped blade silhouette into a genuinely solid mesh."""
    width, thick = PIXEL, PIXEL * .32
    outline = [(-width/2, 0), (width/2, 0),
               (width/2, height*.40), (width/2+lean*.5, height*.40),
               (width/2+lean*.5, height*.72), (lean+width*.20, height*.72),
               (lean+width*.20, height), (lean-width*.20, height),
               (lean-width*.20, height*.72), (-width/2+lean*.5, height*.72),
               (-width/2+lean*.5, height*.40), (-width/2, height*.40)]
    count = len(outline)
    vertices = [(x, y, z) for y in (-thick/2, thick/2) for x, z in outline]
    faces = [tuple(reversed(range(count))), tuple(range(count, 2*count))]
    faces += [(i, (i+1) % count, (i+1) % count+count, i+count) for i in range(count)]
    obj = make_mesh(name, vertices, faces, collection, materials)
    for face in obj.data.polygons:
        face.material_index = 5 if face.center.z > height * .7 else 4
    obj['height_m'] = height
    obj['thickness_m'] = thick
    return obj


def studio(scene, name):
    collection = bpy.data.collections.new(name + '_PreviewOnly')
    scene.collection.children.link(collection)
    source = bpy.data.scenes['Alola_ground']
    scene.world = source.world.copy()
    scene.world.name = name + '_World'
    scene.render.engine = source.render.engine
    scene.view_settings.view_transform = source.view_settings.view_transform
    scene.view_settings.look = source.view_settings.look
    scene.view_settings.exposure = source.view_settings.exposure
    scene.view_settings.gamma = source.view_settings.gamma
    data = bpy.data.cameras.new(name + '_Camera')
    camera = bpy.data.objects.new(data.name, data)
    collection.objects.link(camera)
    camera.location = (3.2, -4.6, 4.8)
    camera.rotation_euler = (-camera.location).to_track_quat('-Z', 'Y').to_euler()
    data.type = source.camera.data.type
    data.ortho_scale = 5.65
    scene.camera = camera
    light = bpy.data.lights.new(name + '_Key', 'AREA')
    light.energy, light.size = 650, 3.0
    obj = bpy.data.objects.new(light.name, light)
    collection.objects.link(obj)
    obj.location = (-3, -4, 6)
    obj.rotation_euler = (-obj.location).to_track_quat('-Z', 'Y').to_euler()
    scene.render.resolution_x = scene.render.resolution_y = 1100
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = source.render.image_settings.file_format
    scene.render.film_transparent = False


def review_scene():
    """Save a side-by-side review snapshot, separate from standalone sources."""
    name = 'Ground_GrassDepthReview'
    assert not bpy.data.scenes.get(name)
    scene = bpy.data.scenes.new(name)
    for variant, offset in zip(VARIANTS, (-2.2, 2.2)):
        collection = bpy.data.collections.new(variant + '_ReviewCopy')
        scene.collection.children.link(collection)
        for source in bpy.data.scenes[variant].objects:
            if source.type != 'MESH':
                continue
            obj = source.copy()
            obj.data = source.data.copy()
            obj.location.x += offset
            collection.objects.link(obj)
    studio(scene, name)
    light = next(o for o in scene.objects if o.type == 'LIGHT')
    light.location = (0, -5, 8)
    light.rotation_euler = (-light.location).to_track_quat('-Z', 'Y').to_euler()
    light.data.energy, light.data.size = 1400, 4
    scene.camera.location = (0, -7, 8)
    scene.camera.rotation_euler = (-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
    scene.camera.data.ortho_scale = 9.6
    scene.render.resolution_x, scene.render.resolution_y = 1800, 1050
    scene.render.filepath = str(ROOT/(name+'.png'))
    scene['left'] = VARIANTS[0]
    scene['right'] = VARIANTS[1]
    scene['editing'] = 'Review snapshot only. Edit and export the standalone source for each variant.'
    bpy.context.window.scene = scene
    bpy.data.libraries.write(str(ROOT/(name+'.blend')), {scene}, path_remap='RELATIVE_ALL')


def build():
    assert bpy.data.filepath and Path(bpy.data.filepath).resolve() == (ROOT/'Alola_ground.blend').resolve()
    assert not bpy.data.is_dirty, 'Save owner changes before building variants.'
    for name in VARIANTS:
        assert not (ROOT/name/(name+'.blend')).exists(), 'Preserve existing variants.'
        assert not bpy.data.scenes.get(name), 'Variant already loaded.'
    field, anchors, owners = original_field()
    source_image = bpy.data.images['Alola_ground_turf_color']
    pixels = list(source_image.pixels)
    for y in range(256):
        for x in range(256):
            shade = owners.get((x, y), (None, field[y][x]))[1]
            assert all(abs(pixels[(y*256+x)*4+c] - PALETTE[shade][c]/255) < .005 for c in range(3)), 'Source texture has changed.'
    original_hashes = {p.name: hashlib.sha256(p.read_bytes()).hexdigest()
                       for p in ROOT.glob('Alola_ground*') if p.is_file()}
    for name in VARIANTS:
        directory = ROOT/name
        directory.mkdir(exist_ok=True)
        scene = bpy.data.scenes.new(name)
        scene.unit_settings.system = bpy.data.scenes['Alola_ground'].unit_settings.system
        scene['purpose'] = 'Owner-requested 3D treatment of original ground grass marks.'
        scene['tile_size_m'] = 4.0
        scene['source_motif_count'] = len(anchors)
        scene['treatment'] = 'Upright solid stepped blades' if name.endswith('Upright') else 'Raised original pixel outlines'
        collection = bpy.data.collections.new(name + '_Assets')
        scene.collection.children.link(collection)
        ground = bpy.data.objects['Alola_ground_turf'].copy()
        ground.data = ground.data.copy()
        ground.name = name + '_Surface'
        ground.location = (0, 0, 0)
        collection.objects.link(ground)
        ground.data.materials.clear()
        mat = bpy.data.materials['Alola_ground_turf_material'].copy()
        mat.name = name + '_BaseMaterial'
        image = bpy.data.images.new(name + '_BaseColor', width=256, height=256, alpha=False)
        image.pixels.foreach_set([v for row in field for shade in row for v in (*[c/255 for c in PALETTE[shade]], 1)])
        image.file_format = source_image.file_format
        image.filepath_raw = str(directory/(name+'_BaseColor.png'))
        image.save()
        image.pack()
        next(n for n in mat.node_tree.nodes if n.type == 'TEX_IMAGE').image = image
        ground.data.materials.append(mat)
        materials = [palette_material(name+'_GrassShade'+str(i), color) for i, color in enumerate(PALETTE)]
        details = bpy.data.collections.new(name + '_GrassDetails')
        collection.children.link(details)
        if name.endswith('Upright'):
            visible_motifs = {owner for owner, shade in owners.values()}
            for index, (x, y) in enumerate(anchors):
                if index not in visible_motifs:
                    continue
                for blade, (dx, dy, height, lean) in enumerate([(1, 1, .05, -.009), (2, 2, .078, .012), (4, 3, .062, .009)]):
                    obj = make_blade(f'{name}_Tuft{index+1:03d}_Blade{blade+1}', details, materials, height, lean)
                    # A margin keeps each solid blade inside the four-meter tile.
                    px, py = ((x+dx) % 256+.5)*PIXEL-2, ((y+dy) % 256+.5)*PIXEL-2
                    obj.location = (max(-1.974, min(1.974, px)), max(-1.974, min(1.974, py)), 0)
                    obj.rotation_euler.z = (-.30, .10, .48)[blade]
                    obj['motif_index'] = index+1
        else:
            heights = {1: .003, 2: .006, 4: .012, 5: .022}
            for index, (ax, ay) in enumerate(anchors):
                vertices, faces, shades = [], [], []
                for (x, y), (owner, shade) in owners.items():
                    if owner == index:
                        add_column(vertices, faces, shades, x*PIXEL-2, y*PIXEL-2, heights[shade], shade)
                if not vertices:
                    continue
                obj = make_mesh(f'{name}_Tuft{index+1:03d}', vertices, faces, details, materials, shades)
                pivot = Vector(((ax+.5)*PIXEL-2, (ay+.5)*PIXEL-2, 0))
                for vertex in obj.data.vertices:
                    vertex.co -= pivot
                obj.location = pivot
                obj['motif_index'] = index+1
                obj['editing'] = 'Each original pixel is a separate closed mesh island; use Edit Mode to reshape.'
        studio(scene, name)
        bpy.context.window.scene = scene
        for area in bpy.context.screen.areas:
            if area.type == 'VIEW_3D':
                area.spaces.active.region_3d.view_perspective = 'CAMERA'
        scene.render.filepath = str(directory/(name+'_Preview.png'))
        scene['depth_recipe'] = str(ROOT/'Ground_GrassDepthBuild.py')
        bpy.data.libraries.write(str(directory/(name+'.blend')), {scene}, path_remap='RELATIVE_ALL')
        print(name, 'saved', len(details.objects), 'independent detail meshes')
    report = {'original_hashes': original_hashes, 'motifs': len(anchors),
              'raised_pixel_cells': len(owners), 'variants': list(VARIANTS)}
    (ROOT/'Ground_GrassDepthBuild.json').write_text(json.dumps(report, indent=2)+'\n')
    review_scene()
    print('GROUND_DEPTH_BUILD_COMPLETE')


if __name__ == '__main__':
    build()
