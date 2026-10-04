"""Place paths, planted boundaries, closed exits, and stone terrace edges."""
# Uses compose_exterior.py's registered-tool helpers.


def run():
    foundation=find('ST_VillageFoundation')[0]
    move(foundation,1800,0,40,scale=(44,80,4))
    # The village foundation now ends below the turf, avoiding coplanar flicker.
    cliff=KIT+'/RocksCliffs/Cliff_LedgeStraight/SM_Cliff_LedgeStraight'
    for i in range(20):
        y=-3800+i*400
        if abs(y)<390:continue
        add(cliff,'ST_TerraceCliff_%02d'%i,-395,y,0,90,(2,2,2.0155),'Terrain/Cliffs')
    canopy=KIT+'/Trees/SM_Tropical_Canopy/SM_Tropical_Canopy'
    palm=KIT+'/Palms/Palm_CoconutUpright/SM_Palm_CoconutUpright'
    for side in [-1,1]:
        for i in range(10):
            x=-120+i*450
            add(canopy,'ST_SideCanopy_%s_%02d'%(side,i),x,side*(3850+(i%2)*120),255,
                i*37,(110,110,110),'Planting/Boundary')
        for i in range(5):
            y=side*(250+i*450)
            add(canopy,'ST_BackCanopy_%s_%02d'%(side,i),3880+(i%2)*100,y,255,
                i*53,(115,115,115),'Planting/Boundary')
        for i in range(3):
            y=side*(2920+i*400)
            add(canopy,'ST_BackOuterCanopy_%s_%02d'%(side,i),3880,y,255,
                i*53,(115,115,115),'Planting/Boundary')
        for i,(x,y) in enumerate([(400,3000),(2200,3150),(-180,2750)]):
            add(palm,'ST_VillagePalm_%s_%s'%(side,i),x,side*y,260,i*48,(.65,.65,.65),'Planting/Palms')
        gate=KIT+'/Fences/Fence_GateClosed/SM_Fence_GateClosed'
        add(gate,'ST_ClosedRoute_'+str(side),3610,side*2400,275,90,(1.7,1.4,1.4),'Routes')
    # A low seaward fence protects the drop, with an opening for the stairs.
    fence=KIT+'/Fences/Fence_WoodStraight/SM_Fence_WoodStraight'
    for side in [-1,1]:
        for i in range(13):
            y=side*(410+i*255)
            add(fence,'ST_TerraceFence_%s_%02d'%(side,i),-300,y,261,90 if side==1 else -90,
                (1,1,1),'Stairs/TerraceFence')
    for i,(x,y,s) in enumerate([(1100,-3100,.95),(1850,-2700,1.1),(1650,2650,1),
                                (2850,500,.8),(3000,-550,.9)]):
        add(canopy,'ST_GardenTree_%02d'%i,x,y,260,i*47,(s*100,s*100,s*100),'Planting/Gardens')
    for i,(x,y) in enumerate([(350,-2650),(650,-2850),(320,2470),(700,2550),(1500,2400)]):
        add(KIT+'/Bushes/Bush_Rounded/SM_Bush_Rounded','ST_GardenShrub_%02d'%i,x,y,270,i*67,(1,1,1),'Planting/Gardens')
    for i,(x,y) in enumerate([(150,-2340),(120,-2520),(160,2220),(190,2380)]):
        add(KIT+'/Flowers/Flower_OrchidYellow/SM_Flower_OrchidYellow','ST_Flowers_%02d'%i,x,y,270,0,(1,1,1),'Planting/Gardens')
    pp=find('ST_ExteriorLook')[0]
    props(pp,{'bUnbound':True,'priority':10,'settings':{
        'bOverride_AutoExposureMinBrightness':True,'autoExposureMinBrightness':.7,
        'bOverride_AutoExposureMaxBrightness':True,'autoExposureMaxBrightness':.7,
        'bOverride_AutoExposureBias':True,'autoExposureBias':0,
        'bOverride_BloomIntensity':True,'bloomIntensity':0,
        'bOverride_MotionBlurAmount':True,'motionBlurAmount':0}})
    folder(pp,'Lighting')
    return {'actors':len(find())}
