"""A part selects a texture uploaded by a different model in the same leaf."""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

from test_2d_pack import BLUE, CBP, RED, SIDE, TBP, TEX0, qword, texture_file, transfer
import sc3_texture_pack as pack


class TextureRescue(unittest.TestCase):
    def setUp(self):
        self.data = bytearray(texture_file((1, 1)))
        # Move the materials to a second model which has no uploads of its own.
        self.data[0x100:0x160] = bytes(0x60)
        self.data += qword(pack.MODEL_MAGIC) + qword(1 | 1 << 60, 0xE | SIDE << 32 | SIDE << 48)
        self.data += qword(TEX0, 0x06) + bytes(16)

    def textures(self):
        report = []
        converted = pack.convert_leaf(bytes(self.data), report)
        self.assertFalse(report)
        return {calls[0]: textures for calls, textures, _ in converted}

    def test_same_address_in_two_lists(self):
        textures = self.textures()
        for call, colour in ((0x20, RED), (0x40, BLUE)):
            key, = textures[call]
            self.assertEqual(key[:3], (TEX0, SIDE, SIDE))
            self.assertEqual(key[5][0], colour)
            self.assertEqual(key[6], pack.FALLBACK)
            self.assertEqual(struct.unpack_from('<I', self.data, key[7][0])[0], colour)

    def test_own_key_wins(self):
        self.data[0x100:0x120] = self.data[-48:-16]
        key, = self.textures()[0x20]
        self.assertEqual(key[6], 0)

    def test_partial_palette_is_not_a_match(self):
        partial = (transfer(TBP, pack.PSM_T8, SIDE, SIDE, bytes(SIDE * SIDE), False)
                   + transfer(CBP, pack.PSM_CT32, 16, 8, bytes(512), True))
        self.data[0x200:0xa00] = partial.ljust(0x800, b'\0')
        self.assertFalse(self.textures()[0x20])

    def test_high_byte_needs_the_correct_lane(self):
        gs = pack.GsMemory()
        tex0 = TBP | pack.PSM_T8H << 20 | CBP << 37
        gs.written[CBP * 256] = gs.written[TBP * 256] = 1
        self.assertFalse(pack.written_there(gs, tex0))
        gs.written[TBP * 256 + 3] = 1
        self.assertTrue(pack.written_there(gs, tex0))


class TextureLookup(unittest.TestCase):
    def test_native_lookup(self):
        root = Path(__file__).resolve().parents[1]
        engine = Path(os.environ.get('BOZO_ENGINE_DIR') or root / 'BozoEngine') / 'runtime'
        compiler = shutil.which('g++') or shutil.which('clang++')
        if not compiler or not (engine / 'render/texture_pack.cpp').is_file():
            self.skipTest('requires BozoEngine and a C++20 compiler')
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / ('lookup.exe' if os.name == 'nt' else 'lookup')
            subprocess.run([compiler, '-std=c++20', '-I', engine / 'include', root / 'tests/texture_lookup.cpp',
                            root / 'bozo/port/sc3_texture_pack.cpp', engine / 'render/texture_pack.cpp',
                            engine / 'render/mapped_file.cpp', '-o', exe], check=True)
            subprocess.run([exe], check=True)


if __name__ == '__main__':
    unittest.main()
