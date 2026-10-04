"""Wire owner-editable wave motion and pixel sea color in a material graph."""
import json


def call(name,args):
    return execute_tool(name,json.dumps(args))


def properties(node,values):
    return call('editor_toolset.toolsets.object.ObjectTools.set_properties',{'instance':node,'values':json.dumps(values)})


def connect(a,b,pin,output=''):
    return call('editor_toolset.toolsets.material.MaterialTools.connect_expressions',{
        'from_expression':a,'from_output_name':output,'to_expression':b,'to_input_name':pin})


def output(node,property_name):
    return call('editor_toolset.toolsets.material.MaterialTools.connect_to_output',{
        'expression':node,'output_name':'','material_property':property_name})


def run():
    nodes=DATA
    properties(nodes['X'],{'r':True,'g':False,'b':False,'a':False})
    for key,value in [('Frequency',.0015),('Speed',.16),('Amplitude',8),('Roughness',.58)]:
        properties(nodes[key],{'parameterName':key,'group':'Sea Appearance','defaultValue':value})
    properties(nodes['Time'],{'bIgnorePause':True})
    properties(nodes['Wave'],{'period':1})
    properties(nodes['Axis'],{'constant':{'r':0,'g':0,'b':1,'a':1}})
    properties(nodes['Texture'],{'parameterName':'PixelWater','texture':{
        'refPath':'/Game/Environment/StartTown/Sea3D/Water_Open_Water_BaseColor.Water_Open_Water_BaseColor'}})
    properties(nodes['Tint'],{'parameterName':'WaterTint','defaultValue':{'r':.65,'g':.91,'b':.86,'a':1}})
    for a,b,pin in [('Position','X','None'),('X','Spatial','A'),('Frequency','Spatial','B'),
        ('Time','Clock','A'),('Speed','Clock','B'),('Spatial','Phase','A'),('Clock','Phase','B'),
        ('Phase','Wave','None'),('Wave','Height','A'),('Amplitude','Height','B'),
        ('Height','Offset','A'),('Axis','Offset','B'),('Texture','Color','A'),('Tint','Color','B')]:
        connect(nodes[a],nodes[b],pin)
    output(nodes['Offset'],'MP_WorldPositionOffset')
    output(nodes['Color'],'MP_BaseColor')
    output(nodes['Roughness'],'MP_Roughness')
    material={'refPath':'/Game/Environment/StartTown/Sea3D/M_StartTown_AnimatedSea.M_StartTown_AnimatedSea'}
    mesh={'refPath':'/Game/Environment/StartTown/Sea3D/SM_StartTown_Sea3D.SM_StartTown_Sea3D'}
    call('editor_toolset.toolsets.material.MaterialTools.recompile',{'material_or_function':material})
    slots=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_material_slots',{'mesh':mesh})['returnValue']
    call('editor_toolset.toolsets.static_mesh.StaticMeshTools.set_material',{'mesh':mesh,'slot_name':slots[0],'material':material})
    return {'material':material,'wave_amplitude_cm':8,'nodes':len(nodes)}
