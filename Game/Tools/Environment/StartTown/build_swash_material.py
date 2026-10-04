"""Animate foam advancing and retreating along the authored beach slope."""
# Uses material_graph.py.


def run():
    mat=call('editor_toolset.toolsets.material.MaterialTools.create_material',{
        'folder_path':'/Game/Environment/StartTown/Sea3D','asset_name':'M_StartTown_Swash'})['returnValue']
    props(mat,{'bHasPixelAnimation':True,'bAlwaysEvaluateWorldPositionOffset':True,
        'maxWorldPositionOffsetDisplacement':65})
    pos=node(mat,'WorldPosition','Shore position')
    y=node(mat,'ComponentMask','Along shoreline',{'r':False,'g':True,'b':False,'a':False}); link(pos,y,'None')
    time=node(mat,'Time','Continuous surf',{'bIgnorePause':True})
    phase=op(mat,'Add',op(mat,'Divide',y,scalar(mat,'AlongShoreWavelength',2200)),
        op(mat,'Divide',time,scalar(mat,'SwashPeriod',6.5)))
    sine=node(mat,'Sine','Advance and retreat',{'period':1}); link(phase,sine,'None')
    distance=op(mat,'Multiply',sine,scalar(mat,'SwashDistance',42))
    direction=vector(mat,'BeachSlopeDirection',(1,0,.175))
    output(op(mat,'Multiply',direction,distance),'MP_WorldPositionOffset')
    output(vector(mat,'FoamColor',(.58,.82,.75)),'MP_BaseColor')
    output(scalar(mat,'Roughness',.8),'MP_Roughness')
    finish(mat)
    return {'material':mat,'compiled':True,'swash_amplitude_cm':42,'period_seconds':6.5}
