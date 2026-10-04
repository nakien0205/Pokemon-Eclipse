"""Compose the authorized StartTown exterior using independent placed actors."""
import json

ROOT='/Game/Environment/StartTown'
KIT='/Game/Environment/HauoliOutskirts'
WORLD='/Game/Maps/Overworld/StartTown.StartTown:PersistentLevel.'


def call(name, args):
    return execute_tool(name,json.dumps(args))


def find(name=''):
    return call('editor_toolset.toolsets.scene.SceneTools.find_actors',{'name':name,'tag':'','collision_channels':[]})['returnValue']


def label(actor):
    return call('editor_toolset.toolsets.actor.ActorTools.get_label',{'actor':actor})['returnValue']


def transform(actor):
    return call('editor_toolset.toolsets.actor.ActorTools.get_actor_transform',{'actor':actor})['returnValue']


def move(actor,x,y,z,yaw=0,scale=(1,1,1),pitch=0):
    return call('editor_toolset.toolsets.actor.ActorTools.set_actor_transform',{'actor':actor,'xform':xform(x,y,z,yaw,scale,pitch)})


def xform(x,y,z,yaw=0,scale=(1,1,1),pitch=0):
    return {'location':{'x':x,'y':y,'z':z},'rotation':{'pitch':pitch,'yaw':yaw,'roll':0},
        'scale':dict(zip(['x','y','z'],scale))}


def folder(actor,path):
    call('editor_toolset.toolsets.scene.SceneTools.set_actor_folder',{'actor':actor,'folder_path':'StartTown/'+path})


def remove(actor):
    call('editor_toolset.toolsets.scene.SceneTools.remove_from_scene',{'actor':actor})


def rename(actor,name):
    call('editor_toolset.toolsets.actor.ActorTools.set_label',{'actor':actor,'label':name})


def add(asset,name,x,y,z,yaw=0,scale=(1,1,1),group='Exterior'):
    actors=find(name)
    exact=[a for a in actors if label(a)==name]
    if exact:
        actor=exact[0]
        move(actor,x,y,z,yaw,scale)
    else:
        actor=call('editor_toolset.toolsets.scene.SceneTools.add_to_scene_from_asset',{
            'asset_path':asset,'name':name,'xform':xform(x,y,z,yaw,scale),'snap_to_ground':False})['returnValue']
    folder(actor,group)
    return actor


def props(obj,values):
    return call('editor_toolset.toolsets.object.ObjectTools.set_properties',{'instance':obj,'values':json.dumps(values)})


def components(actor):
    return call('editor_toolset.toolsets.actor.ActorTools.get_components',{'actor':actor})['returnValue']


def cube(name,x,y,z,sizes,material,group='Terrain'):
    actor=add('/Engine/BasicShapes/Cube',name,x,y,z,scale=tuple(v/100 for v in sizes),group=group)
    comp=next(c for c in components(actor) if 'StaticMeshComponent' in c['refPath'])
    props(comp,{'overrideMaterials':[{'refPath':material}]})
    return actor


def run():
    changed=[]
    for actor in find():
        name=label(actor)
        if name.startswith('Ground_TurfMixed_'):
            old=transform(actor)['location']
            if old['x'] < -200:
                remove(actor)
            else:
                move(actor,old['x'],old['y'],260)
                folder(actor,'Terrain/GrassTiles')
        elif name.startswith('Step10_') and name!='Step10_RivalHouse_CompactPreview':
            remove(actor)
        elif name in ['SM_House_Proportional','ST_PlayerHouse']:
            move(actor,1050,-1700,260,90)
            rename(actor,'ST_PlayerHouse')
            folder(actor,'Buildings')
        elif name in ['Step10_RivalHouse_CompactPreview','ST_RivalHouse']:
            move(actor,1050,1650,260,90)
            rename(actor,'ST_RivalHouse')
            folder(actor,'Buildings')
        elif name in ['StartTownPlayer','PlayerStart']:
            move(actor,150,-1550,350)
        elif name=='DirectionalLight':
            move(actor,0,0,2000,yaw=-35,pitch=-48)
    stone=KIT+'/RocksCliffs/Cliff_LedgeStraight/Cliff_LedgeStraight_Stone.Cliff_LedgeStraight_Stone'
    wood=ROOT+'/Observatory/M_Observatory_Wood.M_Observatory_Wood'
    cube('ST_VillageFoundation',1800,0,60,(4400,8000,400),stone)
    for name in ['Beach','Sea3D','ShoreFoam','WetSand']:
        changed.append(add(ROOT+'/'+name+'/SM_StartTown_'+name,'ST_'+name,-400,0,0,group='Coast'))
    for name in ['Observatory','ObservatoryDome','TelescopeMount','TelescopeTube','TelescopeLens']:
        changed.append(add(ROOT+'/'+name+'/SM_StartTown_'+name,'ST_'+name,-1700,-1950,0,group='Buildings/Observatory'))
    # Thirteen 20cm rises are below the existing player's 45cm step limit.
    for i in range(13):
        top=20*(i+1)
        x=-1150+i*60
        cube('ST_StairTread_%02d'%i,x,0,top/2,(62,460,top),stone,'Stairs')
    for side in [-1,1]:
        for i in [0,4,8,12]:
            cube('ST_StairPost_%s_%s'%(side,i),-1150+i*60,side*250,20*(i+1)+50,(18,18,100),wood,'Stairs/Rails')
        rail=cube('ST_StairHandrail_'+str(side),-790,side*250,240,(790,14,14),wood,'Stairs/Rails')
        move(rail,-790,side*250,240,scale=(7.9,.14,.14),pitch=18.435)
    return {'changed':changed,'actor_count':len(find())}
