"""Finish the physical perimeter and planted landscape around the town."""
# Uses compose_exterior.py's helper functions.


def blocker(name,x,y,z,size):
    actor=cube(name,x,y,z,size,ROOT+'/Observatory/M_Observatory_Stone.M_Observatory_Stone','Collision')
    comp=next(c for c in components(actor) if 'StaticMeshComponent' in c['refPath'])
    props(comp,{'bVisible':False,'bHiddenInGame':True,'bRenderInMainPass':False,
        'bRenderInDepthPass':False,'bUseAsOccluder':False,'castShadow':False,'bUseDefaultCollision':False,
        'bodyInstance':{'collisionProfileName':'BlockAll','collisionEnabled':'QueryAndPhysics'}})
    return actor


def run():
    source='D:/Python/Projects/Pokemon Solarus/Game/SourceAssets/Environment/StartTown/'
    for name in ['BackdropNorth','BackdropWest','BackdropEast']:
        call('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file',{
            'folder_path':ROOT+'/'+name,'asset_name':'SM_StartTown_'+name,
            'source_file':source+'SM_StartTown_'+name+'.fbx','import_materials':True,
            'import_textures':True,'combine_meshes':True})
        add(ROOT+'/'+name+'/SM_StartTown_'+name,'ST_'+name,0,0,0,group='Terrain/Background')
    canopy=KIT+'/Trees/SM_Tropical_Canopy/SM_Tropical_Canopy'
    for row in range(3):
        for i in range(19):
            y=-4700+i*520
            if row==0 and (abs(y-2400)<480 or abs(y+2400)<480):continue
            s=105+(i*17+row*13)%45
            add(canopy,'ST_BackForest_%s_%02d'%(row,i),4430+row*450+(i%3)*80,y,250,i*71,
                (s,s,s),'Planting/Background')
    for side in [-1,1]:
        for i in range(10):
            s=110+(i*17)%38
            add(canopy,'ST_SideForest_%s_%02d'%(side,i),-80+i*450,side*(4370+(i%3)*70),250,i*61,
                (s,s,s),'Planting/Background')
        for i in range(6):
            s=3.8+(i%3)*.5
            add(KIT+'/RocksCliffs/Rock_BoulderSmall/SM_Rock_BoulderSmall',
                'ST_BeachHeadland_%s_%02d'%(side,i),-3100+i*480,side*(4100+(i%2)*80),-30,
                i*51,(s,s,s),'Coast/Headlands')
    blocker('ST_BoundaryNorth',3880,0,650,(100,8000,900))
    for side in [-1,1]:
        blocker('ST_BoundarySide_'+str(side),400,side*3800,480,(7000,90,1000))
        blocker('ST_ClosedRouteCollision_'+str(side),3610,side*2400,510,(70,540,500))
        blocker('ST_TerraceDropCollision_'+str(side),-310,side*2100,460,(40,3600,450))
    blocker('ST_ShorelineBoundary',-3080,0,170,(70,8000,460))
    # One invisible, continuous beach support excludes shader/foam surfaces from movement.
    blocker('ST_BeachGroundSupport',-1780,0,-45,(2700,8000,90))
    # Close interiors for this exterior-only milestone without changing the shared house meshes.
    for name,x,y,z,size in [('PlayerHouse',1100,-1750,545,(740,1100,570)),
                          ('RivalHouse',1100,1650,545,(670,850,570)),
                          ('Observatory',-1700,-1950,300,(960,1380,600))]:
        blocker('ST_'+name+'InteriorBoundary',x,y,z,size)
    return {'actor_count':len(find())}
