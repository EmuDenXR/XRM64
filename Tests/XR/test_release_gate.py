"""Exercise failure paths without building or publishing an actual release."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import suite

sys.path.insert(0, str(suite.ROOT / 'Tools/Release'))
import finish_preview as finish


class ReleaseChecks(unittest.TestCase):
    def test_dk64_clean_install_preset(self):
        suite.check_dk64_preset(suite.ROOT / 'Source/3rdParty/mupen64plus-video-GLideN64/ini/GLideN64.custom.ini')

    def test_incomplete_duplicate_or_failed_run(self):
        ok = dict(test='fixture', exit=0, stage='run')
        suite.verify_core({'fixture'}, [ok])
        for rows in ([], [ok, ok], [dict(ok, test='other')],
                     [dict(ok, exit=1)], [dict(ok, stage='build')]):
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                suite.verify_core({'fixture'}, rows)

    def test_stage_rejects_stale_dk64_preset_or_user_config(self):
        with tempfile.TemporaryDirectory() as tmp:
            package = Path(tmp) / 'XRM64-1.2.3-Windows-x64'
            package.mkdir()
            (package/'XRM64.exe').touch()
            (package/'Data').mkdir()
            preset = package / 'Data/GLideN64.custom.ini'
            key = '[DONKEY%20KONG%2064]\nframeBufferEmulation\\copyDepthToRDRAM='
            preset.write_text(key + '1', encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'DK64'):
                suite.check_package(package, '1.2.3')
            preset.write_text(key + '0', encoding='utf-8')
            suite.check_package(package, '1.2.3')
            (package/'Config').mkdir()
            with self.assertRaises(ValueError):
                suite.check_package(package, '1.2.3')

    def test_release_never_reuses_a_pass(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            script = root / 'Tests/XR/suite.py'
            output = script.parent / 'results/release/summary.json'
            output.parent.mkdir(parents=True)
            valid = dict(version=finish.VERSION, profile='release', passed=True,
                         fixtures=1, steps=[dict(passed=True)])
            with patch.object(finish, 'ROOT', root), patch.object(finish, 'RELEASE', root), \
                    patch.object(finish, 'archive_tree') as archive:
                for result, code, error in (
                    (valid, 9, subprocess.CalledProcessError),
                    (None, 0, FileNotFoundError),
                    (dict(valid, version='wrong'), 0, RuntimeError),
                    (dict(valid, profile='ci'), 0, RuntimeError),
                    (dict(valid, passed=False), 0, RuntimeError),
                    (dict(valid, steps=[dict(passed=False)]), 0, RuntimeError),
                ):
                    output.write_text(json.dumps(valid), encoding='utf-8')
                    body = 'import sys, pathlib\nassert sys.argv[1:] == ' + repr(['--package', str(finish.PACKAGE)]) + '\n'
                    if result is not None:
                        body += f'pathlib.Path({str(output)!r}).write_text({json.dumps(result)!r})\n'
                    script.write_text(body + f'sys.exit({code})\n', encoding='utf-8')
                    with self.subTest(result=result, code=code), self.assertRaises(error):
                        finish.package_archives()
                    archive.assert_not_called()


if __name__ == '__main__':
    unittest.main()
