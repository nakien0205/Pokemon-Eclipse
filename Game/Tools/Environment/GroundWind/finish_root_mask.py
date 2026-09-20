"""Pin each tile's roots using mesh-local height; retain editable wind controls."""
import json
ROOT='/Game/Environment/Ground/Wind'

def call(name,args):
    return execute_tool(name,json.dumps(args))['returnValue']

def node(kind,index=0):
    return {'refPath':ROOT+'/Materials/M_GroundGrassWind.M_GroundGrassWind:MaterialExpression'+kind+'_'+str(index)}

def props(obj,values):
    call('editor_toolset.toolsets.object.ObjectTools.set_properties',{'instance':obj,'values':json.dumps(values)})

def connect(source,target,pin):
    call('editor_toolset.toolsets.material.MaterialTools.connect_expressions',{'from_expression':source,'from_output_name':'','to_expression':target,'to_input_name':pin})

def run():
    props(node('ComponentMask'),{'r':False,'g':False,'b':True,'a':False,'desc':'Local height above the tile; unaffected by actor placement.'})
    props(node('Subtract'),{'constB':.001,'desc':'Pin root vertices despite FBX coordinate rounding (0.001 cm tolerance).'})
    props(node('Power'),{'constExponent':1.5})
    props(node('ScalarParameter',4),{'parameterName':'WindHeightCm','group':'Wind Mask','defaultValue':7.8,'sliderMin':.1,'sliderMax':20,'desc':'Grass height in mesh-local centimeters; internally limited to at least 0.1 cm.'})
    props(node('Max'),{'constB':.1,'desc':'Prevent zero or negative mask height.'})
    connect(node('PreSkinnedPosition'),node('ComponentMask'),'None')
    connect(node('ComponentMask'),node('Subtract'),'A')
    connect(node('Subtract'),node('Divide'),'A')
    connect(node('ScalarParameter',4),node('Max'),'A')
    connect(node('Max'),node('Divide'),'B')
    connect(node('Divide'),node('Saturate'),'None')
    connect(node('Saturate'),node('Power'),'Base')
    connect(node('Power'),node('MaterialFunctionCall'),'WindWeight')
    material={'refPath':ROOT+'/Materials/M_GroundGrassWind.M_GroundGrassWind'}
    expressions=call('editor_toolset.toolsets.material.MaterialTools.get_expressions',{'material_or_function':material})
    if node('VertexColor') in expressions:
        execute_tool('editor_toolset.toolsets.material.MaterialTools.delete_expression',json.dumps({'material_or_function':material,'expression':node('VertexColor')}))
    call('editor_toolset.toolsets.material.MaterialTools.recompile',{'material_or_function':material})
    paths=[ROOT+'/Materials/M_GroundGrassWind']
    for variant,roles in {'Ground_TurfUpright':['Upright'],'Ground_TurfRaisedPixels':['RaisedPixels'],'Ground_TurfMixed':['Upright','RaisedPixels']}.items():
        for role in roles:
            name='MI_'+variant+'_'+role
            path=ROOT+'/Materials/'+name
            instance={'refPath':path+'.'+name}
            call('editor_toolset.toolsets.material_instance.MaterialInstanceTools.set_scalar_parameter',{'instance':instance,'name':'WindHeightCm','value':7.8 if role=='Upright' else 2.2})
            paths.append(path)
    assert call('editor_toolset.toolsets.asset.AssetTools.save_assets',{'asset_paths':paths})
    return {'saved':paths,'root_mask':'pow(saturate((PreSkinnedLocalPosition.Z - 0.001) / max(WindHeightCm, 0.1)), 1.5)','material_compile':'PASS'}
