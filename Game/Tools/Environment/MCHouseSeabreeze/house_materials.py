"""Create editor-editable nearest-filtered materials from the cottage's own textures."""

from pathlib import Path
import bpy


def create_materials(texture_directory):
    materials = {}
    for path in sorted(Path(texture_directory).glob('T_Seabreeze_*.png')):
        key = path.stem.removeprefix('T_Seabreeze_')
        material = bpy.data.materials.new('M_Seabreeze_'+key)
        material.use_nodes = True
        nodes = material.node_tree.nodes
        shader = next(node for node in nodes if node.type == 'BSDF_PRINCIPLED')
        texture = nodes.new('ShaderNodeTexImage')
        texture.label = 'Original 128px pixel surface - nearest filtering'
        texture.image = bpy.data.images.load(str(path),check_existing=True)
        texture.image.colorspace_settings.name = 'sRGB'
        texture.interpolation = 'Closest'
        texture.extension = 'REPEAT'
        texture.location = (-360,80)
        shader.location = (0,80)
        material.node_tree.links.new(texture.outputs['Color'],shader.inputs['Base Color'])
        shader.inputs['Roughness'].default_value = .92
        if key == 'brass':
            shader.inputs['Metallic'].default_value = .12
        material.diffuse_color = (.7,.6,.45,1)
        material['texture_authorship'] = 'Original Solarus pixels; no extracted image data'
        texture.image.pack()
        materials[key] = material
    if len(materials) != 12:
        raise RuntimeError('Expected twelve authored pixel surfaces')
    return materials
