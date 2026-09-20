"""Small mesh constructors for the independently editable Center exterior."""
import math
import bpy
import bmesh
from mathutils import Vector


def mesh(name, vertices, faces, material, collection):
    data = bpy.data.meshes.new(name + '_Mesh')
    data.from_pydata(vertices, [], faces)
    data.update()
    bm = bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(data)
    bm.free()
    obj = bpy.data.objects.new(name, data)
    collection.objects.link(obj)
    if material:
        data.materials.append(material)
    # Object-local pivots, unit scales, and separate face islands for future paint.
    center = sum((v.co for v in data.vertices), Vector()) / len(data.vertices)
    for v in data.vertices:
        v.co -= center
    obj.location = center
    uv = data.uv_layers.new(name='SurfaceUV')
    columns=math.ceil(math.sqrt(len(data.polygons)))
    for face in data.polygons:
        axis = max(range(3), key=lambda i: abs(face.normal[i]))
        axes = [i for i in range(3) if i != axis]
        coords = [data.vertices[data.loops[j].vertex_index].co for j in face.loop_indices]
        lo = [min(v[a] for v in coords) for a in axes]
        span = [max(v[a] for v in coords)-lo[k] for k, a in enumerate(axes)]
        for j, v in zip(face.loop_indices, coords):
            cell=(face.index%columns,face.index//columns)
            uv.data[j].uv = [(cell[k]+.06+.88*(v[a]-lo[k])/max(span[k],1e-6))/columns
                             for k,a in enumerate(axes)]
    obj['Role'] = name.removeprefix('PC_')
    return obj


def box(name, center, size, material, collection, angle=0):
    x, y, z = center
    w, d, h = (v/2 for v in size)
    c, s = math.cos(angle), math.sin(angle)
    vertices = [(x+c*a-s*b, y+s*a+c*b, z+t)
                for a,b,t in [(-w,-d,-h),(w,-d,-h),(w,d,-h),(-w,d,-h),
                              (-w,-d,h),(w,-d,h),(w,d,h),(-w,d,h)]]
    return mesh(name, vertices, [(0,3,2,1),(4,5,6,7),(0,1,5,4),
                                (1,2,6,5),(2,3,7,6),(3,0,4,7)], material, collection)


def rounded(width, depth, radius, subdivisions=6):
    points = []
    for x,y,angle in [(width/2-radius,depth/2-radius,0),
                      (-width/2+radius,depth/2-radius,90),
                      (-width/2+radius,-depth/2+radius,180),
                      (width/2-radius,-depth/2+radius,270)]:
        for j in range(subdivisions+1):
            t = math.radians(angle+90*j/subdivisions)
            points.append((x+radius*math.cos(t), y+radius*math.sin(t)))
    return points


def loft(name, rings, material, collection):
    n = len(rings[0])
    faces = [tuple(reversed(range(n)))]
    for level in range(len(rings)-1):
        for j in range(n):
            a,b = level*n+j, level*n+(j+1)%n
            faces.append((a,b,b+n,a+n))
    faces.append(tuple(range((len(rings)-1)*n,len(rings)*n)))
    return mesh(name, [p for ring in rings for p in ring], faces, material, collection)


def slab(name, outline, bottom, top, material, collection):
    return loft(name, [[(x,y,z) for x,y in outline] for z in (bottom,top)],material,collection)


def front_prism(name, outline, front, back, material, collection):
    return loft(name, [[(x,y,z) for x,z in outline] for y in (front,back)],material,collection)


def front_ring(name, x, z, outer, inner, y, thickness, material, collection, count=40):
    vertices = [(x+r*math.cos(2*math.pi*j/count), d,
                 z+r*math.sin(2*math.pi*j/count))
                for d,r in [(y,outer),(y,inner),(y+thickness,outer),(y+thickness,inner)]
                for j in range(count)]
    faces=[]
    for j in range(count):
        k=(j+1)%count
        faces.extend([(j,k,count+k,count+j),(2*count+j,3*count+j,3*count+k,2*count+k),
                      (j,2*count+j,2*count+k,k),(count+j,count+k,3*count+k,3*count+j)])
    return mesh(name,vertices,faces,material,collection)


def front_disk(name,x,z,radius,y,thickness,material,collection):
    outline=[(x+radius*math.cos(2*math.pi*j/40),z+radius*math.sin(2*math.pi*j/40)) for j in range(40)]
    return front_prism(name,outline,y,y+thickness,material,collection)


def beam(name, start, end, width, material, collection):
    direction=Vector(end)-Vector(start)
    obj=box(name,(0,0,0),(width,width,direction.length),material,collection)
    rotation=direction.to_track_quat('Z','Y').to_matrix()
    for v in obj.data.vertices:
        v.co=rotation@v.co
    obj.location=(Vector(start)+Vector(end))/2
    return obj
