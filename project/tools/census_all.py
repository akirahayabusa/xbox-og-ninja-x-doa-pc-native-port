#!/usr/bin/env python3
"""The census of every program of program_list.py's list: for each, xbe_census.py (its calls into the library
sections) and uncovered.py (the library functions it reaches that no table covers, with where from), all from the
list, so no program is left out by hand (docs/41 §3). A program with no tables to check it against is an error.

Which tables a program has: its profile's (loader/src/build_profile.h, games/*/profiles.h): the table name a profile
names (a program of tools/gen_aux_tables.py's GROUPS: its tables folder, function list and symbols), or, built with
ngb_family(), x2.1's own tables (games/ngb): the libraries and section layout x2.1's byte for byte, so x2.1's function
list and symbols hold for it. A profile that hooks no section ({nullptr}: Dead or Alive's boot program, XAPI only) has
nothing to cover: listed with its sections, an error if one of them is a library's.

xbe_census.py's fourth argument (route A's function list, which only sorts its special-instruction report into trusted and
untrusted functions) is census_no_route_a.json, an empty list: only named functions count as trusted there; the calls
into the library sections, all this needs, do not depend on it.

Writes <out>/census_<tag>.json and .txt, <out>/uncovered_<tag>.txt, and prints one line a program and the totals.
Reads only (the xbes, the tables, the work dirs' function lists and symbols).

Usage: python -I project/tools/census_all.py <programs.tsv> <port work dir> <DOA port work dir> <loader/src> <out dir>
"""
import os
import re
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, 'tools'))
import gen_aux_tables  # noqa: E402  (GROUPS: the programs, their xbes and work files)

LIBRARY_SECTIONS = {'D3D', 'DSOUND', 'XPP', 'XONLINE', 'XNET', 'D3DX', 'XGRPH', 'XACTENG'}


def profiles(src):
    """{profile: (hooked sections, table name or None, built with ngb_family)} from the loader's profile headers"""
    out = {}
    files = [os.path.join(src, 'build_profile.h')] + [os.path.join(src, 'games', g, 'profiles.h') for g in os.listdir(os.path.join(src, 'games'))]
    for path in files:
        if not os.path.exists(path): continue
        text = open(path, encoding='utf-8').read()
        for m in re.finditer(r'inline const BuildProfile (kProfile\w+) = (.*?);\n', text, re.S):
            body = m.group(2)
            if body.lstrip().startswith('ngb_family'):
                out[m.group(1)] = (['D3D', 'DSOUND', 'XPP'], None, True)
                continue
            secs = re.search(r'\{((?:"\w+", )*)nullptr\}', body)
            names = [q for q in re.findall(r'"([^"]+)"', body)]
            out[m.group(1)] = (re.findall(r'"(\w+)"', secs.group(1)) if secs else None, names, False)
    return out


def xbe_sections(path):
    d = open(path, 'rb').read()
    base = struct.unpack_from('<I', d, 0x104)[0]
    n = struct.unpack_from('<I', d, 0x11C)[0]
    sh = struct.unpack_from('<I', d, 0x120)[0] - base
    return [d[struct.unpack_from('<I', d, sh + i * 56 + 20)[0] - base:].split(b'\0')[0].decode('ascii', 'replace') for i in range(n)]


def main(argv):
    if len(argv) != 5: sys.exit(__doc__)
    tsv, port_work, doa_work, src, out = argv
    os.makedirs(out, exist_ok=True)
    rows = [l.rstrip('\n').split('\t') for l in open(tsv, encoding='utf-8') if l.strip()]
    prof = profiles(src)
    # every group program by its name in the tables: (tables folder, the name, function list, symbols)
    by_name = {}
    for g in gen_aux_tables.GROUPS:
        work = doa_work if g.work == 'doa' else port_work
        for x in g.programs:
            by_name[x] = (os.path.join(src, g.out), x, g.work_file(work, 'functions_%s.csv', x), g.work_file(work, 'symbols_%s.json', x))
    x21 = (os.path.join(src, 'games', 'ngb'), 'x21', os.path.join(port_work, 'functions_x21.csv'),
           os.path.join(port_work, 'symbols_x21.json'))
    py = sys.executable
    errors, total = [], 0
    for tag, profile, need, file, sha, path, stub in rows:
        if profile not in prof:
            errors.append('%s: profile %s not found in the loader\'s profile headers' % (tag, profile)); continue
        hooked, names, family = prof[profile]
        if family: entry = x21
        elif hooked == []:
            lib = sorted(set(xbe_sections(path)) & LIBRARY_SECTIONS)
            print('%-34s no hooked section (sections: %s)' % (tag, ' '.join(xbe_sections(path))))
            if lib: errors.append('%s: hooks no section but has library sections %s' % (tag, ' '.join(lib)))
            continue
        else: entry = next((by_name[q] for q in names if q in by_name), None)
        if not entry:
            errors.append('%s (%s, %s): its profile names no tables of tools/gen_aux_tables.py' % (tag, profile, path))
            continue
        tables, name, funcs, syms = entry
        for f in (funcs, syms):
            if not os.path.exists(f): errors.append('%s: %s missing' % (tag, f))
        if not os.path.exists(funcs) or not os.path.exists(syms): continue
        cj, ct = os.path.join(out, 'census_%s.json' % tag), os.path.join(out, 'census_%s.txt' % tag)
        with open(ct, 'w', encoding='utf-8') as f:
            r = subprocess.run([py, '-I', os.path.join(HERE, 'xbe_census.py'), path, funcs, cj, os.path.join(HERE, 'census_no_route_a.json')],
                               stdout=f, stderr=subprocess.STDOUT)
        if r.returncode:
            errors.append('%s: xbe_census.py failed (%s)' % (tag, ct)); continue
        ut = os.path.join(out, 'uncovered_%s.txt' % tag)
        r = subprocess.run([py, '-I', os.path.join(HERE, 'uncovered.py'), tables, name, cj, syms, path],
                           capture_output=True, text=True)
        open(ut, 'w', encoding='utf-8').write(r.stdout + r.stderr)
        if r.returncode:
            errors.append('%s: uncovered.py failed (%s)' % (tag, ut)); continue
        last = [l for l in r.stdout.splitlines() if 'not covered' in l]
        n = int(last[-1].split(' not covered')[0].rsplit(',', 1)[1]) if last else -1
        total += max(n, 0)
        print('%-34s %-28s %s' % (tag, '%s/%s' % (os.path.relpath(tables, src), name), last[-1] if last else 'no summary line'))
    print('%d programs, %d functions not covered in all' % (len(rows), total))
    for e in errors: print('ERROR ' + e, file=sys.stderr)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
