"""The controller button pages (bozo/buttons): the vector models their generator draws them from, and the source file the
build makes of them."""
import importlib.util
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
BUTTONS = ROOT / 'bozo' / 'buttons'


def script(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / 'scripts' / (name + '.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class ButtonsTests(unittest.TestCase):
    def pages(self):
        buttons = script('sc3_buttons')
        names = []
        for style in buttons.STYLES:
            names.append(style)
            if style in buttons.COLOURS:
                names.append(style + '_filled')
            names.append(style + '_dpad')
        return buttons, names

    def test_the_models_kept_are_the_ones_the_pages_are_drawn_from(self):
        buttons, _ = self.pages()
        wanted = set()
        for style, (_, cells) in buttons.STYLES.items():
            for cell in cells:
                wanted.add('%s/%s.svg' % (style, cell))
                if cell in buttons.COLOURS.get(style, {}):
                    wanted.add('%s/%s_filled.svg' % (style, cell))
            for variant in buttons.DPADS[1:]:
                wanted.add('%s/dpad_%s.svg' % (style, variant))
        kept = {path.relative_to(BUTTONS / 'vector').as_posix() for path in (BUTTONS / 'vector').rglob('*.svg')}
        self.assertEqual(kept, wanted)

    def test_the_pages_are_four_times_the_games(self):
        buttons, names = self.pages()
        self.assertEqual(sorted(path.stem for path in BUTTONS.glob('*.png')), sorted(names))
        for name in names:
            with open(BUTTONS / (name + '.png'), 'rb') as f:
                head = f.read(24)
            self.assertEqual(head[:8], b'\x89PNG\r\n\x1a\n', name)
            size = struct.unpack('>II', head[16:24])
            if name.endswith('_dpad'):
                wanted = (buttons.DPAD_PITCH * len(buttons.DPADS) * buttons.SCALE, buttons.DPAD_HEIGHT * buttons.SCALE)
            else:
                wanted = (buttons.PAGE[0] * buttons.SCALE, buttons.PAGE[1] * buttons.SCALE)
            self.assertEqual(size, wanted, name)

    def test_embed_writes_each_page_as_a_byte_array(self):
        _, names = self.pages()
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder) / 'art.cpp'
            subprocess.run([sys.executable, str(ROOT / 'scripts' / 'sc3_buttons_embed.py'), str(out)] +
                           [str(BUTTONS / (name + '.png')) for name in names], check=True)
            text = out.read_text(encoding='utf-8')
        for name in names:
            data = (BUTTONS / (name + '.png')).read_bytes()
            self.assertIn('const unsigned char sc3_buttons_%s[] = {' % name, text)
            self.assertIn('const unsigned long sc3_buttons_%s_size = %d;' % (name, len(data)), text)
            body = text.split('const unsigned char sc3_buttons_%s[] = {' % name)[1].split('};')[0]
            self.assertEqual(bytes(int(value) for value in body.replace('\n', '').split(',') if value.strip()), data, name)


if __name__ == '__main__':
    unittest.main()
