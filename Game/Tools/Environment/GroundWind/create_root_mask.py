"""Create a local-height wind mask independent of FBX vertex-color options."""
import json
ROOT='/Game/Environment/Ground/Wind'

def call(name,args):
    return execute_tool(name,json.dumps(args))['returnValue']

def run():
    material={'refPath':ROOT+'/Materials/M_GroundGrassWind.M_GroundGrassWind'}
    result={}
    for index,kind in enumerate(['PreSkinnedPosition','ComponentMask','Subtract','Divide','Saturate','Power','ScalarParameter','Max']):
        node=call('editor_toolset.toolsets.material.MaterialTools.add_expression',{'material_or_function':material,'expression_class':{'refPath':'/Script/Engine.MaterialExpression'+kind},'x':-1700+index*210,'y':650})
        result[kind]={'node':node,'properties':call('editor_toolset.toolsets.object.ObjectTools.list_properties',{'instance':node}),'inputs':call('editor_toolset.toolsets.material.MaterialTools.get_expression_input_names',{'expression':node}),'outputs':call('editor_toolset.toolsets.material.MaterialTools.get_expression_output_names',{'expression':node})}
    return result
