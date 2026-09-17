"""Create original seamless pixel ground textures and editable sample surfaces."""
import bpy
import math
import random
from pathlib import Path
from mathutils import Vector

ROOT = Path('D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/Ground')
assert not bpy.data.scenes.get('Alola_ground'), 'Asset scene already exists; edit it instead.'
assert not (ROOT / 'Alola_ground.blend').exists(), 'Preserve the existing asset file.'
scene = bpy.data.scenes.new('Alola_ground')
scene.unit_settings.system = 'METRIC'
scene['purpose'] = 'Original pixel turf, warm dirt, and ragged path transition for Alola overworld.'
scene['units'] = 'Meters. Separate UV-mapped surfaces. Four-meter repeat for base textures.'
assets = bpy.data.collections.new('Alola_ground_assets')
preview = bpy.data.collections.new('Alola_ground_preview_only')
scene.collection.children.link(assets)
scene.collection.children.link(preview)
N = 256
grass_colors = [(52,106,39), (58,114,42), (66,124,47), (73,133,50),
                (83,144,55), (98,156,63), (115,166,72)]
dirt_colors = [(159,116,61), (169,126,67), (181,137,75), (191,147,84),
               (201,159,95), (214,175,112), (225,191,134)]


def tile(seed, colors, grass):
    """Paint wrapped clusters and sparse motifs so repeating edges stay continuous."""
    r = random.Random(seed)
    field = [[3 for _ in range(N)] for _ in range(N)]
    for _ in range(750):
        x, y = r.randrange(N), r.randrange(N)
        w, h = r.randrange(3,14), r.randrange(2,9)
        shade = r.choice([1,2,2,3,3,4,4])
        for dy in range(h):
            trim = 1 if dy in (0,h-1) else 0
            for dx in range(trim, w-trim):
                field[(y+dy)%N][(x+dx)%N] = shade
    for _ in range(380 if grass else 105):
        x, y = r.randrange(N), r.randrange(N)
        if grass:
            motif = [(0,0,1),(1,1,2),(1,2,4),(2,3,5),(3,2,4),(4,3,5),(4,4,5)]
        else:
            motif = [(0,0,1),(1,0,1),(0,1,4),(1,1,5),(2,1,4)]
        for dx,dy,c in motif:
            field[(y+dy)%N][(x+dx)%N] = c
    return [[colors[field[y][x]] for x in range(N)] for y in range(N)]


lawn = tile(107, grass_colors, True)
dirt = tile(330, dirt_colors, False)
r = random.Random(117)
edge_jitter = [r.randint(-2,2) for _ in range(N//4)]
path = []
for y in range(N):
    row = []
    center = N*.5 + 15*math.sin(math.tau*y/N)
    half = 41 + 4*math.cos(2*math.tau*y/N)
    for x in range(N):
        distance = abs(x-center) - half - edge_jitter[y//4]
        is_grass = distance > 0
        if abs(distance) < 3 and r.random() < .25:
            is_grass = not is_grass
        color = lawn[y][x] if is_grass else dirt[y][x]
        if is_grass and 0 < distance < 3:
            color = grass_colors[1]
        row.append(color)
    path.append(row)


def material(name, colors):
    img = bpy.data.images.new(name + '_color', width=N, height=N, alpha=False)
    img.pixels.foreach_set([v for row in colors for color in row for v in (*[c/255 for c in color],1)])
    img.filepath_raw = str(ROOT / (name + '_color.png'))
    img.file_format = 'PNG'
    img.save()
    img.pack()
    mat = bpy.data.materials.new(name + '_material')
    bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    bsdf.inputs['Roughness'].default_value = 1
    bsdf.inputs['Specular IOR Level'].default_value = .12
    tex = mat.node_tree.nodes.new('ShaderNodeTexImage')
    tex.image, tex.interpolation = img, 'Closest'
    mat.node_tree.links.new(tex.outputs['Color'], bsdf.inputs['Base Color'])
    mat.diffuse_color = (*[c/255 for c in colors[N//2][N//2]], 1)
    return mat


def surface(name, mat, size, location):
    mesh = bpy.data.meshes.new(name + '_mesh')
    h = size/2
    mesh.from_pydata([(-h,-h,0),(h,-h,0),(h,h,0),(-h,h,0)], [], [(0,1,2,3)])
    uv = mesh.uv_layers.new(name='UVMap')
    for index, coord in enumerate([(0,0),(1,0),(1,1),(0,1)]):
        uv.data[index].uv = coord
    mesh.materials.append(mat)
    obj = bpy.data.objects.new(name, mesh)
    assets.objects.link(obj)
    obj.location = location
    obj['export_asset'] = True
    obj['surface_size_m'] = size
    obj.asset_mark()
    return obj


surface('Alola_ground', material('Alola_ground_path', path), 4, (0,0,0))
surface('Alola_ground_turf', material('Alola_ground_turf', lawn), 4, (-4.4,0,0))
surface('Alola_ground_dirt', material('Alola_ground_dirt', dirt), 4, (4.4,0,0))
world = bpy.data.worlds.new('Alola_ground_studio_world')
world.use_nodes = True
bg = next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND')
bg.inputs['Color'].default_value = (.16,.19,.17,1)
bg.inputs['Strength'].default_value = .7
scene.world = world
cam_data = bpy.data.cameras.new('Alola_ground_preview_camera')
cam = bpy.data.objects.new(cam_data.name, cam_data)
preview.objects.link(cam)
cam.location = (1,-9,12)
cam.rotation_euler = (Vector((0,0,0))-cam.location).to_track_quat('-Z','Y').to_euler()
cam_data.type, cam_data.ortho_scale = 'ORTHO', 14.7
scene.camera = cam
light_data = bpy.data.lights.new('Alola_ground_Key', 'AREA')
light_data.energy, light_data.size = 1800, 10
light = bpy.data.objects.new(light_data.name, light_data)
preview.objects.link(light)
light.location = (-2,-3,8)
scene.render.resolution_x, scene.render.resolution_y = 1600, 800
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'PNG'
scene.render.filepath = str(ROOT / 'Alola_ground_preview.png')
bpy.context.window.scene = scene
for area in bpy.context.screen.areas:
    if area.type == 'VIEW_3D':
        area.spaces.active.region_3d.view_perspective = 'CAMERA'
        area.spaces.active.shading.type = 'MATERIAL'
        area.spaces.active.overlay.show_overlays = False
bpy.data.libraries.write(str(ROOT / 'Alola_ground.blend'), {scene}, path_remap='RELATIVE_ALL')
print('Created Alola_ground.blend: separate turf, dirt and path samples with packed color textures.')
