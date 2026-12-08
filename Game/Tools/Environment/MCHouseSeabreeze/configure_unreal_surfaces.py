"""Keep the imported house's sixteen surface finishes crisp in Unreal."""
import json


def run():
    def call(name, args):
        return execute_tool(name, json.dumps(args))['returnValue']

    objects = 'editor_toolset.toolsets.object.ObjectTools.'
    result = []
    for texture in DATA['classes']['Texture2D']:
        assert texture['refPath'].startswith('/Game/Environment/StartTown/MC_House_Seabreeze/')
        values = {'filter': 'TF_Nearest', 'mipGenSettings': 'TMGS_NoMipmaps',
                  'compressionSettings': 'TC_EditorIcon', 'lODGroup': 'TEXTUREGROUP_Pixels2D', 'sRGB': True}
        assert call(objects+'set_properties', {'instance': texture, 'values': json.dumps(values)})
        received = json.loads(call(objects+'get_properties',
                                  {'instance': texture, 'properties': list(values)}))
        assert received == values, received
        result.append({'texture': texture, 'properties': received})
    return {'textures': result}
