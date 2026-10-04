"""Author crossing swells, orbital displacement, moving detail and matching normals."""
# Uses material_graph.py. All visible controls remain in the material graph.


def run():
    mat={'refPath':'/Game/Environment/StartTown/Sea3D/M_StartTown_RollingSea.M_StartTown_RollingSea'}
    props(mat,{'bTangentSpaceNormal':False,'bHasPixelAnimation':True,
        'bAlwaysEvaluateWorldPositionOffset':True,'maxWorldPositionOffsetDisplacement':85})
    pos=node(mat,'WorldPosition','World position')
    x=node(mat,'ComponentMask','World X',{'r':True,'g':False,'b':False,'a':False}); link(pos,x,'None')
    y=node(mat,'ComponentMask','World Y',{'r':False,'g':True,'b':False,'a':False}); link(pos,y,'None')
    time=node(mat,'Time','Seconds',{'bIgnorePause':True})
    fade=op(mat,'Saturate',op(mat,'Divide',op(mat,'Subtract',scalar(mat,'ShoreX',-3150),x),scalar(mat,'ShallowFadeDistance',900)))
    heights=[]; slopes_x=[]; slopes_y=[]; drifts=[]
    for name,dx,dy,wavelength,period,amplitude in [('Swell',1,.12,1000,6.5,38),('Crosswave',.72,-.69,620,4.3,19)]:
        fx=op(mat,'Divide',constant(mat,dx),scalar(mat,name+'Wavelength',wavelength))
        fy=op(mat,'Multiply',fx,constant(mat,dy/dx))
        spatial=op(mat,'Add',op(mat,'Multiply',x,fx),op(mat,'Multiply',y,fy))
        phase=op(mat,'Subtract',spatial,op(mat,'Divide',time,scalar(mat,name+'Period',period)))
        sine=node(mat,'Sine',name+' crest',{'period':1}); link(phase,sine,'None')
        cosine=node(mat,'Cosine',name+' slope',{'period':1}); link(phase,cosine,'None')
        amp=scalar(mat,name+'Amplitude',amplitude)
        heights.append(op(mat,'Multiply',sine,amp))
        slope=op(mat,'Multiply',op(mat,'Multiply',cosine,amp),constant(mat,-6.2831853))
        slopes_x.append(op(mat,'Multiply',slope,fx)); slopes_y.append(op(mat,'Multiply',slope,fy))
        drifts.append(op(mat,'Multiply',cosine,scalar(mat,name+'Orbit',amplitude*.3)))
    height=op(mat,'Multiply',op(mat,'Add',heights[0],heights[1]),fade)
    drift=op(mat,'Multiply',op(mat,'Add',drifts[0],drifts[1]),fade)
    xy=op(mat,'AppendVector',drift,constant(mat,0))
    output(op(mat,'AppendVector',xy,height),'MP_WorldPositionOffset')
    nx=op(mat,'Multiply',op(mat,'Add',slopes_x[0],slopes_x[1]),fade)
    ny=op(mat,'Multiply',op(mat,'Add',slopes_y[0],slopes_y[1]),fade)
    normal=op(mat,'Normalize',op(mat,'AppendVector',op(mat,'AppendVector',nx,ny),constant(mat,1)))
    output(normal,'MP_Normal')
    panner=node(mat,'Panner','Surface drift',{'speedX':.012,'speedY':-.007,'bFractionalPart':True})
    link(time,panner,'Time')
    tex=node(mat,'TextureSampleParameter2D','Pixel water texture',{'parameterName':'PixelWater',
        'texture':{'refPath':'/Game/Environment/StartTown/Sea3D/Water_Open_Water_BaseColor.Water_Open_Water_BaseColor'}})
    link(panner,tex,'UVs')
    tinted=op(mat,'Multiply',tex,vector(mat,'WaterTint',(.55,.82,.87)))
    crest=op(mat,'Saturate',op(mat,'Add',op(mat,'Multiply',height,constant(mat,.012)),constant(mat,.15)))
    crestcolor=vector(mat,'CrestTint',(.10,.48,.48))
    lerp=node(mat,'LinearInterpolate','Brighter moving crests'); link(tinted,lerp,'A'); link(crestcolor,lerp,'B'); link(crest,lerp,'Alpha')
    output(lerp,'MP_BaseColor'); output(scalar(mat,'Roughness',.38),'MP_Roughness')
    output(scalar(mat,'Specular',.32),'MP_Specular')
    finish(mat)
    mesh={'refPath':'/Game/Environment/StartTown/Sea3D/SM_StartTown_Sea3D.SM_StartTown_Sea3D'}
    slots=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_material_slots',{'mesh':mesh})['returnValue']
    call('editor_toolset.toolsets.static_mesh.StaticMeshTools.set_material',{'mesh':mesh,'slot_name':slots[0],'material':mat})
    return {'material':mat,'amplitudes_cm':[38,19],'periods_seconds':[6.5,4.3],'compiled':True}
