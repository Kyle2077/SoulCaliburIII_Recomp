import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


class NativeMemory(unittest.TestCase):
    def test_storage(self):
        root = Path(__file__).resolve().parents[1]
        compiler = shutil.which('g++') or shutil.which('clang++')
        if not compiler:
            self.skipTest('requires a C++20 compiler')
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / ('memory.exe' if os.name == 'nt' else 'memory')
            subprocess.run([compiler, '-std=c++20', '-DSC3_NATIVE_MEMORY', '-I', root / 'bozo/port',
                            root / 'tests/native_memory.cpp', '-o', exe], check=True)
            subprocess.run([exe], cwd=folder, check=True, timeout=30)

    def test_engine_views(self):
        root = Path(__file__).resolve().parents[1]
        engine = Path(os.environ.get('BOZO_ENGINE_DIR') or root / 'BozoEngine') / 'runtime'
        compiler = shutil.which('g++') or shutil.which('clang++')
        if not compiler or not (engine / 'include/bozo/decomp/call.h').is_file():
            self.skipTest('requires BozoEngine and a C++20 compiler')
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            exe = out / ('views.exe' if os.name == 'nt' else 'views')
            for name in ('include/bozo/runtime.h', 'include/bozo/ops_mem.h',
                         'include/bozo/decomp/call.h', 'core/runtime_core.cpp'):
                subprocess.run([sys.executable, '-I', root / 'scripts/sc3_engine_overlay.py',
                                engine / name, out / name], check=True)
            subprocess.run([compiler, '-std=c++20', '-DSC3_NATIVE_MEMORY', '-I', root / 'bozo/port',
                            '-I', out / 'include', '-I', engine / 'include', root / 'tests/native_views.cpp',
                            out / 'core/runtime_core.cpp', '-o', exe], check=True)
            subprocess.run([exe], cwd=out, check=True, timeout=30)
