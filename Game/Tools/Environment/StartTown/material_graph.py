"""Small registered-tool helpers for StartTown water material graphs."""
import json


def call(name,args):
    return execute_tool(name,json.dumps(args))


def props(obj,values):
    call('editor_toolset.toolsets.object.ObjectTools.set_properties',{'instance':obj,'values':json.dumps(values)})


def node(mat,kind,label,values=None):
    n=call('editor_toolset.toolsets.material.MaterialTools.add_expression',{
        'material_or_function':mat,'expression_class':{'refPath':'/Script/Engine.MaterialExpression'+kind}})['returnValue']
    props(n,dict({'desc':label},**(values or {})))
    return n


def link(a,b,pin,output=''):
    call('editor_toolset.toolsets.material.MaterialTools.connect_expressions',{
        'from_expression':a,'from_output_name':output,'to_expression':b,'to_input_name':pin})


def scalar(mat,name,value):
    return node(mat,'ScalarParameter',name,{'parameterName':name,'group':'Water Motion','defaultValue':value})


def vector(mat,name,value):
    return node(mat,'VectorParameter',name,{'parameterName':name,'group':'Water Appearance',
        'defaultValue':dict(zip(['r','g','b','a'],list(value)+[1]))})


def constant(mat,value):
    return node(mat,'Constant',str(value),{'r':value})


def op(mat,kind,a,b=None,label=''):
    n=node(mat,kind,label or kind)
    link(a,n,'A' if b is not None else 'None')
    if b is not None:link(b,n,'B')
    return n


def output(n,prop):
    call('editor_toolset.toolsets.material.MaterialTools.connect_to_output',{
        'expression':n,'output_name':'','material_property':prop})


def finish(mat):
    call('editor_toolset.toolsets.material.MaterialTools.layout_expressions',{'material_or_function':mat})
    call('editor_toolset.toolsets.material.MaterialTools.recompile',{'material_or_function':mat})
