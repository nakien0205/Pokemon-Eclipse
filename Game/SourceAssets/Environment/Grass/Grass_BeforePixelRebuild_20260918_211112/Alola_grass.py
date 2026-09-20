"""Create the editable Alola grass source and its isolated preview scene in Blender."""
import bpy
import math
import random
from pathlib import Path
from mathutils import Vector

ROOT = Path('D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/Grass')
assert not bpy.data.scenes.get('Alola_grass'), 'Asset scene already exists; edit it instead.'
assert not (ROOT / 'Alola_grass.blend').exists(), 'Preserve the existing asset file.'
scene = bpy.data.scenes.new('Alola_grass')
scene.unit_settings.system = 'METRIC'
scene['purpose'] = 'Original Alola tall/short grass; USUM blade forms, Gamma Emerald pixel treatment.'
scene['units'] = 'Meters. Mesh origins at soil contact. Preview instances are not export assets.'
assets = bpy.data.collections.new('Alola_grass_assets')
preview = bpy.data.collections.new('Alola_grass_preview_only')
scene.collection.children.link(assets)
scene.collection.children.link(preview)

# A small painted color map follows every blade from dark root to bright tip.
# Geometry supplies the stepped silhouette; the texture remains fully opaque.
width, height = 32, 64
palette = [(0.08, .22, .09), (.16, .34, .10), (.29, .48, .13),
           (.43, .61, .19), (.60, .72, .29), (.73, .81, .40)]
