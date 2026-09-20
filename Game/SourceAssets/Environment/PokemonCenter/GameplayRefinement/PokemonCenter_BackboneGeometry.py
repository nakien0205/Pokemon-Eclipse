"""Radial and curved surface constructors for the selected Sketchfab backbone."""
import math
from pathlib import Path
import sys
import bpy

sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import PokemonCenter_Geometry as G


def collection(scene,name):
    c=bpy.data.collections.new(name)
    scene.collection.children.link(c)
    return c


def point(radius,angle,z=0):
    a=math.radians(angle)
    return (radius*math.sin(a),-radius*math.cos(a),z)


def outline(radius,count=32,offset=-5.625):
    return [point(radius,offset+j*360/count)[:2] for j in range(count)]


def radial_slab(name,radius,bottom,top,mat,c,count=32,offset=-5.625):
    return G.slab(name,outline(radius,count,offset),bottom,top,mat,c)


def radial_loft(name,profile,mat,c,count=32):
    return G.loft(name,[[point(r,-5.625+j*360/count,z) for j in range(count)]
                       for r,z in profile],mat,c)


def band(name,inner,outer,start,end,bottom,top,mat,c,steps=16):
    angles=[start+(end-start)*i/steps for i in range(steps+1)]
    poly=[point(outer,a)[:2] for a in angles]+[point(inner,a)[:2] for a in reversed(angles)]
    return G.slab(name,poly,bottom,top,mat,c)


def horizontal_ring(name,outer,inner,z,thickness,mat,c):
    # Full annular prism without duplicated end vertices.
    count=64
    vertices=[point(r,j*360/count,d) for d,r in [(z,outer),(z,inner),(z+thickness,outer),(z+thickness,inner)] for j in range(count)]
    faces=[]
    for j in range(count):
        k=(j+1)%count
        faces.extend([(j,k,count+k,count+j),(2*count+j,3*count+j,3*count+k,2*count+k),
                      (j,2*count+j,2*count+k,k),(count+j,count+k,3*count+k,3*count+j)])
    return G.mesh(name,vertices,faces,mat,c)


def facade_prism(name,shape,angle,radius,depth,mat,c):
    # Shape is tangent offset / height, rather than XY; front is radially outward.
    a=math.radians(angle)
    rings=[[(r*math.sin(a)+x*math.cos(a),-r*math.cos(a)+x*math.sin(a),z) for x,z in shape]
           for r in (radius,radius-depth)]
    return G.loft(name,rings,mat,c)


def facade_box(name,angle,radius,z,width,height,depth,mat,c):
    return G.box(name,point(radius,angle,z),(width,depth,height),mat,c,math.radians(angle))


def curved_strip(name,profile,side,y0,y1,thickness,mat,c):
    # A closed ribbon on one radial roof arm, with editable curved profile.
    rings=[[(side*r,y0,z),(side*r,y1,z),(side*r,y1,z-thickness),(side*r,y0,z-thickness)]
           for r,z in profile]
    return G.loft(name,rings,mat,c)
