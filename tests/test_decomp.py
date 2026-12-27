import importlib.util
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location('sc3_decomp', ROOT / 'scripts/sc3_decomp.py')
lift = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(lift)
LIBS = importlib.util.spec_from_file_location('sc3_decomp_libraries', ROOT / 'scripts/sc3_decomp_libraries.py')
libraries = importlib.util.module_from_spec(LIBS)
LIBS.loader.exec_module(libraries)


def body(statements='', delay=''):
    return """
    ctx->pc = entry ? entry : 0x100008u;
    if (BOZO_UNLIKELY(entry != 0))
    {
        switch (entry)
        {
        case 0x100008u: break;
        default: bozo_resume_failed(rdram, ctx, rt, entry); return;
        }
    }
""" + statements + '    { const uint32_t target = BZ_W(31); ' + delay + 'ctx->pc = target; return; }\n'


READ = 'BZ_D(2) = bozo::sx32(bozo::load<uint32_t>(rdram, ctx, rt, (BZ_W(4) + 0x20u)));'
WRITE = 'bozo::store<uint32_t>(rdram, ctx, rt, BZ_W(4), BZ_W(2));'


class LiftTests(unittest.TestCase):
    def test_library_signatures_keep_all_names_and_lengths(self):
        with tempfile.TemporaryDirectory() as tmp:
            engine = Path(tmp)
            lib = engine / 'runtime/decomp/lib'
            lib.mkdir(parents=True)
            with self.assertRaisesRegex(ValueError, 'no shared'):
                libraries.signatures(engine)
            (lib / 'example.cpp').write_text(
                'SHARED_ROUTINE(first, SHARED_SIG(0x1234ull, 0x8), leaf, v0, "")\n'
                'SHARED_ROUTINE(other, SHARED_SIG(0x1234ull, 0x8), leaf, v0, "")\n'
                'SHARED_ROUTINE(longer, SHARED_SIG(0x1234ull, 0x10), calls, v0, "")\n')
            self.assertEqual(libraries.signatures(engine), {(0x1234, 8): {'first', 'other'}, (0x1234, 16): {'longer'}})

    def test_return_delay_slot_reads_previous_result(self):
        kind, text = lift.lift('100008', body(READ + '\n', WRITE + ' '))
        self.assertEqual(kind, 'leaf')
        self.assertIn('bozo::sx32(memory.read<uint32_t>((uint32_t(cpu.r[4].ud[0]) + 0x20u)))', text)
        self.assertIn('memory.write<uint32_t>(uint32_t(cpu.r[4].ud[0]), uint32_t(value0))', text)
        self.assertIn('cpu.r[2].ud[0] = value0;', text)

    def test_fpu_bits_and_multiple_definitions(self):
        kind, text = lift.lift('100008', body('BZ_F(0) = BZ_F(12);\nBZ_F(0) = BZ_F(0) ^ 0x1u;\n'))
        self.assertEqual(kind, 'leaf')
        self.assertIn('const uint32_t value1 = value0 ^ 0x1u;', text)
        self.assertEqual(text.count('cpu.fu[0] ='), 1)

    def test_unsupported_effects_keep_original(self):
        for statement in ('bozo_syscall(rdram, ctx, rt, 0x0u);', 'goto L_100014;', 'BZ_D(31) = BZ_D(4);',
                          'BZ_D(2) = bozo::mystery(BZ_W(4));', WRITE + '\n' + WRITE, WRITE + '\n' + READ,
                          'BZ_D(3) = 0x10000000ull;', 'if (bozo::checkpoint(rdram, ctx, rt, 8, 0x100008u)) return;'):
            with self.subTest(statement=statement):
                self.assertIsNone(lift.lift('100008', body(statement + '\n'))[1])
        extra = body(READ + '\n').replace('default:', 'case 0x10000cu: break;\n        default:')
        self.assertIsNone(lift.lift('100008', extra)[1])

    def test_inventory_needs_no_symbol_and_excludes_externals(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            out = folder / 'out'
            source = folder / 'sc3_000.cpp'
            table = folder / 'sc3_table.cpp'
            source.write_text('static void body_0x100008(args)\n{' + body(READ + '\n') + '}\n')
            row = '    {0x100008u, 0x100010u, resume_0x100008},\n'
            table.write_text(row)
            lift.generate(folder, out, [source])
            self.assertIn('original_0x100008', (out / source.name).read_text())
            self.assertTrue((out / 'coverage.txt').read_text().endswith(' leaf\n'))
            table.write_text(row + '    {0x100008u, 1u},\n')
            lift.generate(folder, out, [source])
            self.assertNotIn('original_0x100008', (out / source.name).read_text())
            self.assertTrue((out / 'coverage.txt').read_text().endswith(' external\n'))
            with self.assertRaisesRegex(ValueError, 'missing bodies'):
                lift.generate(folder, out, [])
            with self.assertRaisesRegex(ValueError, 'duplicate body'):
                lift.generate(folder, out, [source, source])
