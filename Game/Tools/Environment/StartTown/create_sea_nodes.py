"""Create and inspect the editable sea material graph nodes."""
import json


def call(name,args):
    return execute_tool(name,json.dumps(args))


def run():
    material={'refPath':'/Game/Environment/StartTown/Sea3D/M_StartTown_AnimatedSea.M_StartTown_AnimatedSea'}
    types={'Position':'WorldPosition','X':'ComponentMask','Frequency':'ScalarParameter',
        'Spatial':'Multiply','Time':'Time','Speed':'ScalarParameter','Clock':'Multiply',
        'Phase':'Add','Wave':'Sine','Amplitude':'ScalarParameter','Height':'Multiply',
        'Axis':'Constant3Vector','Offset':'Multiply','Texture':'TextureSampleParameter2D',
        'Tint':'VectorParameter','Color':'Multiply','Roughness':'ScalarParameter'}
    result={}
    for i,(name,kind) in enumerate(types.items()):
        node=call('editor_toolset.toolsets.material.MaterialTools.add_expression',{
            'material_or_function':material,'expression_class':{'refPath':'/Script/Engine.MaterialExpression'+kind},
            'x':-1400+(i%5)*250,'y':(i//5)*220})['returnValue']
        schema=call('editor_toolset.toolsets.object.ObjectTools.list_properties',{'instance':node})['returnValue']
        result[name]={'node':node,'schema':json.loads(schema)}
    return result
