"""Test asset input preparation without regenerating real WebAssets.h."""
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

spec = importlib.util.spec_from_file_location('bfcs_assets', Path(__file__).resolve().parents[1] / 'tools/build_assets.py')
assets = importlib.util.module_from_spec(spec)
spec.loader.exec_module(assets)


class PresetTests(unittest.TestCase):
    def test_optional_canonical_report_embedded_only_in_script(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'web').mkdir()
            (root / 'config').mkdir()
            script = b"'use strict';\nconsole.log('source');\n"
            (root / 'web/app.js').write_bytes(script)
            (root / 'web/style.css').write_bytes(b'body{}')
            with patch.object(assets, 'ROOT', root):
                self.assertEqual(assets.asset_source('app.js'), script)
                report = {'format':'BFCS-motion-calibration-v1','robots':[{'id':'BB-001','mac':'aa:bb:cc:dd:ee:ff','provisional':False}]}
                path = root / 'config/motion_calibration.json'
                path.write_text(json.dumps(report))
                prepared = assets.asset_source('app.js')
                self.assertTrue(prepared.startswith(b"'use strict';\nwindow.BFCS_MOTION_PRESET="))
                prefix = prepared[:-len(script)].decode()
                embedded = prefix.split('window.BFCS_MOTION_PRESET=',1)[1].removesuffix(';\n')
                self.assertEqual(json.loads(embedded), report)
                self.assertTrue(prepared.endswith(script))
                self.assertEqual(assets.asset_source('style.css'), b'body{}')
                self.assertEqual((root / 'web/app.js').read_bytes(), script)
                self.assertFalse((root / 'gateway').exists())
                report['robots'][0]['provisional'] = True
                report['robots'][0]['copied_from'] = 'BB-001'
                path.write_text(json.dumps(report))
                self.assertIn(b'"provisional":true', assets.asset_source('app.js'))

    def test_invalid_canonical_report_fails_instead_of_publishing_it(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'web').mkdir()
            (root / 'config').mkdir()
            (root / 'web/app.js').write_text("'use strict';")
            (root / 'config/motion_calibration.json').write_text('{"format":"wrong","robots":[]}')
            with patch.object(assets, 'ROOT', root), self.assertRaises(ValueError):
                assets.asset_source('app.js')


if __name__ == '__main__':
    unittest.main(verbosity=2)
