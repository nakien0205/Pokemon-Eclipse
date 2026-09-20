"""Build editable stepped surface accents in the current Path Blender scene."""
import math
import random

import bpy
import bmesh
from mathutils import Vector


def palette(name, color):
    material = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    material.use_nodes = True
    shader = next(n for n in material.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    shader.inputs['Base Color'].default_value = (*color, 1)
    shader.inputs['Roughness'].default_value = 0.95
    material.diffuse_color = (*color, 1)
    return material


def build_surface_details():
    scene = bpy.context.window_manager.windows[0].scene
    surface = next(o for o in scene.objects if o.type == 'MESH' and o.name.endswith('_Surface'))
    prefix = surface.name.removesuffix('_Surface')
    seed = sum(ord(c) for c in prefix)
    rng = random.Random(seed)
    old = bpy.data.collections.get('Path_SurfaceRefinement')
    if old:
        for obj in list(old.all_objects):
            bpy.data.objects.remove(obj, do_unlink=True)
        for collection in list(old.children):
            bpy.data.collections.remove(collection)
        bpy.data.collections.remove(old)
    for obj in list(bpy.data.objects):
        if obj.name.startswith(prefix+'_') and 'DetailRole' in obj and not obj.users_scene:
            bpy.data.objects.remove(obj, do_unlink=True)
    parent = bpy.data.collections.new('Path_SurfaceRefinement')
    scene.collection.children.link(parent)
    groups = {}
    for label in ('Bumps', 'Roughness', 'Stones'):
        groups[label] = bpy.data.collections.new(prefix + '_' + label)
        parent.children.link(groups[label])

    earth = [palette('Path_DirtRelief_' + str(i), c) for i, c in enumerate([
        (0.43, 0.245, 0.087), (0.48, 0.280, 0.098),
        (0.51, 0.305, 0.116), (0.41, 0.231, 0.080)])]
    stone = [palette('Path_StoneRelief_' + str(i), c) for i, c in enumerate([
        (0.35, 0.30, 0.23), (0.45, 0.39, 0.30),
        (0.53, 0.46, 0.36), (0.26, 0.22, 0.17)])]
    minx = min(v.co.x for v in surface.data.vertices)
    maxx = max(v.co.x for v in surface.data.vertices)
    miny = min(v.co.y for v in surface.data.vertices)
    maxy = max(v.co.y for v in surface.data.vertices)
    ray_z = max(v.co.z for v in surface.data.vertices) + 2

    def ground(x, y):
        hit, point, normal, _ = surface.ray_cast(Vector((x, y, ray_z)), Vector((0, 0, -1)))
        return point.z if hit and normal.z > 0.1 else None

    occupied = []

    def site(rx, ry):
        for _ in range(1500):
            x = rng.uniform(minx + rx + 0.12, maxx - rx - 0.12)
            y = rng.uniform(miny + ry + 0.15, maxy - ry - 0.15)
            if any(((x-a)/(rx+r+0.055))**2 + ((y-b)/(ry+t+0.055))**2 < 1
                   for a, b, r, t in occupied):
                continue
            if any(ground(x + dx*(rx+0.07), y + dy*(ry+0.07)) is None
                   for dx, dy in ((0,0),(-1,-1),(-1,1),(1,-1),(1,1),(0,-1),(0,1))):
                continue
            occupied.append((x, y, rx, ry))
            return x, y
        raise RuntimeError('Cannot place surface detail safely: ' + prefix)

    def mound(label, index, rx, ry, cell, layers, rise, materials, group):
        cx, cy = site(rx, ry)
        nx, ny = math.ceil(2*rx/cell), math.ceil(2*ry/cell)
        columns = {}
        for i in range(nx):
            for j in range(ny):
                x, y = ((i+.5)-nx/2)*cell, ((j+.5)-ny/2)*cell
                angle = math.atan2(y/ry,x/rx)
                d = ((x/rx)**2 + (y/ry)**2) / (1 + .19*math.sin(angle*3+index))
                if d < 0.94 + rng.uniform(-0.13, 0.13):
                    columns[i,j] = max(1, min(layers, math.ceil(layers * max(0.05,1-d)**0.58)))
        origin = Vector((cx,cy,ground(cx,cy)))
        verts, faces, indices, cache = [], [], [], {}

        def vert(i,j,k):
            key = i,j,k
            if key not in cache:
                x, y = cx+(i-nx/2)*cell, cy+(j-ny/2)*cell
                z = ground(x,y)
                if z is None:
                    raise RuntimeError('Detail extends outside surface')
                p = surface.matrix_world @ Vector((x,y,z-0.007+k*rise))
                cache[key] = len(verts)
                verts.append(tuple(p - surface.matrix_world @ origin))
            return cache[key]

        for (i,j), h in columns.items():
            faces.append(tuple(vert(*v) for v in ((i,j,h),(i+1,j,h),(i+1,j+1,h),(i,j+1,h))))
            indices.append(rng.choices([0,1,2], [0.18,0.68,0.14])[0])
            faces.append(tuple(vert(*v) for v in ((i,j,0),(i,j+1,0),(i+1,j+1,0),(i+1,j,0))))
            indices.append(3)
            edges = [((-1,0),(i,j+1),(i,j)), ((1,0),(i+1,j),(i+1,j+1)),
                     ((0,-1),(i,j),(i+1,j)), ((0,1),(i+1,j+1),(i,j+1))]
            for (di,dj), a,b in edges:
                for k in range(columns.get((i+di,j+dj),0),h):
                    faces.append((vert(*a,k),vert(*b,k),vert(*b,k+1),vert(*a,k+1)))
                    indices.append(0 if di+dj>0 else 3)
        name = f'{prefix}_{label}_{index:02d}'
        mesh = bpy.data.meshes.new(name+'_Mesh')
        mesh.from_pydata(verts, [], faces)
        for m in materials:
            mesh.materials.append(m)
        for face, idx in zip(mesh.polygons,indices):
            face.material_index=idx if len(materials)>1 else 0
        bm=bmesh.new(); bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bm.to_mesh(mesh); bm.free()
        uv=mesh.uv_layers.new(name='UVMap')
        for p in mesh.polygons:
            for li in p.loop_indices:
                co=mesh.vertices[mesh.loops[li].vertex_index].co
                uv.data[li].uv=((co.x+cx)/4,(co.y+cy)/4)
        obj=bpy.data.objects.new(name,mesh)
        group.objects.link(obj)
        obj.location=surface.matrix_world @ origin
        obj['DetailRole']=label
        obj['PixelStep']=cell
        obj['LayerRise']=rise
        obj['PlacementSeed']=seed
        return obj

    for i in range(3):
        mound('Bump',i+1,rng.uniform(.24,.34),rng.uniform(.18,.25),.04,3,.013,
              [bpy.data.materials['Path_EarthSurface']],groups['Bumps'])
    for i in range(6):
        mound('RoughPatch',i+1,rng.uniform(.065,.10),rng.uniform(.045,.085),.022,2,.009,earth,groups['Roughness'])
    for i in range(5):
        mound('RockAccent',i+1,rng.uniform(.07,.105),rng.uniform(.05,.085),.023,4,.021,stone,groups['Stones'])
    return {'asset':prefix,'details':len(parent.all_objects),'seed':seed}
