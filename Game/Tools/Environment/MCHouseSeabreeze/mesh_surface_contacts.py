"""Find positive-area coplanar face conflicts across and within source parts."""

from collections import defaultdict
from pathlib import Path
import json
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


def signed_area(points):
    return sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(points,points[1:]+points[:1]))/2


def intersect_convex(subject, clip):
    if signed_area(subject)<0:
        subject=list(reversed(subject))
    if signed_area(clip)<0:
        clip=list(reversed(clip))
    result=list(subject)
    for start,end in zip(clip,clip[1:]+clip[:1]):
        previous=result
        result=[]
        if not previous:
            break
        def side(point):
            return (end[0]-start[0])*(point[1]-start[1])-(end[1]-start[1])*(point[0]-start[0])
        for a,b in zip(previous,previous[1:]+previous[:1]):
            sa,sb=side(a),side(b)
            if sa>=-1e-9:
                result.append(a)
            if (sa<0<sb) or (sb<0<sa):
                t=sa/(sa-sb)
                result.append((a[0]+t*(b[0]-a[0]),a[1]+t*(b[1]-a[1])))
    return result


def inspect_contacts(scene):
    groups=defaultdict(list)
    world_vertices=[]
    world_faces=[]
    for obj in scene.objects:
        if obj.type!='MESH' or obj.name.startswith('Preview'):
            continue
        vertices=[obj.matrix_world@v.co for v in obj.data.vertices]
        base=len(world_vertices)
        world_vertices.extend(vertices)
        for polygon in obj.data.polygons:
            world_faces.append(tuple(base+i for i in polygon.vertices))
            points=[vertices[i] for i in polygon.vertices]
            normal=(points[1]-points[0]).cross(points[2]-points[0]).normalized()
            if normal.length<.99:
                continue
            dominant=max(range(3),key=lambda i:abs(normal[i]))
            canonical=normal.copy()
            if canonical[dominant]<0:
                canonical=-canonical
            distance=canonical.dot(points[0])
            key=tuple(round(v,4) for v in canonical)+(round(distance,4),)
            axes=[i for i in range(3) if i!=dominant]
            flat=[(p[axes[0]],p[axes[1]]) for p in points]
            groups[key].append({'object':obj.name,'face':polygon.index,'normal':normal,
                                'plane':canonical,'distance':distance,'dominant':dominant,
                                'axes':axes,'flat':flat})
    bvh=BVHTree.FromPolygons(world_vertices,world_faces,all_triangles=False)
    exposed=[]
    concealed=[]
    opposite_contacts=0
    for entries in groups.values():
        for index,a in enumerate(entries):
            for b in entries[index+1:]:
                if max(p[0] for p in a['flat'])<=min(p[0] for p in b['flat'])+1e-6 or \
                   max(p[0] for p in b['flat'])<=min(p[0] for p in a['flat'])+1e-6 or \
                   max(p[1] for p in a['flat'])<=min(p[1] for p in b['flat'])+1e-6 or \
                   max(p[1] for p in b['flat'])<=min(p[1] for p in a['flat'])+1e-6:
                    continue
                intersection=intersect_convex(a['flat'],b['flat'])
                if len(intersection)<3:
                    continue
                area=abs(signed_area(intersection))/abs(a['normal'][a['dominant']])
                if area<1e-6:
                    continue
                if a['normal'].dot(b['normal'])<0:
                    opposite_contacts+=1
                    continue
                center=[sum(p[i] for p in intersection)/len(intersection) for i in range(2)]
                point=Vector((0,0,0))
                for axis,value in zip(a['axes'],center):
                    point[axis]=value
                axis=a['dominant']
                point[axis]=(a['distance']-sum(a['plane'][i]*point[i] for i in a['axes']))/a['plane'][axis]
                hit=bvh.ray_cast(point+a['normal']*.0005,a['normal'],100)[0]
                record={'a':a['object'],'face_a':a['face'],'b':b['object'],'face_b':b['face'],
                        'area_m2':round(area,7),'centroid':[round(v,5) for v in point]}
                (exposed if hit is None else concealed).append(record)
    return {'exposed_coplanar_conflicts':exposed,'concealed_coplanar_contacts':concealed,
            'opposite_facing_internal_contacts':opposite_contacts,
            'scope':'Positive-area convex face overlap, plane tolerance 0.1mm; outward normal visibility ray.',
            'limits':'Visibility uses one centroid normal ray; other-angle visibility and general intersections need separate review.'}


if __name__=='__main__':
    report=inspect_contacts(bpy.context.scene)
    output=Path(bpy.data.filepath).parent/'surface-contact-audit.json'
    output.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'exposed':len(report['exposed_coplanar_conflicts']),
                      'concealed':len(report['concealed_coplanar_contacts']),
                      'internal_opposite':report['opposite_facing_internal_contacts'],
                      'samples':report['exposed_coplanar_conflicts'][:20]}))
