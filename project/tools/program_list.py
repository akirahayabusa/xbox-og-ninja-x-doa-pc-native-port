#!/usr/bin/env python3
"""Every program the port knows (shared/known_xbes.inc, by SHA-256) and where this machine has it: the list the
census (xbe_census.py, uncovered.py) and the hooks-dump A/B take their programs from, so none is left out by hand
(docs/41 §3: the Xbox Live dashboard was).

Hashes every .xbe under the given folders (copies under run\\ and build folders are skipped) and matches each known
entry to a file. A known program found nowhere is an error, unless another build of its profile (and file name) is
here (listed: the same tables) or the waiver file names its SHA-256 with a reason (a build not on this machine: a line
"<sha256> <reason>"). Programs the loader runs without a build profile (--force:
the Insignia Setup Assistant, nxdk, has no XDK libraries to replace) are not known entries and are listed apart,
with their sections, so a library section in one shows.

Output (tab separated, one program a line): tag, profile, need, file name on the disc, SHA-256, path, the stub to run
it with. Reads only; prints the problems to stderr and exits 1 when there are any.

Usage: python -I project/tools/program_list.py <known_xbes.inc> <out.tsv> [--waive <file>] [--extra <xbe>]... <folder>...
"""
import hashlib
import os
import re
import struct
import sys

X = re.compile(r'^X\("([0-9a-f]{64})", "([^"]+)", [^,]+, (\w+), (\w+)\)', re.M)
# The stub a profile's program runs with (the loader's stubs differ only in name and icon; the launcher's choice):
# first match of the profile's name, in order
STUBS = [('kProfileNg04', 'Ninja Gaiden.exe'), ('kProfileTenchu', 'Tenchu Return from Darkness.exe'),
         ('kProfileDoa1', 'Dead or Alive 1 Ultimate.exe'), ('kProfileDoa2', 'Dead or Alive 2 Ultimate.exe'),
         ('kProfileDoaBoot', 'Dead or Alive 2 Ultimate.exe'), ('kProfileDoaUpdater', 'Dead or Alive 2 Ultimate.exe'),
         ('kProfileDoa3', 'Dead or Alive 3.exe'), ('kProfileDoax', 'Dead or Alive Xtreme Beach Volleyball.exe'),
         ('kProfileNgb', 'Ninja Gaiden Black.exe'), ('kProfileNinja', 'Ninja Gaiden Black.exe'),
         ('kProfileXod', 'Ninja Gaiden Black.exe'), ('kProfileBlack', 'Ninja Gaiden Black.exe')]
LIBRARY_SECTIONS = {'D3D', 'DSOUND', 'XPP', 'XONLINE', 'XNET', 'D3DX', 'XGRPH', 'XACTENG'}
SKIP_DIRS = {'run', '.git', 'cache'}


# extract-xiso's media patch (shared/xbe_identity.h): put back before hashing, as the loader and the launcher do
XISO_MEDIA_PATCHED = b'\xE8\xCA\xFD\xFF\xFF\x85\xC0\xEB'


def sha256(path):
    """The program's identity (shared/xbe_identity.h): its SHA-256 with extract-xiso's changed byte put back"""
    with open(path, 'rb') as f:
        b = bytearray(f.read())
    i = b.find(XISO_MEDIA_PATCHED)
    while i >= 0:
        b[i + 7] = 0x7D
        i = b.find(XISO_MEDIA_PATCHED, i + 8)
    return hashlib.sha256(b).hexdigest()


def sections(path):
    d = open(path, 'rb').read()
    if d[:4] != b'XBEH': return None
    base = struct.unpack_from('<I', d, 0x104)[0]
    n = struct.unpack_from('<I', d, 0x11C)[0]
    sh = struct.unpack_from('<I', d, 0x120)[0] - base
    out = []
    for i in range(n):
        name_at = struct.unpack_from('<I', d, sh + i * 56 + 20)[0] - base
        out.append(d[name_at:d.index(b'\0', name_at)].decode('ascii', 'replace'))
    return out


