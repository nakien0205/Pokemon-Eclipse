"""Author separate, thick, crowned roof tiles and hollow tapered ridge caps."""

import math
from collections import Counter
from mathutils import Vector
from mesh_surface_contacts import intersect_convex


def make_tile(builder,name,footprint,center,width,row_start,row_end,to_world,surface,group):
    """A continuous closed shell; curved across its width, with a raised exposed nose."""
    vertices=[]
    indices={}
    faces=[]
    for strip in range(4):
        x0=center-width/2+width*strip/4
        x1=center-width/2+width*(strip+1)/4
        polygon=intersect_convex(footprint,[(x0,row_start),(x1,row_start),
                                          (x1,row_end),(x0,row_end)])
        if len(polygon)<3:
            continue
        ids=[]
        for u,v in polygon:
            key=(round(u,7),round(v,7))
            if key not in indices:
                crown=.025*max(0,1-(2*(u-center)/width)**2)
                nose=.10*(1-(v-row_start)/(row_end-row_start))
                p=to_world(u,v)+Vector((0,0,.035+crown+nose))
                indices[key]=len(vertices)
                vertices.append(tuple(p))
            index=indices[key]
            if not ids or ids[-1]!=index:
                ids.append(index)
        if ids and ids[-1]==ids[0]:
            ids.pop()
        if len(set(ids))<3:
            continue
        a,b,c=[Vector(vertices[i]) for i in ids[:3]]
        if (b-a).cross(c-a).z<0:
            ids.reverse()
        faces.append(tuple(ids))
    if not faces:
        return None
    count=len(vertices)
    vertices.extend([(x,y,z-.032) for x,y,z in vertices[:count]])
    edges=Counter(tuple(sorted((a,b))) for face in faces for a,b in zip(face,face[1:]+face[:1]))
    sides=[]
    for face in faces:
        for a,b in zip(face,face[1:]+face[:1]):
            if edges[tuple(sorted((a,b)))]==1:
                sides.append((a,a+count,b+count,b))
    faces+= [tuple(i+count for i in reversed(face)) for face in faces[:]] + sides
    return builder.mesh(name,vertices,faces,surface,group,1.0)


def tile_plane(builder,label,domain,depth,width,to_world,rows,side_index=0):
    row_depth=depth/rows
    count=0
    for row in range(rows):
        v0=row*row_depth
        v1=min(depth,(row+1)*row_depth+.085)
        stagger=.22 if row%2 else 0
        for column in range(-20,21):
            u0=column*.44+stagger+.004
            u1=u0+.432
            footprint=[(u0+.025,v0),(u1-.025,v0),(u1,v0+.025),
                       (u1,v1),(u0,v1),(u0,v0+.025)]
            footprint=intersect_convex(footprint,domain)
            if len(footprint)<3:
                continue
            area=abs(sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(footprint,footprint[1:]+footprint[:1]))/2)
            if area<.00015:
                continue
            surface='clay'+str((column*3+row*2+side_index)%5)
            obj=make_tile(builder,'RoofTile_'+label+'_R%02d_C%02d'%(row+1,column+21),
                          footprint,(u0+u1)/2,.432,v0,v1,to_world,surface,'02_Tiles_'+label)
            count+=obj is not None
    return count


def ridge_cap(builder,name,start,end,index):
    start,end=Vector(start),Vector(end)
    direction=end-start
    rotation=direction.to_track_quat('Y','Z')
    vertices=[]
    segments=6
    for y,radius in [(0,.145),(direction.length,.123)]:
        for r in [radius,radius-.035]:
            for i in range(segments+1):
                angle=i*math.pi/segments
                local=Vector((r*math.cos(angle),y,r*math.sin(angle)))
                vertices.append(tuple(start+rotation@local))
    ring=segments+1
    half=2*ring
    faces=[]
    for i in range(segments):
        faces.extend([(i,i+1,half+i+1,half+i),
                      (ring+i,half+ring+i,half+ring+i+1,ring+i+1),
                      (i,ring+i,ring+i+1,i+1),
                      (half+i,half+i+1,half+ring+i+1,half+ring+i)])
    faces.extend([(0,half,half+ring,ring),
                  (segments,ring+segments,half+ring+segments,half+segments)])
    return builder.mesh(name,vertices,faces,'clay'+str(index%5),'02_RidgeCaps',1.0)


def build_roof_tiles(builder):
    a,b,r,z,h=3.94,3.0,1.92,3.24,4.67
    trapezoid=[(-a,0),(a,0),(r,b),(-r,b)]
    triangle=[(-b,0),(b,0),(0,a-r)]
    count=0
    definitions=[('Front',trapezoid,b,lambda u,v:Vector((u,-b+v,z+(h-z)*v/b)),6),
                 ('Back',trapezoid,b,lambda u,v:Vector((u,b-v,z+(h-z)*v/b)),6),
                 ('West',triangle,a-r,lambda u,v:Vector((-a+v,u,z+(h-z)*v/(a-r))),5),
                 ('East',triangle,a-r,lambda u,v:Vector((a-v,u,z+(h-z)*v/(a-r))),5),
                 ('Veranda',[(-3.57,0),(3.57,0),(3.57,1.71),(-3.57,1.71)],1.71,
                  lambda u,v:Vector((u,-4.14+v,2.69+.45*v/1.71)),3)]
    for i,(label,domain,depth,transform,rows) in enumerate(definitions):
        # A separate timber underlay closes the roof beneath the physical joints.
        top=[tuple(transform(u,v)-Vector((0,0,.05))) for u,v in domain]
        builder.slab('RoofUnderlay_'+label,top,.055,'timber','02_RoofUnderlays')
        count+=tile_plane(builder,label,domain,depth,.44,transform,rows,i)
    for label,start,end in [('SW',(-a,-b,z),(-r,0,h)),('NW',(-a,b,z),(-r,0,h)),
                            ('SE',(a,-b,z),(r,0,h)),('NE',(a,b,z),(r,0,h)),
                            ('Ridge',(-r,0,h),(r,0,h))]:
        start,end=Vector(start),Vector(end)
        length=(end-start).length
        pieces=math.ceil(length/.43)
        seat=0.0 if label=='Ridge' else .105
        for index in range(pieces):
            p0=start.lerp(end,index/pieces)+Vector((0,0,seat))
            p1=start.lerp(end,min(1,(index+1)/pieces+.005))+Vector((0,0,seat))
            ridge_cap(builder,'RoofCap_'+label+'_%02d'%(index+1),p0,p1,index)
    return count
