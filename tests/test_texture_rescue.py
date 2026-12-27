"""A part selects a texture uploaded by a different model in the same leaf."""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

from test_2d_pack import BLUE, CBP, RED, SIDE, TBP, TEX0, qword, texture_file, transfer
import sc3_texture_pack as pack
from sc3_2d_pack import page_textures
from sc3_mesh_pack import register_blocks


class PartialUpload(unittest.TestCase):
    tex0 = TBP | 1 << 14 | pack.PSM_T4 << 20 | 7 << 26 | 7 << 30 | CBP << 37

    def test_four_bit_coverage_counts_each_nibble(self):
        gs = pack.GsMemory()
        gs.write_ct32(CBP, 1, 0, 0, 8, 2, bytes(64), [0, 16, 32, 48])
        gs.write_indexed(pack.PSM_T4, TBP, 1, 0, 0, 32, 2, bytes([0x33]) * 32, [64, 80])
        _, pixels, _, touched, palette, _ = pack.decode(gs, self.tex0, 32, 4)
        self.assertIn(0, touched)
        mask = pack.partial_indices(gs, self.tex0, 32, 4, pixels, palette)
        self.assertEqual(mask, bytes([3]) * 64 + bytes([0x83]) * 64)
        _, pixels, _, _, palette, _ = pack.decode(gs, self.tex0, 32, 8)
        self.assertIsNone(pack.partial_indices(gs, self.tex0, 32, 8, pixels, palette))
        gs.entry = 2
        gs.write_indexed(pack.PSM_T4, TBP, 1, 0, 2, 32, 2, bytes([0x44]) * 32, [96, 112])
        _, pixels, _, touched, _, _ = pack.decode(gs, self.tex0, 32, 4)
        self.assertEqual(touched, {1, 2})
        self.assertEqual(pixels, bytes([3]) * 64 + bytes([4]) * 64)

    def model(self, width=4, rows=2):
        data = bytearray(texture_file((1, 1)))
        data[0x40:0x60] = bytes(32)
        data[0x100:0x160] = bytes(96)
        data[0x100:0x120] = qword(1 | 1 << 60, 0xE | 16 << 32 | 8 << 48) + qword(self.tex0, 6)
        data[0x200:] = (transfer(TBP, pack.PSM_CT32, width, 8, bytes([0x55]) * (width * 32), False)
                        + transfer(CBP, pack.PSM_CT32, 8, rows, bytes(rows * 32), True))
        return bytes(data)

    def test_mask_is_shared_by_both_packs(self):
        data = self.model()
        calls, textures, complete = pack.convert_leaf(data, [])[0]
        self.assertEqual((calls, complete), ([0x20], [False]))
        key, = textures
        self.assertEqual(key[6], pack.PARTIAL)
        self.assertEqual(key[4].count(5), 64)
        self.assertEqual(key[4].count(0x85), 64)
        self.assertEqual(key[4], page_textures(data, register_blocks(data))[0x100][3])
        self.assertNotIn(pack.NO_SOURCE, key[7])
        self.assertTrue(all(offset < len(data) for offset, size in key[8]))

    def test_reject_incomplete_palette_or_sparse_texels(self):
        for data in (self.model(rows=1), self.model(width=2)):
            self.assertFalse(pack.convert_leaf(data, [])[0][1])
            self.assertNotIn(0x100, page_textures(data, register_blocks(data)))

    def test_cannot_infer_a_partial_upload_from_another_model(self):
        data = self.model()
        self.assertFalse(pack.convert_model(data, [], own=set(), candidates={(self.tex0, 16, 8)})[0][1])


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
            overlay = Path(folder) / 'texture_replace.cpp'
            subprocess.run([sys.executable, '-I', root / 'scripts/sc3_engine_overlay.py',
                            engine / 'render/texture_replace.cpp', overlay], check=True)
            subprocess.run([compiler, '-std=c++20', '-I', engine / 'include', root / 'tests/texture_lookup.cpp',
                            root / 'bozo/port/sc3_texture_pack.cpp', engine / 'render/texture_pack.cpp',
                            engine / 'render/mapped_file.cpp', root / 'bozo/port/sc3_recolour.cpp',
                            overlay, '-I', root / 'bozo/port', root / 'bozo/port/sc3_pcsx2.cpp',
                            root / 'bozo/port/sc3_dds.cpp', engine / 'render/worker_priority.cpp',
                            engine / 'render/texture_dump.cpp',
                            engine / 'render/png_read.cpp', engine / 'render/png_write.cpp', '-pthread', '-o', exe], check=True)
            env = os.environ.copy()
            env.pop('SC3_STATS', None)
            subprocess.run([exe], cwd=folder, env=env, check=True, timeout=30)
            stats = Path(folder) / 'stats'
            stats.mkdir()
            subprocess.run([exe, '--expect-texel-stats'], cwd=stats, env=dict(env, SC3_STATS='1'),
                           check=True, timeout=30)


if __name__ == '__main__':
    unittest.main()
