#!/usr/bin/env python3
"""The library functions that would stop a program: called from outside the replaced sections (D3D, DSOUND, XPP) and in
none of its generated HLE tables (an entry with a replacement, or one that runs the library's own code). Reads the
tables as tools/gen_aux_tables.py wrote them, so it is right after a generation. Names and addresses only.
(From the DOA port's tools/uncovered.py, given its folders instead of the DOA project's.)

Usage: python -I project/tools/uncovered.py <tables folder> <xbe name> <census.json> <symbols.json>
  e.g. loader/src/games/tenchu T3JP work/census_T3JP.json work/symbols_T3JP.json
"""
import json
import os
import re
import sys

REPLACED = ('D3D', 'DSOUND', 'XPP')


def covered_by(tables, name):
    """{address: name} of every entry of the program's lists in <tables>/*_tables.inc"""
    covered = {}
    for f in sorted(os.listdir(tables)):
        if not f.endswith('_tables.inc'):
            continue
        inside = False
        for line in open(os.path.join(tables, f), encoding='utf-8'):
            if line.startswith('static const'):
                inside = re.search(r'kAux\w*?%s\[\]' % name, line) is not None
            elif line.startswith('};'):
                inside = False
            elif inside:
                m = re.match(r'\s*\{(0x[0-9a-fA-F]+)u?, "([^"]*)"', line)
                if m:
                    covered[int(m[1], 16)] = m[2]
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
