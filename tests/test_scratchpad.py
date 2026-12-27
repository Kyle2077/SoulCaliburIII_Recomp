import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class Scratchpad(unittest.TestCase):
    def test_quadword_equivalence(self):
        root = Path(__file__).resolve().parents[1]
        engine = Path(os.environ.get('BOZO_ENGINE_DIR') or root / 'BozoEngine') / 'runtime'
        compiler = shutil.which('g++') or shutil.which('clang++')
        if not compiler or not (engine / 'core/runtime_core.cpp').is_file():
            self.skipTest('requires BozoEngine and a C++20 compiler')
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / ('scratchpad.exe' if os.name == 'nt' else 'scratchpad')
            subprocess.run([compiler, '-std=c++20', '-I', root / 'bozo/port', '-I', engine / 'include',
                            root / 'tests/scratchpad.cpp', engine / 'core/runtime_core.cpp', '-o', exe], check=True)
            subprocess.run([exe], cwd=folder, check=True, timeout=30)
