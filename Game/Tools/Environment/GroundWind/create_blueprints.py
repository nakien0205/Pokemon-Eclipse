"""Create previewable tile assemblies with independently editable components."""
import json
ROOT='/Game/Environment/Ground/Wind'
VARIANTS={'Ground_TurfUpright':['Surface','Upright'],'Ground_TurfRaisedPixels':['Surface','RaisedPixels'],'Ground_TurfMixed':['Surface','Upright','RaisedPixels']}

def call(tool,args):
    return execute_tool(tool,json.dumps(args))

def run():
    skill=call('ToolsetRegistry.AgentSkillToolset.GetSkills',{'skillPaths':['/EditorToolset/Python/editor_toolset/skills/blueprint_basics_PY.BlueprintBasicsSkill']})['returnValue']
    result={'skill':skill,'blueprints':{}}
    for variant,roles in VARIANTS.items():
        bp=call('editor_toolset.toolsets.blueprint.BlueprintTools.create',{'folder_path':ROOT+'/'+variant,'asset_name':'BP_'+variant+'_Wind','asset_type':{'refPath':'/Script/Engine.Actor'}})['returnValue']
        components={}
        for role in roles:
            component=call('editor_toolset.toolsets.actor.ActorTools.add_component',{'owner':bp,'component_type':{'refPath':'/Script/Engine.StaticMeshComponent'},'name':role})['returnValue']
            components[role]=component
        result['blueprints'][variant]={'blueprint':bp,'components':components}
    component=result['blueprints']['Ground_TurfMixed']['components']['Upright']
    result['component_properties']=call('editor_toolset.toolsets.object.ObjectTools.list_properties',{'instance':component})['returnValue']
    return result
