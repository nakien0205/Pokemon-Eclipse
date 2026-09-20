"""Create an independent even scatter of the two existing turf-detail forms."""
import bpy
import hashlib
import json
import random
from pathlib import Path

ROOT = Path(__file__).resolve().parent
NAME = 'Ground_TurfMixed'
DIRECTORY = ROOT / NAME
SOURCES = ('Ground_TurfUpright', 'Ground_TurfRaisedPixels')


def build():
    assert not (DIRECTORY/(NAME+'.blend')).exists(), 'Preserve existing mixed source.'
    assert not bpy.data.scenes.get(NAME), 'Mixed scene is already loaded.'
    if bpy.data.is_dirty:
        assert bpy.data.filepath, 'Save the current unnamed scene first.'
        bpy.ops.wm.save_as_mainfile(filepath=bpy.data.filepath)
        assert not bpy.data.is_dirty, 'Current scene save did not complete.'
    original_hashes = {str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest()
                       for source in SOURCES for path in (ROOT/source).rglob('*') if path.is_file()}
    source_scenes = []
    for source in SOURCES:
        with bpy.data.libraries.load(str(ROOT/source/(source+'.blend')), link=False) as (available, loaded):
            loaded.scenes = [source]
        source_scenes.append(loaded.scenes[0])
    upright, raised = source_scenes
    motif_ids = sorted({obj['motif_index'] for obj in raised.objects if 'motif_index' in obj})
    shuffled = list(motif_ids)
    random.Random(919).shuffle(shuffled)
    upright_ids = set(shuffled[:(len(shuffled)+1)//2])
    raised_ids = set(motif_ids) - upright_ids
    scene = bpy.data.scenes.new(NAME)
    scene.unit_settings.system = raised.unit_settings.system
    scene['purpose'] = 'Owner-requested scattered mix of upright and raised-pixel grass tufts.'
    scene['tile_size_m'] = 4.0
    scene['upright_tufts'] = len(upright_ids)
    scene['raised_pixel_tufts'] = len(raised_ids)
    scene['scatter_seed'] = 919
    assets = bpy.data.collections.new(NAME+'_Assets')
    scene.collection.children.link(assets)
    collections = {}
    for label in ('UprightBlades', 'RaisedPixels'):
        collection = bpy.data.collections.new(NAME+'_'+label)
        assets.children.link(collection)
        collections[label] = collection
    material_copies = {}
    DIRECTORY.mkdir(exist_ok=True)

    def copy_object(source, name, collection):
        obj = source.copy()
        obj.data = source.data.copy()
        obj.name = name
        obj.data.name = name+'_Mesh'
        obj.data.materials.clear()
        for material in source.data.materials:
            # Reuse the same named palette shade within this third variant only.
            key = 'GrassShade'+material.name.split('GrassShade')[-1].split('.')[0] if 'GrassShade' in material.name else 'BaseMaterial'
            if key not in material_copies:
                mat = material.copy()
                mat.name = NAME+'_'+key
                for node in mat.node_tree.nodes:
                    if node.type == 'TEX_IMAGE' and node.image:
                        image = node.image.copy()
                        image.name = NAME+'_BaseColor'
                        image.filepath_raw = str(DIRECTORY/(NAME+'_BaseColor.png'))
                        image.save()
                        image.pack()
                        node.image = image
                material_copies[key] = mat
            obj.data.materials.append(material_copies[key])
        # copy() retained the polygon material indices; restore slot values
        # explicitly after clearing and rebuilding the independent palette.
        for target_face, source_face in zip(obj.data.polygons, source.data.polygons):
            target_face.material_index = source_face.material_index
        collection.objects.link(obj)
        return obj

    surface = next(obj for obj in raised.objects if '_Surface' in obj.name)
    copy_object(surface, NAME+'_Surface', assets)
    for obj in upright.objects:
        if obj.get('motif_index') not in upright_ids:
            continue
        index = obj['motif_index']
        blade = obj.name.split('_Blade')[-1].split('.')[0]
        copy_object(obj, f'{NAME}_Tuft{index:03d}_Blade{blade}', collections['UprightBlades'])
    for obj in raised.objects:
        if obj.get('motif_index') not in raised_ids:
            continue
        copy_object(obj, f"{NAME}_Tuft{obj['motif_index']:03d}_Raised", collections['RaisedPixels'])
    preview = bpy.data.collections.new(NAME+'_PreviewOnly')
    scene.collection.children.link(preview)
    for source in raised.objects:
        if source.type not in ('CAMERA', 'LIGHT'):
            continue
        obj = source.copy()
        obj.data = source.data.copy()
        obj.name = NAME+('_Camera' if source.type == 'CAMERA' else '_Key')
        preview.objects.link(obj)
        if source.type == 'CAMERA':
            scene.camera = obj
    scene.world = raised.world.copy()
    scene.world.name = NAME+'_World'
    scene.render.engine = raised.render.engine
    scene.view_settings.view_transform = raised.view_settings.view_transform
    scene.view_settings.look = raised.view_settings.look
    scene.view_settings.exposure = raised.view_settings.exposure
    scene.view_settings.gamma = raised.view_settings.gamma
    scene.render.resolution_x = scene.render.resolution_y = 1100
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = raised.render.image_settings.file_format
    scene.render.filepath = str(DIRECTORY/(NAME+'_Preview.png'))
    scene['expected_mesh_count'] = 1 + len(upright_ids)*3 + len(raised_ids)
    scene['editing'] = 'Separate UprightBlades and RaisedPixels collections; independent meshes and materials from the other variants.'
    bpy.context.window.scene = scene
    bpy.data.libraries.write(str(DIRECTORY/(NAME+'.blend')), {scene}, path_remap='RELATIVE_ALL')
    report = {'upright_ids': sorted(upright_ids), 'raised_ids': sorted(raised_ids),
              'seed': 919, 'expected_mesh_count': scene['expected_mesh_count'],
              'prior_variant_hashes': original_hashes}
    (DIRECTORY/(NAME+'_Build.json')).write_text(json.dumps(report, indent=2)+'\n')
    print('MIXED_TURF_SAVED', len(upright_ids), 'upright tufts;', len(raised_ids), 'raised tufts')


if __name__ == '__main__':
    build()
