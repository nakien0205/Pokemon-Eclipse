"""Set discovered material/texture properties and inspect the wind function pins."""
import json
ROOT='/Game/Environment/Ground/Wind'

def call(tool,args):
    return execute_tool(tool,json.dumps(args))

def ref(path):
    return {'refPath':path}

def set_props(obj,values):
    return call('editor_toolset.toolsets.object.ObjectTools.set_properties',{'instance':obj,'values':json.dumps(values)})

def node(kind,index):
    return ref(ROOT+'/Materials/M_GroundGrassWind.M_GroundGrassWind:MaterialExpression'+kind+'_'+str(index))

def run():
    for name in ['T_GroundWindPalette','T_Ground_TurfUpright_BaseColor','T_Ground_TurfRaisedPixels_BaseColor','T_Ground_TurfMixed_BaseColor']:
        texture=ref(ROOT+'/Textures/'+name+'.'+name)
        set_props(texture,{'filter':'TF_Nearest','mipGenSettings':'TMGS_NoMipmaps','compressionSettings':'TC_EditorIcon','sRGB':True})
        if name=='T_GroundWindPalette':
            set_props(texture,{'addressX':'TA_Clamp','addressY':'TA_Clamp'})
    set_props(node('TextureSampleParameter2D',0),{'parameterName':'BaseTexture','group':'Surface','texture':ref(ROOT+'/Textures/T_GroundWindPalette.T_GroundWindPalette')})
    for index,name,value,low,high in [(0,'Roughness',1,0,1),(1,'WindStrength',.1,0,1),(2,'WindSpeed',.6,0,3)]:
        set_props(node('ScalarParameter',index),{'parameterName':name,'group':'Wind' if index else 'Surface','defaultValue':value,'sliderMin':low,'sliderMax':high})
    set_props(node('MaterialFunctionCall',0),{'materialFunction':ref('/Engine/Functions/Engine_MaterialFunctions01/WorldPositionOffset/SimpleGrassWind.SimpleGrassWind')})
    set_props(ref(ROOT+'/Materials/M_GroundGrassWind.M_GroundGrassWind'),{'maxWorldPositionOffsetDisplacement':3})
    result={}
    for kind,index in [('MaterialFunctionCall',0),('VertexColor',0),('TextureSampleParameter2D',0)]:
        obj=node(kind,index)
        result[kind]={'inputs':call('editor_toolset.toolsets.material.MaterialTools.get_expression_input_names',{'expression':obj})['returnValue'],'outputs':call('editor_toolset.toolsets.material.MaterialTools.get_expression_output_names',{'expression':obj})['returnValue']}
    return result
