"""Build the original Seabreeze cottage as independently editable mesh parts."""

import math
import bpy
from mathutils import Vector


class HouseGeometry:
    def __init__(self, scene, materials):
        self.scene = scene
        self.materials = materials
        self.collections = {}

    def collection(self, name):
        if name not in self.collections:
            collection = bpy.data.collections.new(name)
            self.scene.collection.children.link(collection)
            self.collections[name] = collection
        return self.collections[name]

    def mesh(self, name, vertices, faces, surface, group, tile_metres=2.0):
        data = bpy.data.meshes.new(name + "_Mesh")
        data.from_pydata(vertices, [], faces)
        data.update()
        obj = bpy.data.objects.new(name, data)
        self.collection(group).objects.link(obj)
        data.materials.append(self.materials[surface])
        uv = data.uv_layers.new(name="UV_PixelSurface")
        for polygon in data.polygons:
            dominant = max(range(3), key=lambda axis: abs(polygon.normal[axis]))
            axes = [(1, 2), (0, 2), (0, 1)][dominant]
            for loop_index in polygon.loop_indices:
                point = data.vertices[data.loops[loop_index].vertex_index].co
                uv.data[loop_index].uv = (point[axes[0]] / tile_metres,
                                          point[axes[1]] / tile_metres)
        # Each part keeps a meaningful local origin without baking parent scale.
        center = sum((v.co for v in data.vertices), Vector()) / len(data.vertices)
        for vertex in data.vertices:
            vertex.co -= center
        obj.location = center
        obj["asset_role"] = group
        obj["source"] = "Original Solarus geometry, authored 2026-10-23"
        return obj

    def boxes(self, name, boxes, surface, group, tile_metres=2.0):
        vertices, faces = [], []
        for center, size in boxes:
            cx, cy, cz = center
            sx, sy, sz = [v / 2 for v in size]
            start = len(vertices)
            vertices.extend([(cx+x*sx, cy+y*sy, cz+z*sz)
                             for x, y, z in [(-1,-1,-1), (1,-1,-1), (1,1,-1),
                                             (-1,1,-1), (-1,-1,1), (1,-1,1),
                                             (1,1,1), (-1,1,1)]])
            faces.extend([tuple(start+i for i in face) for face in
                          [(0,3,2,1), (4,5,6,7), (0,1,5,4), (1,2,6,5),
                           (2,3,7,6), (3,0,4,7)]])
        return self.mesh(name, vertices, faces, surface, group, tile_metres)

    def box(self, name, center, size, surface, group, tile_metres=2.0):
        return self.boxes(name, [(center, size)], surface, group, tile_metres)

    def beam(self, name, start, end, width, depth, surface, group):
        start, end = Vector(start), Vector(end)
        obj = self.box(name, (0,0,0), (width, depth, (end-start).length), surface, group)
        obj.location = (start+end)/2
        obj.rotation_euler = (end-start).to_track_quat('Z', 'Y').to_euler()
        return obj

    def slab(self, name, top, thickness, surface, group, tile_metres=2.0):
        top = [Vector(p) for p in top]
        if (top[1]-top[0]).cross(top[2]-top[0]).z < 0:
            top.reverse()
        count = len(top)
        vertices = [tuple(p) for p in top] + [tuple(p-Vector((0,0,thickness))) for p in top]
        faces = [tuple(range(count)), tuple(range(2*count-1, count-1, -1))]
        faces += [(i, i+count, (i+1)%count+count, (i+1)%count) for i in range(count)]
        return self.mesh(name, vertices, faces, surface, group, tile_metres)

    def wall(self, name, side, width, height, openings):
        cuts = sorted(set([-width/2,width/2] + [x for a,b,c,d in openings for x in (a,b)]))
        heights = sorted(set([0.48,height] + [z for a,b,c,d in openings for z in (c,d)]))
        cells = []
        for a,b in zip(cuts,cuts[1:]):
            for c,d in zip(heights,heights[1:]):
                x, z = (a+b)/2, (c+d)/2
                if any(l < x < r and low < z < high for l,r,low,high in openings):
                    continue
                if side in ('Front','Back'):
                    cells.append(((x, -2.5 if side == 'Front' else 2.5, z), (b-a,.18,d-c)))
                else:
                    cells.append(((-3.4 if side == 'West' else 3.4,x,z), (.18,b-a,d-c)))
        self.boxes(name, cells, 'plaster', '01_Walls')

    def facade_point(self, side, u, outward, z):
        if side == 'Front':
            return (u,-2.5-outward,z)
        if side == 'Back':
            return (-u,2.5+outward,z)
        if side == 'West':
            return (-3.4-outward,-u,z)
        return (3.4+outward,u,z)

    def facade_box(self, name, side, u, outward, z, width, depth, height, surface, group):
        size = (width,depth,height) if side in ('Front','Back') else (depth,width,height)
        return self.box(name,self.facade_point(side,u,outward,z),size,surface,group)

    def window(self, side, label, center, width, low=1.38, high=2.42, shutters=True):
        group = '04_Window_' + label
        mid = (low+high)/2
        self.facade_box(label+'_Glass',side,center,.025,mid,width,.08,high-low,'glass',group)
        for suffix,u,z,w,h in [('Sill',center,low-.07,width+.27,.12),
                              ('Lintel',center,high+.065,width+.20,.13),
                              ('JambL',center-width/2-.045,mid,.09,high-low),
                              ('JambR',center+width/2+.045,mid,.09,high-low),
                              ('Mullion',center,mid,.055,high-low),
                              ('Crossbar',center,mid+.08,width,.045)]:
            self.facade_box(label+'_'+suffix,side,u,.12,z,w,.16,h,'ivory',group)
        if shutters:
            for sign,word in [(-1,'Left'),(1,'Right')]:
                u = center+sign*(width/2+.30)
                self.facade_box(label+'_Shutter'+word,side,u,.11,mid,.43,.10,high-low+.10,'teal',group)
                for index,dz in enumerate([-.34,0,.34]):
                    self.facade_box(label+'_Shutter'+word+'_Batten'+str(index+1),
                                    side,u,.18,mid+dz,.46,.06,.065,'teal_dark',group)

    def roof(self):
        # A low hipped roof, with five stepped courses on each independently editable slope.
        a,b,r,z,h = 3.94,3.00,1.92,3.24,4.67
        planes = {
            'Front': [(-a,-b,z),(a,-b,z),(r,0,h),(-r,0,h)],
            'Back': [(a,b,z),(-a,b,z),(-r,0,h),(r,0,h)],
            'West': [(-a,b,z),(-a,-b,z),(-r,0,h),(-r,0,h)],
            'East': [(a,-b,z),(a,b,z),(r,0,h),(r,0,h)],
        }
        for side,points in planes.items():
            p0,p1,p2,p3 = map(Vector,points)
            for row in range(5):
                t0,t1 = row/5,(row+1)/5
                corners = [p0.lerp(p3,t0),p1.lerp(p2,t0),p1.lerp(p2,t1),p0.lerp(p3,t1)]
                if (corners[2]-corners[3]).length < .00001:
                    corners.pop()
                corners = [p+Vector((0,0,.025*(row%2))) for p in corners]
                self.slab('Roof_'+side+'_Course'+str(row+1),corners,.085,'roof','02_MainRoof',1.65)
            self.beam('Roof_'+side+'_Eave',p0-Vector((0,0,.065)),p1-Vector((0,0,.065)),
                      .12,.15,'timber','02_MainRoof')
        # Four raised hip caps, plus the low continuous ridge.
        for label,start,end in [('SW',(-a,-b,z),(-r,0,h)),('NW',(-a,b,z),(-r,0,h)),
                                ('SE',(a,-b,z),(r,0,h)),('NE',(a,b,z),(r,0,h)),
                                ('Ridge',(-r,0,h),(r,0,h))]:
            self.beam('Roof_HipCap_'+label,Vector(start)+Vector((0,0,.07)),
                      Vector(end)+Vector((0,0,.07)),.17,.15,'roof_cap','02_MainRoof')
        # Veranda's own lower roof is structurally and visually independent.
        for i in range(3):
            y0,y1 = -4.14+i*.57,-4.14+(i+1)*.57
            z0,z1 = 2.69+i*.15,2.69+(i+1)*.15
            self.slab('Veranda_RoofCourse'+str(i+1),[(-3.57,y0,z0),(3.57,y0,z0),
                       (3.57,y1,z1),(-3.57,y1,z1)],.085,'roof','03_Veranda',1.65)
        self.box('Veranda_FrontFascia',(0,-4.16,2.59),(7.2,.13,.18),'ivory','03_Veranda')
        for x,label in [(-3.54,'West'),(3.54,'East')]:
            self.beam('Veranda_'+label+'Fascia',(x,-4.16,2.61),(x,-2.40,3.075),
                      .13,.16,'ivory','03_Veranda')

    def veranda(self):
        self.box('Veranda_StoneBase',(0,-3.32,.19),(6.9,1.68,.38),'stone','03_Veranda')
        self.box('Veranda_Deck',(0,-3.32,.435),(7.04,1.78,.11),'planks','03_Veranda')
        for i,(y,z) in enumerate([(-4.77,.08),(-4.52,.16),(-4.27,.24)],1):
            self.box('Entry_Step'+str(i),(-.82,y,z),(1.48,.5,z*2),'stone','05_Entry')
            self.box('Entry_Step'+str(i)+'_Tread',(-.82,y-.015,z*2+.02),
                     (1.52,.51,.04),'sandstone','05_Entry')
        for i,x in enumerate([-3.16,-1.66,.04,3.16]):
            self.box('Veranda_Post'+str(i+1),(x,-3.89,1.52),(.14,.14,2.12),'ivory','03_Veranda')
            self.box('Veranda_Post'+str(i+1)+'_Foot',(x,-3.89,.61),(.22,.22,.24),'timber','03_Veranda')
            if i in (0,3):
                endx=x+(.43 if x<0 else -.43)
                self.beam('Veranda_KneeBrace'+str(i),(x,-3.89,2.12),(endx,-3.89,2.48),
                          .10,.10,'ivory','03_Veranda')
        for label,x1,x2 in [('West',-3.16,-1.66),('East',.04,3.16)]:
            self.box('Veranda_Rail'+label+'_Cap',((x1+x2)/2,-3.89,1.18),
                     (x2-x1,.14,.10),'timber','03_Veranda')
            self.box('Veranda_Rail'+label+'_Bottom',((x1+x2)/2,-3.89,.68),
                     (x2-x1,.08,.08),'teal','03_Veranda')
            count=round((x2-x1)/.32)
            for i in range(1,count):
                self.box('Veranda_Rail'+label+'_Spindle'+str(i),
                         (x1+(x2-x1)*i/count,-3.89,.91),(.055,.065,.48),'ivory','03_Veranda')

    def entry(self):
        group='05_Entry'
        self.box('Entry_DoorLeaf',(-.82,-2.52,1.48),(1.02,.12,1.98),'teal',group)
        self.box('Entry_DoorRecess',(-.82,-2.59,1.30),(.78,.025,1.23),'teal_dark',group)
        self.box('Entry_DoorPanel',(-.82,-2.61,1.28),(.66,.025,1.08),'teal',group)
        self.box('Entry_DoorGlass',(-.82,-2.60,2.10),(.70,.025,.41),'glass',group)
        self.box('Entry_DoorGlassBar',(-.82,-2.635,2.10),(.045,.025,.41),'ivory',group)
        for x,label in [(-1.40,'West'),(-.24,'East')]:
            self.box('Entry_Jamb'+label,(x,-2.64,1.52),(.13,.17,2.12),'ivory',group)
        self.box('Entry_Lintel',(-.82,-2.64,2.62),(1.31,.17,.16),'ivory',group)
        self.box('Entry_Threshold',(-.82,-2.64,.52),(1.32,.29,.08),'timber',group)
        self.box('Entry_BrassHandle',(-.49,-2.68,1.46),(.055,.08,.17),'brass',group)

    def accents(self):
        # A small original solar plaque is architectural trim, rather than extra scene dressing.
        group='06_HouseIdentity'
        self.box('SolarPlaque_Backboard',(2.58,-2.67,.99),(.46,.08,.37),'timber',group)
        # Recessed brass sun: a shallow eight-sided disk and eight short rays.
        vertices=[]
        for y in [-2.73,-2.77]:
            vertices += [(2.58+.095*math.cos(i*math.tau/8),y,.99+.095*math.sin(i*math.tau/8))
                         for i in range(8)]
        faces=[tuple(reversed(range(8))),tuple(range(8,16))]
        faces += [(i,(i+1)%8,(i+1)%8+8,i+8) for i in range(8)]
        self.mesh('SolarPlaque_Sun',vertices,faces,'brass',group)
        for i in range(8):
            theta=i*math.tau/8
            start=(2.58+.12*math.cos(theta),-2.75,.99+.12*math.sin(theta))
            end=(2.58+.155*math.cos(theta),-2.75,.99+.155*math.sin(theta))
            self.beam('SolarPlaque_Ray'+str(i+1),start,end,.018,.025,'brass',group)

    def build(self):
        self.box('House_StoneFoundation',(0,0,.21),(7.02,5.22,.42),'stone','00_Foundation')
        self.box('House_FoundationCap',(0,0,.455),(7.12,5.32,.09),'sandstone','00_Foundation')
        self.wall('Wall_Front','Front',6.8,3.18,[(-2.95,-1.95,1.38,2.42),
                  (-1.345,-.295,.48,2.52),(.76,2.44,1.38,2.42)])
        self.wall('Wall_Back','Back',6.8,3.18,[(-.65,.65,1.5,2.4)])
        self.wall('Wall_West','West',4.82,3.18,[(-.70,.70,1.38,2.42)])
        self.wall('Wall_East','East',4.82,3.18,[(-.70,.70,1.38,2.42)])
        for side,width in [('Front',6.88),('Back',6.88),('West',4.96),('East',4.96)]:
            for z,label,height in [(.73,'Lower',.13),(2.96,'Upper',.15)]:
                # Lower front trim stops at the doorway, preserving a real portal.
                if side=='Front' and label=='Lower':
                    for suffix,center,w in [('West',-2.42,1.96),('East',1.60,3.68)]:
                        self.facade_box('WallTrim_'+side+label+suffix,side,center,.105,z,w,.10,height,'timber','01_Walls')
                else:
                    self.facade_box('WallTrim_'+side+label,side,0,.105,z,width,.10,height,'timber','01_Walls')
        for x in [-3.4,3.4]:
            for y in [-2.5,2.5]:
                label=('West' if x<0 else 'East')+('Front' if y<0 else 'Back')
                self.box('Wall_CornerPost_'+label,(x,y,1.80),(.18,.18,2.66),'timber','01_Walls')
        self.window('Front','FrontWest',-2.45,1.0,shutters=False)
        self.window('Front','FrontEast',1.60,1.68,shutters=False)
        self.window('West','West',0,1.4)
        self.window('East','East',0,1.4)
        self.window('Back','Back',0,1.3,low=1.5,high=2.4)
        self.roof()
        self.veranda()
        self.entry()
        self.accents()
        # Fresh objects have no transform parents and never inherit presentation from one another.
        return [obj for collection in self.collections.values() for obj in collection.objects]
