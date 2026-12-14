"""Run small native regression tests without the game or a recompiled ELF."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class PortHelpers(unittest.TestCase):
    @unittest.skipUnless(shutil.which('g++') or shutil.which('clang++'), 'requires a C++20 compiler')
    def test_helpers(self):
        compiler = shutil.which('g++') or shutil.which('clang++')
        with tempfile.TemporaryDirectory() as folder:
            for source in sorted(Path(__file__).parent.glob('*_test.cpp')):
                with self.subTest(source=source.name):
                    binary = Path(folder) / (source.stem + ('.exe' if os.name == 'nt' else ''))
                    subprocess.run([compiler, '-std=c++20', source, '-o', binary], check=True)
                    subprocess.run([binary], check=True)

    def test_port_links_without_the_window(self):
        root = Path(__file__).parent.parent / 'bozo'
        using = [str(source.relative_to(root)) for folder in ('port', 'sound') for source in sorted((root / folder).glob('*'))
                 if source.suffix in ('.cpp', '.h') and 'bozo/app/app.h' in source.read_text(encoding='utf-8')]
        self.assertEqual(using, [], 'sc3-headless and sc3-check link sc3_port without bozo_app')
