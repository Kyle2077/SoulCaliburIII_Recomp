"""Lift straight-line SC3 leaf functions from bozo-recomp's generated C++."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import re


RANGE = re.compile(r'^    \{0x([0-9a-f]+)u, 0x([0-9a-f]+)u, resume_0x\1\},$', re.M)
BODY = re.compile(r'^static void body_0x([0-9a-f]+)\([^\n]*\n\{(.*?)^\}', re.S | re.M)
RETURN = re.compile(r'\{ const uint32_t target = BZ_W\(31\); (.*?)ctx->pc = target; return; \}')
REGISTER = re.compile(r'BZ_([DWF])\((\d+)\)')
MEMORY = r'bozo::{}<(uint(?:8|16|32|64)_t)>\(rdram, ctx, rt, '
LOAD = re.compile(MEMORY.format('load') + r'(BZ_W\(\d+\)|\(BZ_W\(\d+\) \+ 0x[0-9a-f]+u\))\)')
STORE = re.compile(MEMORY.format('store') + r'(.+?), (.+)\)')
ASSIGN = re.compile(r'BZ_([DF])\((\d+)\) = (.+)')
VALUE = re.compile(r'(?:BZ_[DWF]\(\d+\)|bozo::sx32|static_cast<(?:u?int(?:8|16|32|64)_t)>|'
                   r'0x[0-9a-f]+u(?:ll)?|\d+u?|[ ()~&|^+\-]|<<|>>)+')
COLOUR_LERP = '3d0f3610658ffc11e4063943e994297cc1aa9fed7e5aeb2b7ee7283fbd2041d0'


def register(kind, index):
    return f'cpu.fu[{index}]' if kind == 'F' else f'cpu.r[{index}].ud[0]'


class Unsupported(Exception):
    pass


class Leaf:
    def __init__(self):
        self.lines = []
        self.values = {}
        self.stored = False

    def operand(self, match):
        kind, index = match.groups()
        key = ('D' if kind == 'W' else kind, index)
        value = self.values.get(key, register(*key))
        if key == ('D', '0'):
            return '0u' if kind == 'W' else '0ull'
        return f'uint32_t({value})' if kind == 'W' else value

    def value(self, expr):
        if not VALUE.fullmatch(expr):
            raise Unsupported
        return REGISTER.sub(self.operand, expr)

    def statement(self, text):
        if self.stored:
            raise Unsupported
        store = STORE.fullmatch(text)
        if store:
            kind, address, value = store.groups()
            self.lines.append(f'memory.write<{kind}>({self.value(address)}, {self.value(value)});')
            self.stored = True
            return
        assign = ASSIGN.fullmatch(text)
        if not assign:
            raise Unsupported
        kind, index, expr = assign.groups()
        if kind == 'D' and index in ('0', '31'):
            raise Unsupported
        load = LOAD.search(expr)
        if load:
            width, address = load.groups()
            before, after = expr[:load.start()], expr[load.end():]
            read = f'memory.read<{width}>({self.value(address)})'
            expr = (self.value(before) if before else '') + read + (self.value(after) if after else '')
        else:
            expr = self.value(expr)
        name = f'value{len(self.lines)}'
        width = 'uint32_t' if kind == 'F' else 'uint64_t'
        self.lines.append(f'const {width} {name} = {expr};')
        self.values[kind, index] = name

    def emit(self):
        for key, name in self.values.items():
            self.lines.append(f'{register(*key)} = {name};')
        return '\n'.join('    ' + line for line in self.lines)


def lift(address, body):
    prologue = f"""
    ctx->pc = entry ? entry : 0x{address}u;
    if (BOZO_UNLIKELY(entry != 0))
    {{
        switch (entry)
        {{
        case 0x{address}u: break;
        default: bozo_resume_failed(rdram, ctx, rt, entry); return;
        }}
    }}
"""
    if not body.startswith(prologue):
        return 'other-entry', None
    code = body[len(prologue):].strip()
    if address == '102fa0' and hashlib.sha256(' '.join(code.split()).encode()).hexdigest() == COLOUR_LERP:
        return 'colour-lerp', 'sc3::decomp::colourLerp'
    if 'bozo_syscall(' in code:
        return 'syscall', None
    if '0x10000000ull;' in code:
        return 'device-base', None
    if 'bozo::checkpoint(' in code:
        return 'checkpoint', None
    lines = code.splitlines()
    if lines and re.fullmatch(r'\s*\w+_0x[0-9a-f]+\(rdram, ctx, rt\);', lines[-1]):
        lines.pop()
    ret = RETURN.fullmatch(lines.pop().strip()) if lines else None
    if not ret:
        return 'control-flow', None
    statements = [line.strip() for line in lines]
    if ret[1].strip():
        statements.append(ret[1].strip())
    if not statements:
        return 'empty', None
    leaf = Leaf()
    try:
        for statement in statements:
            if not statement.endswith(';'):
                raise Unsupported
            leaf.statement(statement[:-1])
    except Unsupported:
        return 'unsupported', None
    return 'leaf', leaf.emit()


def convert(source, ranges, externals, report):
    def replace(match):
        address, body = match.groups()
        start = int(address, 16)
        if start not in ranges or start in report:
            raise ValueError(f'unexpected or duplicate body 0x{address}')
        kind, code = ('external', None) if start in externals else lift(address, body)
        report[start] = kind
        if not code:
            return match[0]
        original = match[0].replace('void body_', 'void original_', 1)
        function = ''
        if kind == 'leaf':
            function = f"""
static void leaf_0x{address}(sc3::decomp::Memory &memory, R5900Context &cpu)
{{
{code}
}}
"""
            code = f'leaf_0x{address}'
        return f"""{original}
{function}
static void body_0x{address}(uint8_t *rdram, R5900Context *ctx, Runtime *rt, uint32_t entry)
{{
    sc3::decomp::run(0x{address}u, rdram, ctx, rt, entry, original_0x{address}, {code});
}}"""

    return '#include "sc3_decomp.h"\n' + BODY.sub(replace, source)


def generate(folder, out, sources):
    table = (folder / 'sc3_table.cpp').read_text(encoding='utf-8')
    ranges = {int(a, 16): int(b, 16) for a, b in RANGE.findall(table)}
    if not ranges or table.count(', resume_0x') != len(ranges):
        raise ValueError('incomplete BozoEngine resume table')
    externals = {int(x, 16) for x in re.findall(r'\{0x([0-9a-f]+)u, \d+u\}', table)}
    report = {}
    out.mkdir(parents=True, exist_ok=True)
    for path in sources:
        result = convert(path.read_text(encoding='utf-8'), ranges, externals, report)
        (out / path.name).write_text(result, encoding='utf-8')
    if report.keys() != ranges.keys():
        raise ValueError(f'missing bodies: {len(ranges.keys() - report.keys())}')
    lines = [f'0x{a:08x} 0x{ranges[a]:08x} {report[a]}\n' for a in sorted(report)]
    (out / 'coverage.txt').write_text(''.join(lines), encoding='utf-8')
    print(f'SC3 decomp: {len(report)} bodies, {dict(Counter(report.values()))}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('sources', type=Path, nargs='+')
    args = parser.parse_args()
    generate(args.folder, args.out, args.sources)
