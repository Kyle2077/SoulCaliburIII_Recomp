"""Build and run an independent differential test of every lifted routine in a local SC3 build."""
import argparse
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PAIR = re.compile(r'^static void original_0x([0-9a-f]+)\(.*?^static void body_0x\1\(.*?^\}', re.M | re.S)


def write_cases(folder, count, out):
    expected = {}
    for line in (folder / 'coverage.txt').read_text().splitlines():
        start, _, kind = line.split()
        if kind in ('leaf', 'colour-lerp'):
            expected[int(start, 16)] = kind
    cases = {}
    for index in range(count):
        path = folder / f'sc3_{index:03d}.cpp'
        for match in PAIR.finditer(path.read_text(encoding='utf-8')):
            address = match[1]
            start = int(address, 16)
            if start in cases:
                raise ValueError(f'duplicate lifted body 0x{address} in {path.name}')
            leaf = 'sc3::decomp::colourLerp' if expected.get(start) == 'colour-lerp' else f'leaf_0x{address}'
            cases[start] = f'    {{0x{address}, original_0x{address}, body_0x{address}, {leaf}}},'
            out.write(match[0] + '\n')
    if not expected or cases.keys() != expected.keys():
        raise ValueError('lifted sources and coverage.txt disagree')
    out.write('static const Case cases[] = {\n' + '\n'.join(cases.values()) + '\n};\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path)
    parser.add_argument('--engine', type=Path)
    parser.add_argument('--cxx', default='c++')
    args = parser.parse_args()
    cache = (args.build / 'CMakeCache.txt').read_text(encoding='utf-8')
    count = re.search(r'^SC3_GEN_FILES:STRING=(\d+)$', cache, re.M)
    if not count:
        parser.error('expected SC3_GEN_FILES in the SC3 build cache')
    if not args.engine:
        engine = re.search(r'^BOZO_ENGINE_DIR:PATH=(.+)$', cache, re.M)
        args.engine = Path(engine[1]) if engine else ROOT / 'BozoEngine'
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)
        with (folder / 'leaf_cases.inc').open('w', encoding='utf-8') as out:
            write_cases(args.build / 'sc3_decomp', int(count[1]), out)
        exe = folder / 'verify.exe'
        subprocess.run([args.cxx, '-std=c++20', '-O0', '-I', args.engine / 'tests/decomp',
                        '-I', args.engine / 'runtime/include', '-I', args.build / 'sc3_gen',
                        '-I', ROOT / 'bozo/decomp', '-I', folder, ROOT / 'tests/decomp_verify.cpp',
                        ROOT / 'bozo/decomp/sc3_decomp.cpp', '-o', exe], check=True)
        subprocess.run([exe], check=True)


if __name__ == '__main__':
    main()
