#!/usr/bin/env python3
"""The library functions that would stop a program: called from outside the replaced sections (D3D, DSOUND, XPP) and in
none of its generated HLE tables (an entry with a replacement, or one that runs the library's own code). Reads the
tables as tools/gen_aux_tables.py wrote them, so it is right after a generation. Names and addresses only.
(From the DOA port's tools/uncovered.py, given its folders instead of the DOA project's.)

Usage: python -I project/tools/uncovered.py <tables folder> <xbe name> <census.json> <symbols.json>
  e.g. loader/src/games/tenchu T3JP work/census_T3JP.json work/symbols_T3JP.json
       loader/src/games/ngb x21 work/census_x21.json work/symbols_x21.json (a folder of one program's own tables)
"""
import json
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


def main():
    if len(sys.argv) != 5:
        raise SystemExit(__doc__)
    tables, name, census_path, symbols_path = sys.argv[1:]
    covered = covered_by(tables, name)
    if not covered:
        raise SystemExit('no tables for %s in %s' % (name, tables))
    names = {s['addr']: s['name'] for s in json.load(open(symbols_path, encoding='utf-8')) if s['kind'] == 'FUN'}
    census = json.load(open(census_path, encoding='utf-8'))
    called = left = 0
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
    print('%s: %d library functions called from outside D3D / DSOUND / XPP, %d not covered (%d table entries)'
          % (name, called, left, len(covered)))


if __name__ == '__main__':
    main()
