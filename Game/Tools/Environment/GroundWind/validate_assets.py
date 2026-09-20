"""Read back Ground wind asset assignments, parameters, masks and saved state."""
import json
ROOT='/Game/Environment/Ground/Wind'
VARIANTS={'Ground_TurfUpright':{'Surface':2,'Upright':50028},'Ground_TurfRaisedPixels':{'Surface':2,'RaisedPixels':31380},'Ground_TurfMixed':{'Surface':2,'Upright':25080,'RaisedPixels':15684}}

def call(name,args):
    return execute_tool(name,json.dumps(args)).get('returnValue')

def asset(path):
    return {'refPath':path+'.'+path.split('/')[-1]}

def props(obj,names):
    return json.loads(call('editor_toolset.toolsets.object.ObjectTools.get_properties',{'instance':obj,'properties':names}))

def run():
    result={'variants':{},'materials':{},'saved_assets':[],'scope':'Non-PIE asset validation only'}
    paths=[]
    for variant,roles in VARIANTS.items():
        bp_path=ROOT+'/'+variant+'/BP_'+variant+'_Wind'
        bp=asset(bp_path)
        call('editor_toolset.toolsets.blueprint.BlueprintTools.compile_blueprint',{'blueprint':bp,'warnings_as_errors':True})
        paths.append(bp_path)
        info={'blueprint_compile':'PASS','components':{}}
        for role,expected_triangles in roles.items():
            path=ROOT+'/'+variant+'/SM_'+variant+'_'+role
            mesh=asset(path)
            material_path=ROOT+'/Materials/MI_'+variant+'_'+role
            component={'refPath':bp['refPath']+'_C:'+role+'_GEN_VARIABLE'}
            values=props(component,['staticMesh','bVisible','bHiddenInGame','bEvaluateWorldPositionOffset'])
            assert values['staticMesh']==mesh and values['bVisible'] and not values['bHiddenInGame']
            assert values['bEvaluateWorldPositionOffset']==(role!='Surface')
            mesh_props=props(mesh,['staticMaterials','positiveBoundsExtension','negativeBoundsExtension'])
            assert len(mesh_props['staticMaterials'])==1
            assert mesh_props['staticMaterials'][0]['materialInterface']==asset(material_path)
            triangles=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_triangle_count',{'mesh':mesh})
            assert triangles==expected_triangles
            values['triangles']=triangles
            values['bounds']=call('editor_toolset.toolsets.static_mesh.StaticMeshTools.get_bounds',{'mesh':mesh})
            if role!='Surface':
                expected={'WindStrength':.06 if role=='Upright' else .012,'WindSpeed':.6,'WindHeightCm':7.8 if role=='Upright' else 2.2}
                values['parameters']={}
                for name,default in expected.items():
                    value=call('editor_toolset.toolsets.material_instance.MaterialInstanceTools.get_scalar_parameter',{'instance':asset(material_path),'name':name})
                    assert abs(value-default)<1e-5
                    values['parameters'][name]=value
                assert mesh_props['positiveBoundsExtension']=={'x':3,'y':3,'z':3}
                assert mesh_props['negativeBoundsExtension']=={'x':3,'y':3,'z':3}
            info['components'][role]=values
            paths.extend([path,material_path])
        result['variants'][variant]=info
    for name in ['M_GroundGrassWind','M_GroundSurface']:
        path=ROOT+'/Materials/'+name
        mat=asset(path)
        call('editor_toolset.toolsets.material.MaterialTools.recompile',{'material_or_function':mat})
        source=call('editor_toolset.toolsets.material.MaterialTools.get_property_input',{'material':mat,'material_property':'MP_WorldPositionOffset'})
        if name=='M_GroundGrassWind':
            function={'refPath':mat['refPath']+':MaterialExpressionMaterialFunctionCall_0'}
            assert source['expression']==function
            inputs=call('editor_toolset.toolsets.material.MaterialTools.get_expression_inputs',{'material_or_function':mat,'expression':function})
            mask=next(i for i in inputs if i['input_name']=='WindWeight')
            assert mask['expression']['refPath'].endswith(':MaterialExpressionPower_0')
            result['root_mask_inputs']=inputs
            result['maximum_displacement_cm']=props(mat,['maxWorldPositionOffsetDisplacement'])['maxWorldPositionOffsetDisplacement']
            assert result['maximum_displacement_cm']==3
        else:
            assert source['expression'] in (None,'None','',{'refPath':'None'})
        result['materials'][name]={'compile':'PASS','world_position_offset':source}
        paths.append(path)
    paths.extend([ROOT+'/Textures/T_GroundWindPalette']+[ROOT+'/Textures/T_'+variant+'_BaseColor' for variant in VARIANTS])
    assert call('editor_toolset.toolsets.asset.AssetTools.save_assets',{'asset_paths':paths})
    for path in paths:
        assert not call('editor_toolset.toolsets.asset.AssetTools.is_dirty',{'asset_path':path})
    result['saved_assets']=paths
    result['status']='PASS'
    return result
