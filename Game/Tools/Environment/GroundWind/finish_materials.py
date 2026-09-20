"""Wire editable native material graphs and assign per-treatment instances."""
import json
ROOT='/Game/Environment/Ground/Wind'
VARIANTS={'Ground_TurfUpright':['Surface','Upright'],'Ground_TurfRaisedPixels':['Surface','RaisedPixels'],'Ground_TurfMixed':['Surface','Upright','RaisedPixels']}

def call(tool,args):
    return execute_tool(tool,json.dumps(args))

def ref(path):
    return {'refPath':path}

def asset(path):
    return ref(path+'.'+path.split('/')[-1])

def props(obj,values):
    call('editor_toolset.toolsets.object.ObjectTools.set_properties',{'instance':obj,'values':json.dumps(values)})

def add(mat,kind,x,y):
    return call('editor_toolset.toolsets.material.MaterialTools.add_expression',{'material_or_function':mat,'expression_class':ref('/Script/Engine.MaterialExpression'+kind),'x':x,'y':y})['returnValue']

def output(node,pin,prop):
    call('editor_toolset.toolsets.material.MaterialTools.connect_to_output',{'expression':node,'output_name':pin,'material_property':prop})

def connect(source,pin,target,input_name):
    call('editor_toolset.toolsets.material.MaterialTools.connect_expressions',{'from_expression':source,'from_output_name':pin,'to_expression':target,'to_input_name':input_name})

def wind_node(kind,index):
    return ref(ROOT+'/Materials/M_GroundGrassWind.M_GroundGrassWind:MaterialExpression'+kind+'_'+str(index))

def create_instance(name,parent):
    return call('editor_toolset.toolsets.material_instance.MaterialInstanceTools.create',{'folder_path':ROOT+'/Materials','asset_name':name,'parent':parent})['returnValue']

def run():
    wind=asset(ROOT+'/Materials/M_GroundGrassWind')
    output(wind_node('TextureSampleParameter2D',0),'RGB','MP_BaseColor')
    output(wind_node('ScalarParameter',0),'','MP_Roughness')
    function=wind_node('MaterialFunctionCall',0)
    connect(wind_node('ScalarParameter',1),'',function,'WindIntensity')
    connect(wind_node('ScalarParameter',2),'',function,'WindSpeed')
    connect(wind_node('VertexColor',0),'R',function,'WindWeight')
    zero=add(wind,'Constant',-1000,450)
    connect(zero,'',function,'AdditionalWPO')
    output(function,'Result','MP_WorldPositionOffset')
    spec=add(wind,'ScalarParameter',-300,-250)
    props(spec,{'parameterName':'Specular','group':'Surface','defaultValue':.12,'sliderMin':0,'sliderMax':1})
    output(spec,'','MP_Specular')
    base=call('editor_toolset.toolsets.material.MaterialTools.create_material',{'folder_path':ROOT+'/Materials','asset_name':'M_GroundSurface'})['returnValue']
    texture=add(base,'TextureSampleParameter2D',-500,0)
    props(texture,{'parameterName':'BaseTexture','group':'Surface','texture':asset(ROOT+'/Textures/T_Ground_TurfUpright_BaseColor')})
    output(texture,'RGB','MP_BaseColor')
    for name,value,prop,y in [('Roughness',1,'MP_Roughness',200),('Specular',.12,'MP_Specular',350)]:
        scalar=add(base,'ScalarParameter',-350,y)
        props(scalar,{'parameterName':name,'group':'Surface','defaultValue':value,'sliderMin':0,'sliderMax':1})
        output(scalar,'',prop)
    paths=[ROOT+'/Materials/M_GroundGrassWind',ROOT+'/Materials/M_GroundSurface']
    for mat in [wind,base]:
        call('editor_toolset.toolsets.material.MaterialTools.recompile',{'material_or_function':mat})
    instances={}
    for variant,roles in VARIANTS.items():
        for role in roles:
            name='MI_'+variant+'_'+role
            instance=create_instance(name,base if role=='Surface' else wind)
            if role=='Surface':
                call('editor_toolset.toolsets.material_instance.MaterialInstanceTools.set_texture_parameter',{'instance':instance,'name':'BaseTexture','value':asset(ROOT+'/Textures/T_'+variant+'_BaseColor')})
            else:
                for param,value in [('WindStrength',.06 if role=='Upright' else .012),('WindSpeed',.6)]:
                    call('editor_toolset.toolsets.material_instance.MaterialInstanceTools.set_scalar_parameter',{'instance':instance,'name':param,'value':value})
            path=ROOT+'/'+variant+'/SM_'+variant+'_'+role
            mesh=asset(path)
            slots=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_material_slots',{'mesh':mesh})['returnValue']
            assert len(slots)==1
            call('editor_toolset.toolsets.static_mesh.StaticMeshTools.set_material',{'mesh':mesh,'slot_name':slots[0],'material':instance})
            if role!='Surface':
                call('editor_toolset.toolsets.static_mesh.StaticMeshTools.remove_collisions',{'mesh':mesh})
                props(mesh,{'positiveBoundsExtension':{'x':3,'y':3,'z':3},'negativeBoundsExtension':{'x':3,'y':3,'z':3}})
            paths.extend([path,ROOT+'/Materials/'+name])
            instances[name]=instance
    paths.extend([ROOT+'/Textures/T_GroundWindPalette']+[ROOT+'/Textures/T_'+v+'_BaseColor' for v in VARIANTS])
    assert call('editor_toolset.toolsets.asset.AssetTools.save_assets',{'asset_paths':paths})['returnValue']
    return {'saved':paths,'instances':instances,'root_mask':'VertexColor.R','base_surface_wpo':'unconnected'}
