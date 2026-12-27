"""Find name-confirmed shared BozoEngine routines in a stripped SC3 build, without binding them."""
import argparse
from collections import Counter
import hashlib
import importlib.util
from pathlib import Path
import re

SIGNATURE = re.compile(r'SHARED_ROUTINE\((\w+),\s*SHARED_SIG\((0x[0-9a-fA-F]+)ull,\s*(0x[0-9a-fA-F]+)\)')


def signatures(engine):
    known = {}
    for path in sorted((engine / 'runtime/decomp/lib').glob('*.cpp')):
        for name, digest, length in SIGNATURE.findall(path.read_text(encoding='utf-8')):
            key = int(digest, 16), int(length, 16)
            known.setdefault(key, set()).add(name)
    if not known:
        raise ValueError('no shared BozoEngine signatures found')
    return known


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path)
    parser.add_argument('--engine', type=Path)
    args = parser.parse_args()
    cache = (args.build / 'CMakeCache.txt').read_text(encoding='utf-8')
    paths = dict(re.findall(r'^(\w+):(?:FILEPATH|PATH|INTERNAL)=(.+)$', cache, re.M))
    if not paths.get('SC3_SYMBOL_MAP'):
        parser.error('library name confirmation needs a build configured with SC3_SYMBOL_MAP')
    engine = args.engine or Path(paths.get('BOZO_ENGINE_DIR', paths['CMAKE_HOME_DIRECTORY'] + '/BozoEngine'))
    elf = Path(paths['SC3_ELF'])
    if hashlib.sha1(elf.read_bytes()).hexdigest() != (args.build / 'sc3_elf.sha1').read_text().strip():
        raise ValueError('ELF changed since the build')
    symbols = Path(paths['SC3_SYMBOL_MAP']).read_text(encoding='utf-8')
    names = {int(a, 16): name for name, a in re.findall(r'^(\S+)\s+(0x[0-9a-fA-F]+)', symbols, re.M)}
    spec = importlib.util.spec_from_file_location('decomp_sig', engine / 'tools/decomp_sig.py')
    scanner = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(scanner)
    image, _ = scanner.load_elf(elf)
    known = signatures(engine)
    sizes = {size for _, size in known}
    counts = Counter()
    coverage = (args.build / 'sc3_decomp/coverage.txt').read_text().splitlines()
    for line in coverage:
        first, end, kind = line.split()
        address = int(first, 16)
        length = int(end, 16) - address
        if kind == 'external' or length not in sizes or address not in names:
            continue
        result = scanner.scan(image, address, length)
        if result.complete and names[address] in known.get((result.hash, length), ()):
            print(f'{first} {length:5} {kind:16} {names[address]}')
            counts[kind] += 1
    print(f'{sum(counts.values())} candidates, by existing classification: {dict(counts)}')


if __name__ == '__main__':
    main()
