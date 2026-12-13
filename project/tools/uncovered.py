#!/usr/bin/env python3
"""The library functions that would stop a program: called from outside the replaced sections (D3D, DSOUND, XPP) and in
none of its generated HLE tables (an entry with a replacement, or one that runs the library's own code). Reads the
tables as tools/gen_aux_tables.py wrote them, so it is right after a generation. Names and addresses only.
(From the DOA port's tools/uncovered.py, given its folders instead of the DOA project's.)

With the program's xbe as a fifth argument, each function not covered also gets where it is reached from: every direct
call / jmp (E8 / E9 rel32) and every absolute reference (a vtable or function pointer: reached indirectly, which this
sweep can see but not follow), with the section each is in. A byte sweep: data that looks like either is listed too,
so a site is a lead to read, not a proof.

Usage: python -I project/tools/uncovered.py <tables folder> <xbe name> <census.json> <symbols.json> [<xbe>]
  e.g. loader/src/games/tenchu T3JP work/census_T3JP.json work/symbols_T3JP.json
       loader/src/games/ngb x21 work/census_x21.json work/symbols_x21.json (a folder of one program's own tables)
"""
import json
import struct
import os
import re
import sys

REPLACED = ('D3D', 'DSOUND', 'XPP')


ROW = re.compile(r'\s*(?:\{(0x[0-9a-fA-F]+)u?, "([^"]*)"|HN?\((0x[0-9a-fA-F]+), (?:"([^"]*)"|(\w+)))')


def row(line):
    """(address, name) of an HLE table row: {0x...u, "name", ...} or the H(0x..., fn, ...) / HN(0x..., "name", ...)
    macros of a program's own tables; a function list's {0x...u, 123u, "name"} is not one"""
    m = ROW.match(line)
    if not m:
        return None
    if m[1]:
        return int(m[1], 16), m[2]
    return int(m[3], 16), m[4] or m[5]


def covered_by(tables, name):
    """{address: name} of every entry of the program's lists: its kAux...<name>[] lists in <tables>/*_tables.inc when the
    folder has them (the generated tables of bundled programs), else every row of the folder's own tables (*_table.inc,
    *_rows.inc and the rows written in its .cpp files, e.g. games/ngb for Ninja Gaiden Black's main program)"""
    covered = {}
    files = sorted(os.listdir(tables))
    for f in files:
        if not f.endswith('_tables.inc'):
            continue
        inside = False
        for line in open(os.path.join(tables, f), encoding='utf-8'):
            if line.startswith('static const'):
                inside = re.search(r'kAux\w*?%s\[\]' % name, line) is not None
            elif line.startswith('};'):
                inside = False
            elif inside and row(line):
                a, n = row(line)
                covered[a] = n
    if covered or any(f.endswith('_tables.inc') for f in files):
        return covered
    for f in files:
        if f.endswith(('_table.inc', '_rows.inc', '.cpp')):
            for line in open(os.path.join(tables, f), encoding='utf-8'):
                r = row(line)
                if r:
                    covered[r[0]] = r[1]
    return covered


def sections(xbe):
    """[(name, va, raw bytes)] of an xbe's sections"""
    d = open(xbe, 'rb').read()
    base = struct.unpack_from('<I', d, 0x104)[0]
    n = struct.unpack_from('<I', d, 0x11C)[0]
    hdr = struct.unpack_from('<I', d, 0x120)[0] - base
    out = []
    for i in range(n):
        _, va, _, raw, size, name_at = struct.unpack_from('<IIIIII', d, hdr + i * 56)
        name_at -= base
        out.append((d[name_at:d.index(b'\0', name_at)].decode(), va, d[raw:raw + size]))
    return out


def reached_from(secs, targets):
    """{target: ['<section> <address> call|jmp|ref', ...]} for the addresses in targets"""
    found = {t: [] for t in targets}
    for sname, va, data in secs:
        for i in range(len(data) - 4):
            if data[i] in (0xE8, 0xE9):
                t = (va + i + 5 + struct.unpack_from('<i', data, i + 1)[0]) & 0xFFFFFFFF
                if t in found:
                    found[t].append('%s %08x %s' % (sname, va + i, 'call' if data[i] == 0xE8 else 'jmp'))
            t = struct.unpack_from('<I', data, i)[0]
            if t in found:
                found[t].append('%s %08x ref' % (sname, va + i))
    return found


def main():
    if len(sys.argv) not in (5, 6):
        raise SystemExit(__doc__)
    tables, name, census_path, symbols_path = sys.argv[1:5]
    xbe = sys.argv[5] if len(sys.argv) == 6 else None
    covered = covered_by(tables, name)
    if not covered:
        raise SystemExit('no tables for %s in %s' % (name, tables))
    names = {s['addr']: s['name'] for s in json.load(open(symbols_path, encoding='utf-8')) if s['kind'] == 'FUN'}
    census = json.load(open(census_path, encoding='utf-8'))
    called = left = 0
    missing = []
    for e in sorted(census['lib_calls'], key=lambda e: (e['section'], e['target'])):
        if e['section'] not in REPLACED:
            continue
        callers = {c: k for c, k in e['callers'].items() if c not in REPLACED}
        if not callers:
            continue
        called += 1
        a = int(e['target'], 16)
        if a not in covered:
            left += 1
            print('  %-7s 0x%08x  %-40s %s' % (e['section'], a, names.get(a, '-'), callers))
            missing.append(a)
    if xbe and missing:
        for a, sites in reached_from(sections(xbe), missing).items():
            print('    0x%08x reached from: %s' % (a, ', '.join(sites) or 'nothing found'))
    print('%s: %d library functions called from outside D3D / DSOUND / XPP, %d not covered (%d table entries)'
          % (name, called, left, len(covered)))


if __name__ == '__main__':
    main()