def walk(folder):
    for root, dirs, files in os.walk(folder):
        # builds and their caches (the loader's re-signed copies), worktrees, test runs: copies, not the user's files
        dirs[:] = [x for x in dirs if x not in SKIP_DIRS and not x.startswith(('build', 'wt_', 'bin_', 'test_builds'))]
        for f in files:
            if f.lower().endswith('.xbe'): yield os.path.join(root, f)


def main(argv):
    if len(argv) < 3: sys.exit(__doc__)
    known_path, out_path, rest = argv[0], argv[1], argv[2:]
    waived, extra, folders = {}, [], []
    i = 0
    while i < len(rest):
        if rest[i] == '--waive':
            for line in open(rest[i + 1], encoding='utf-8'):
                if line.strip() and not line.startswith('#'):
                    sha, _, why = line.strip().partition(' ')
                    waived[sha.lower()] = why
            i += 2
        elif rest[i] == '--extra':
            extra.append(rest[i + 1]); i += 2
        else:
            folders.append(rest[i]); i += 1
    known = [m.groups() for m in X.finditer(open(known_path, encoding='utf-8').read())]
    by_sha = {}
    for sha, file, need, profile in known: by_sha.setdefault(sha, []).append((file, need, profile))
    found, others = {}, []
    for folder in folders:
        for path in walk(folder):
            s = sha256(path)
            if s in by_sha:  # the shortest path of the copies: the game folder's over a work folder's
                if s not in found or len(path) < len(found[s]): found[s] = path
            else: others.append((path, s))
    problems = []
    rows = []
    for sha, file, need, profile in known:
        stub = next((st for p, st in STUBS if profile.startswith(p)), None)
        if not stub: problems.append('no stub for %s (program_list.py STUBS)' % profile)
        path = found.get(sha)
        if not path:
            # another build of the same profile here: the same tables and the same loader path, the files differing
            # outside them (known_xbes.inc says how: certificates, signatures, a patched start-up byte)
            twin = next((found[s2] for s2, f2, n2, p2 in known if p2 == profile and f2.lower() == file.lower() and s2 in found), None)
            if twin: print('the same profile only: %s %s %s (here %s)' % (profile, file, sha[:16], twin))
            elif sha not in waived: problems.append('not found: %s %s %s %s' % (profile, need, file, sha))
            continue
        tag = '%s_%s' % (profile[len('kProfile'):], os.path.splitext(file)[0])
        rows.append((tag, profile, need, file, sha, os.path.abspath(path), stub or '?'))
    tags = {}
    for r in rows:
        tags[r[0]] = tags.get(r[0], 0) + 1
    seen = {}
    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        for r in rows:
            tag = r[0]
            if tags[tag] > 1:
                seen[tag] = seen.get(tag, 0) + 1
                tag = '%s_%d' % (tag, seen[tag])
            f.write('\t'.join((tag,) + r[1:]) + '\n')
    print('%d known entries, %d found here, %d waived, written to %s' % (len(known), len(rows),
          sum(1 for s, *_ in known if s in waived and s not in found), out_path))
    for sha, why in waived.items():
        if sha in found: problems.append('waived but found: %s (%s): take it out of the waiver' % (sha, found[sha]))
    unknown = {}
    for path, s in others + [(p, sha256(p)) for p in extra]:
        unknown.setdefault(s, []).append(path)
    for s, paths in sorted(unknown.items(), key=lambda kv: kv[1][0]):
        secs = sections(paths[0]) or []
        lib = sorted(set(secs) & LIBRARY_SECTIONS)
        print('not a known build: %s %s (%d copies); library sections: %s' % (s[:16], paths[0], len(paths), ' '.join(lib) or 'none'))
    for p in problems: print('ERROR ' + p, file=sys.stderr)
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
