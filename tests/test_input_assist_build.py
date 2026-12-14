"""Input Assist is built for the USA disc alone, unless told not to (cmake/bozo.cmake, sc3_build.py --no-input-assist)."""
import os
import re
import sys
import unittest
from types import SimpleNamespace
from unittest import mock

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'scripts'))

import sc3_build


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding='utf-8') as f:
        return f.read()


class InputAssistBuildTests(unittest.TestCase):
    def test_usa_disc_alone_and_only_if_wanted(self):
        cmake = read('cmake', 'bozo.cmake')
        self.assertRegex(cmake, r'option\(SC3_INPUT_ASSIST "[^"\n]*" ON\)')
        gate = ('\nif(SC3_INPUT_ASSIST AND sc3_region STREQUAL "NTSC" AND sc3_elf_sha1 STREQUAL '
                '"9bbb67a70137052931bc245855eedeee6bbe5b49" AND NOT SC3_EXTERNALS)\n')
        self.assertEqual(cmake.count(gate), 1)
        block = cmake.split(gate)[1].split('\nendif()\n')[0]
        outside = cmake.replace(block, '')
        for text in ('SC3_INPUT_ASSIST=1', 'sc3_input_assist.cpp'):
            self.assertIn(text, block)
            self.assertNotIn(text, outside)

    def test_flag_configures_again(self):
        def key(on):
            build = SimpleNamespace(
                args=SimpleNamespace(build_type='Release', debug_info=None, no_input_assist=on, fetch_cache=None),
                state={}, ffmpeg_root=None, find_toolchain=lambda: 'toolchain', toolchain_key=lambda: 'key')
            return sc3_build.Build.key(build, 'configure')
        self.assertEqual(key(False), key(False))
        self.assertNotEqual(key(False), key(True))

    def test_flag_reaches_cmake(self):
        def command(off):
            build = sc3_build.Build.__new__(sc3_build.Build)
            build.cmake_build = build.disc_dir = build.ffmpeg_root = os.path.join(ROOT, 'no-such-folder')
            build.args = SimpleNamespace(build_type='Release', debug_info=None, no_input_assist=off)
            build.toolchain_key = lambda: 'key'
            build.tool = lambda name: name
            build.elf = lambda: 'elf'
            build.fetch_args = lambda: []
            commands = []
            build.run = commands.append
            with mock.patch('builtins.open', mock.mock_open()):
                build.step_configure()
            return commands[0]
        self.assertIn('-DSC3_INPUT_ASSIST=ON', command(False))
        self.assertIn('-DSC3_INPUT_ASSIST=OFF', command(True))


if __name__ == '__main__':
    unittest.main()
