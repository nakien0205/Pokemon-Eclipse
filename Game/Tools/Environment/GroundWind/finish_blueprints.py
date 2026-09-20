"""Assign real preview meshes to Ground wind Blueprint components and compile."""
import json
ROOT='/Game/Environment/Ground/Wind'
VARIANTS={'Ground_TurfUpright':['Surface','Upright'],'Ground_TurfRaisedPixels':['Surface','RaisedPixels'],'Ground_TurfMixed':['Surface','Upright','RaisedPixels']}

def call(tool,args):
    return execute_tool(tool,json.dumps(args))

def ref(path):
    return {'refPath':path}

def run():
    paths=[]
    results={}
    for variant,roles in VARIANTS.items():
        name='BP_'+variant+'_Wind'
        path=ROOT+'/'+variant+'/'+name
        bp=ref(path+'.'+name)
        for role in roles:
            component=ref(path+'.'+name+'_C:'+role+'_GEN_VARIABLE')
            mesh_name='SM_'+variant+'_'+role
            values={'staticMesh':ref(ROOT+'/'+variant+'/'+mesh_name+'.'+mesh_name),'bVisible':True,'bHiddenInGame':False,'mobility':'Movable','bEvaluateWorldPositionOffset':role!='Surface'}
            call('editor_toolset.toolsets.object.ObjectTools.set_properties',{'instance':component,'values':json.dumps(values)})
        call('editor_toolset.toolsets.blueprint.BlueprintTools.compile_blueprint',{'blueprint':bp,'warnings_as_errors':True})
        paths.append(path)
        results[variant]='COMPILED'
    assert call('editor_toolset.toolsets.asset.AssetTools.save_assets',{'asset_paths':paths})['returnValue']
    call('EditorToolset.EditorAppToolset.OpenEditorForAsset',{'assetPath':paths[-1]})
    return {'blueprints':results,'saved':paths}
