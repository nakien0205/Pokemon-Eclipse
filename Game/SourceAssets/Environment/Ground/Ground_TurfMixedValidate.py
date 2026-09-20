"""Validate/export/render the mixed source without rewriting earlier variants."""
import bpy
import hashlib
import json
import runpy
from pathlib import Path

ROOT = Path(__file__).resolve().parent
NAME = 'Ground_TurfMixed'
DIRECTORY = ROOT/NAME


def main():
    helpers = runpy.run_path(str(ROOT/'Ground_GrassDepthValidate.py'), run_name='depth_validation')
    manifest = json.loads((DIRECTORY/(NAME+'_Build.json')).read_text())
    bpy.ops.wm.open_mainfile(filepath=str(DIRECTORY/(NAME+'.blend')))
    assert bpy.context.scene.name == NAME
    assert all(image.packed_file for image in bpy.data.images if image.type == 'IMAGE')
    objects, expected, triangles = helpers['check_source'](NAME, manifest['expected_mesh_count'])
    upright = [obj for obj in objects if '_Blade' in obj.name]
    raised = [obj for obj in objects if obj.name.endswith('_Raised')]
    upright_ids = {obj['motif_index'] for obj in upright}
    raised_ids = {obj['motif_index'] for obj in raised}
    assert upright_ids == set(manifest['upright_ids'])
    assert raised_ids == set(manifest['raised_ids'])
    assert upright_ids.isdisjoint(raised_ids)
    assert len(upright_ids | raised_ids) == 379
    assert len(upright) == len(upright_ids)*3
    result = {'reopen': 'PASS', 'geometry_uv_scale_independence_bounds': 'PASS',
              'exclusive_scatter_coverage': 'PASS', 'mesh_count': len(objects),
              'upright_tufts': len(upright_ids), 'upright_blades': len(upright),
              'raised_tufts': len(raised), 'triangles': triangles}
    result['fbx_reimport'] = helpers['export_and_roundtrip'](NAME, objects, expected)
    helpers['previews'](NAME)
    assert all(hashlib.sha256((ROOT/path).read_bytes()).hexdigest() == digest
               for path, digest in manifest['prior_variant_hashes'].items())
    result['prior_variant_files_unchanged'] = True
    (DIRECTORY/(NAME+'_Validation.json')).write_text(json.dumps(result, indent=2)+'\n')
    print('MIXED_TURF_VALIDATION_PASS', json.dumps(result), flush=True)


if __name__ == '__main__':
    main()