pixels = []
rng = random.Random(917)
blocks = [[rng.random() for _ in range(8)] for _ in range(16)]
for y in range(height):
    for x in range(width):
        level = min(4, int(y / height * 5))
        if 13 <= x <= 17 or blocks[y // 4][x // 4] > .86:
            level = min(5, level + 1)
        if x < 5 or x > 27:
            level = max(0, level - 1)
        pixels.extend((*palette[level], 1))
tex = bpy.data.images.new('Alola_grass_color', width=width, height=height, alpha=False)
tex.pixels.foreach_set(pixels)
tex.filepath_raw = str(ROOT / 'Alola_grass_color.png')
tex.file_format = 'PNG'
tex.save()
tex.pack()
mat = bpy.data.materials.new('Alola_grass_material')
bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
bsdf.inputs['Roughness'].default_value = .9
bsdf.inputs['Specular IOR Level'].default_value = .18
image_node = mat.node_tree.nodes.new('ShaderNodeTexImage')
image_node.image = tex
image_node.interpolation = 'Closest'
mat.node_tree.links.new(image_node.outputs['Color'], bsdf.inputs['Base Color'])
mat.diffuse_color = (.29, .48, .13, 1)


def clump(name, seed, blade_count, blade_height, spread):
    """Build folded, bent grass ribbons with a pixel-stepped outer silhouette."""
    r = random.Random(seed)
    vertices, faces, uv_faces = [], [], []
    for blade in range(blade_count):
        angle = blade * 2.399963 + r.uniform(-.22, .22)
        radial = spread * math.sqrt(r.random())
        origin = Vector((math.cos(angle) * radial, math.sin(angle) * radial, 0))
        forward = Vector((math.cos(angle), math.sin(angle), 0))
        across = Vector((-math.sin(angle), math.cos(angle), 0))
        h = blade_height * r.uniform(.72, 1.16)
        bend = h * r.uniform(.24, .53)
        half_width = h * r.uniform(.075, .115)
        bands = 10
        for step in range(bands):
            t0, t1 = step / bands, (step + 1) / bands
            # Width holds within a band, then drops in discrete pixel-sized steps.
            profile = [0.55, .85, 1, 1, .92, .78, .64, .48, .30, .12][step]
            w = half_width * profile
            ring = []
            for t in (t0, t1):
                center = origin + forward * (bend * t * t) + Vector((0, 0, h * t))
                ridge = forward * (-half_width * .28 * math.sin(math.pi * t))
                ring.extend((center - across * w, center + ridge, center + across * w))
            index = len(vertices)
            vertices.extend(tuple(v) for v in ring)
            faces.extend([(index, index+1, index+4, index+3),
                          (index+1, index+2, index+5, index+4)])
            uv_faces.extend([[(0, t0), (.5, t0), (.5, t1), (0, t1)],
                             [(.5, t0), (1, t0), (1, t1), (.5, t1)]])
    mesh = bpy.data.meshes.new(name + '_mesh')
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    uv = mesh.uv_layers.new(name='UVMap')
    for polygon, coords in zip(mesh.polygons, uv_faces):
        for loop, coord in zip(polygon.loop_indices, coords):
            uv.data[loop].uv = coord
    mesh.materials.append(mat)
    obj = bpy.data.objects.new(name, mesh)
    assets.objects.link(obj)
    obj['export_asset'] = True
    obj['material_note'] = 'Use a two-sided surface in Unreal. No alpha texture required.'
    obj['nominal_height_m'] = blade_height
    obj.asset_mark()
    return obj


tall = clump('Alola_grass', 72, 23, .58, .15)
variant = clump('Alola_grass_variant', 128, 19, .53, .14)
short = clump('Alola_grass_short', 451, 13, .18, .12)
tall.location = (-.80, -1.0, 0)
variant.location = (0, -1.0, 0)
short.location = (.80, -1.0, 0)

# Linked instances show how the clumps read together without joining the source meshes.
r = random.Random(812)
for row in range(5):
    for col in range(7):
        source = tall if (row + col) % 3 else variant
        obj = bpy.data.objects.new('Preview_grass_%02d_%02d' % (row, col), source.data)
        preview.objects.link(obj)
        obj.location = ((col-3)*.31 + r.uniform(-.045, .045), .1+row*.29, 0)
        obj.rotation_euler.z = r.uniform(0, math.tau)
        s = r.uniform(.86, 1.08)
        obj.scale = (s, s, s)
        obj['export_asset'] = False

world = bpy.data.worlds.new('Alola_grass_studio_world')
scene.world = world
world.use_nodes = True
bg = next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND')
bg.inputs['Color'].default_value = (.18, .23, .20, 1)
bg.inputs['Strength'].default_value = .6


def aim(obj, point):
    obj.rotation_euler = (Vector(point) - obj.location).to_track_quat('-Z', 'Y').to_euler()


camera_data = bpy.data.cameras.new('Alola_grass_preview_camera')
camera = bpy.data.objects.new(camera_data.name, camera_data)
preview.objects.link(camera)
camera.location = (3.5, -5.5, 4.5)
aim(camera, (0, .25, .20))
camera_data.type = 'ORTHO'
camera_data.ortho_scale = 4.1
scene.camera = camera
for name, location, energy, size in [('Key', (-3,-4,6), 550, 4), ('Fill',(3,1,4),250,3)]:
    light = bpy.data.lights.new('Alola_grass_' + name, 'AREA')
    light.energy, light.size = energy, size
    obj = bpy.data.objects.new(light.name, light)
    preview.objects.link(obj)
    obj.location = location
    aim(obj, (0,0,0))
scene.render.resolution_x, scene.render.resolution_y = 1200, 1000
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'PNG'
scene.render.filepath = str(ROOT / 'Alola_grass_preview.png')
bpy.context.window.scene = scene
for area in bpy.context.screen.areas:
    if area.type == 'VIEW_3D':
        area.spaces.active.region_3d.view_perspective = 'CAMERA'
        area.spaces.active.shading.type = 'MATERIAL'
        area.spaces.active.overlay.show_overlays = False
bpy.data.libraries.write(str(ROOT / 'Alola_grass.blend'), {scene}, path_remap='RELATIVE_ALL')
print('Created Alola_grass.blend: three independently editable source clumps plus linked preview patch.')
