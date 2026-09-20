"""Owner-editable color regions; no extracted game textures or hidden shader art."""
import bpy


COLORS = {
    'Wall': ('e9e5cd', .90), 'WallBase': ('c9d3cb', .92),
    'Trim': ('734b30', .82), 'TrimLight': ('aa7848', .80),
    'White': ('edf7e9', .78), 'Step': ('bfdeda', .85),
    'Roof': ('d93857', .72), 'RoofLower': ('b52b49', .76),
    'RoofMid': ('e74462', .72), 'RoofUpper': ('ee5a72', .72),
    'RoofSeam': ('be304b', .80), 'Door': ('d5244d', .68),
    'DoorEdge': ('9e2443', .76), 'Glass': ('b3e4e7', .52),
    'GlassShade': ('8ebfcf', .60), 'GlassLight': ('d3f0eb', .55),
    'SignFrame': ('344651', .78), 'Sign': ('61cbd1', .56),
    'RoofCap': ('c0e8e9', .78), 'Ground': ('536f72', .96),
}


def linear(v):
    return v/12.92 if v <= .04045 else ((v+.055)/1.055)**2.4


def create():
    materials={}
    for role,(color,roughness) in COLORS.items():
        mat=bpy.data.materials.new('PC_'+role)
        rgba=tuple(linear(int(color[i:i+2],16)/255) for i in (0,2,4))+(1,)
        mat.diffuse_color=rgba
        node=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        node.inputs['Base Color'].default_value=rgba
        node.inputs['Roughness'].default_value=roughness
        if role=='Sign':
            node.inputs['Emission Color'].default_value=rgba
            node.inputs['Emission Strength'].default_value=.25
        materials[role]=mat
    return materials
