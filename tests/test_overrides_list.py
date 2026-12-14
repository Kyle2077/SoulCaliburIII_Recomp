"""The literal hooks are release-specific, even though the source scan sees every port file."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]


class OverrideList(unittest.TestCase):
    def overrides(self, column, *args):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / 'overrides.txt'
            subprocess.run([sys.executable, ROOT / 'scripts/sc3_overrides_list.py',
                            ROOT / 'bozo/port', out, '--column', column, *args],
                           check=True, capture_output=True)
            return {int(line.split()[1], 16) for line in out.read_text(encoding='utf-8').splitlines()
                    if line.startswith('override ')}

    def test_release_specific_literals(self):
        assist = {0x189920, 0x1B28C8}
        us = self.overrides('ntsc')
        self.assertTrue(us.isdisjoint(assist))
        self.assertEqual(self.overrides('ntsc', '--literals', 'sc3_input_assist.cpp'), us | assist)
        pal = self.overrides('pal')
        rae = self.overrides('pal', '--literals') - pal
        self.assertLessEqual({0x5B2000, 0x5B2080, 0x1B4460}, rae)
        self.assertTrue(rae.isdisjoint(assist))
        self.assertEqual(self.overrides('pal', '--literals', 'sc3_rae.cpp'), pal | rae)
        self.assertTrue(self.overrides('kor').isdisjoint(assist))
