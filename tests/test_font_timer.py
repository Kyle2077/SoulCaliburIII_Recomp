import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class FontTimer(unittest.TestCase):
    def test_cached_pixels(self):
        root = Path(__file__).resolve().parents[1]
        port = root / 'bozo/port'
        include = Path(os.environ.get('BOZO_ENGINE_DIR') or root / 'BozoEngine') / 'runtime/include'
        compiler = shutil.which('g++') or shutil.which('clang++')
        if not compiler or not (include / 'bozo/render/texture.h').is_file():
            self.skipTest('requires BozoEngine and a C++20 compiler')
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / ('timer.exe' if os.name == 'nt' else 'timer')
            subprocess.run([compiler, '-std=c++20', '-O3', '-I', port, '-I', include,
                            root / 'tests/font_timer.cpp', *sorted(port.glob('sc3_font_*.cpp')),
                            '-pthread', '-o', exe], check=True)
            subprocess.run([exe], cwd=folder, check=True, timeout=120)
