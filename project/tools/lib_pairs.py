#!/usr/bin/env python3
"""Are two builds' library sections the same code at a shift? (Two discs of one game, the libraries linked at other
addresses.) Reads the two XBEs and their function tables (functions_<name>.csv: address,name,size,section,refs) only.

For each library section present in both (the sections named below):
  - the shift: the section's address in B minus in A;
  - functions on each side, and how many of A's have a function in B at A's address + the shift whose instructions are
    equal with the addresses masked (tools/x21_map.py's shape; calls and jumps as targets);
  - the code match (x21_map.CodeMap: pairs unique on both sides) agreeing with the shift, and any that do not;
  - the data the paired code refers to: every address operand of A against B's, by the section it is in, the shifts
    found (a data address is the same data only if all votes for it agree).
Prints a summary and the exceptions; exits 1 if a function does not match at the shift.

Usage: python -I project/tools/lib_pairs.py <a.xbe> <a.csv> <b.xbe> <b.csv>
"""
import collections
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'tools'))
import x21_map  # noqa: E402  (the repository's tools/: run with -I, so put there by hand)

LIBRARIES = ('D3D', 'D3DX', 'XGRPH', 'DSOUND', 'WMADEC', 'XMV', 'XONLINE', 'XNET', 'XPP', 'DOLBY')


def section_of(secs, a):
    for name, va, rs, ra in secs:
        if va <= a < va + rs:
            return name
    return None


def main():
    if len(sys.argv) != 5:
        raise SystemExit(__doc__)
    xa, ca, xb, cb = sys.argv[1:]
    m = x21_map.CodeMap(xa, ca, xb, cb, sections=LIBRARIES)
    secs_a, secs_b = m.x21[1], m.x2[1]
    va_b = {name: va for name, va, rs, ra in secs_b}
    shift = {name: va_b[name] - va for name, va, rs, ra in secs_a if name in va_b}
    import csv
    fb = {}
    for r in csv.DictReader(open(cb, encoding='utf-8')):
        if r['section'] in LIBRARIES:
            fb[int(r['address'], 16)] = (int(r['size']), r['section'])
    bad = 0
    print('%-8s %8s %6s %6s %8s %8s %s' % ('section', 'shift', 'A', 'B', 'same@+s', 'unique', 'unique not at +s'))
    for sec in LIBRARIES:
        if sec not in shift:
            continue
        s = shift[sec]
        fa = [(a, size) for a, size, q in m.funcs21 if q == sec]
        nb = sum(1 for v in fb.values() if v[1] == sec)
        same, off = 0, []
        for a, size in fa:
            b = fb.get(a + s)
            if b and b[0] == size and x21_map._shape(x21_map._insns(m.x21, a, size)) == x21_map._shape(x21_map._insns(m.x2, a + s, size)):
                same += 1
            else:
                off.append(a)
        uniq = [(a, b) for a, b in m.pairs.items() if section_of(secs_a, a) == sec]
        wrong = [(a, b) for a, b in uniq if b - a != s]
        bad += len(off) + len(wrong)
        print('%-8s %+8x %6d %6d %8d %8d %s' % (sec, s, len(fa), nb, same, len(uniq), ' '.join('%x->%x' % p for p in wrong[:6]) or '-'))
        for a in off[:12]:
            print('    no match at the shift: A 0x%08x (size %d)' % (a, dict(fa)[a]))
    # the data the paired code refers to, by the section it is in
    shifts = collections.defaultdict(collections.Counter)
    split = []
    for a, votes in m.votes.items():
        sa = section_of(secs_a, a)
        if len(votes) > 1:
            split.append((a, dict(votes)))
            continue
        (b, n), = votes.items()
        shifts[sa][b - a] += 1
    print('\ndata referred to by paired code: section of A, shift (B - A) x addresses')
    for sec, c in sorted(shifts.items(), key=lambda t: str(t[0])):
        print('  %-8s %s' % (sec, ', '.join('%+x x%d' % kv for kv in c.most_common())))
    print('addresses whose votes disagree: %d %s' % (len(split), ' '.join('%x' % a for a, v in split[:8])))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
