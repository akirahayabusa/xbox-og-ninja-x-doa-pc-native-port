#!/usr/bin/env python3
"""The stops the library's own code can reach: from every function of a hooked section that runs natively (the loader
leaves the library's code in place), along its direct calls and jumps through other such functions, to the functions
that stop on their first call. The census (uncovered.py) sees the calls from outside the hooked sections; this sees
the ones from inside, which it cannot.

What each function is comes from the loader itself: its --hooks-dump (one line a function of the hooked sections, in
address order: H / O replaced, N run natively, S / I stop). A function's code is disassembled (capstone) from its start
to its last ret / jmp / int3 that no branch of it goes past (a jump table's jmp goes on), within the room up to the
next listed function. What lies after that end, before the next listed function, is code the function list does not
have (adjustor thunks, small helpers) or data: the loader leaves it as it is, so each piece of code there that
something can come to (an E8 / E9 rel32 anywhere in the file lands on its start, or an aligned 32-bit value holds it)
is a root too ("U").

Per program:
  direct    a stop called or jumped to by a natively run function reached from a root, with the chain
  address   a stop whose start address a natively run function holds as an immediate or displacement (a callback or
            vtable it passes or stores: reached indirectly, which the walk cannot follow)
  indirect  call / jmp through a register or memory in a natively run function: targets unknown, listed by site
            (one through the kernel import table is marked so and not counted)
Every natively run function and every such piece is a root (the game or a library outside the hooked sections may
call it; "called from outside" counts the E8 / E9 rel32 sites outside the hooked sections that land on it, a byte
sweep: leads, not proof). What it lists are leads to read against the disassembly, not proof that a stop is reached.

Usage:
  python -I project/tools/stop_reach.py <xbe> <hooks dump>                        one program, the full report
  python -I project/tools/stop_reach.py --all <programs.tsv> <hooks A/B dir> <side> <out dir>
      every program of program_list.py's list, from hooks_ab.ps1's run folders (<side>_<tag>: old or new): a report a
      program in <out dir> and one summary line each
Reads only.
"""
import bisect
import os
import struct
import sys

import capstone
from capstone import x86

REPLACED, NATIVE, STOP = 'HO', 'N', 'SI'


class Xbe:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        base = struct.unpack_from('<I', self.data, 0x104)[0]
        count, headers = struct.unpack_from('<II', self.data, 0x11C)
        self.sections = []
        for i in range(count):
            _, va, vsize, raw, rsize, name = struct.unpack_from('<IIIIII', self.data, headers - base + i * 56)
            n = self.data[name - base:self.data.index(b'\0', name - base)].decode('ascii', 'replace')
            self.sections.append((n, va, vsize, raw, rsize))
        # the kernel import table: its address XOR-encoded with the retail or the debug key, entries up to a zero
        raw_thunk, self.thunks = struct.unpack_from('<I', self.data, 0x158)[0], (0, 0)
        for key in (0x5B6D40B6, 0xEFB1F152):
            t = raw_thunk ^ key
            if self.section(t):
                n = 0
                while struct.unpack_from('<I', self.read(t + 4 * n, 4) or b'\0' * 4)[0]:
                    n += 1
                self.thunks = (t, t + 4 * n)
                break

    def section(self, va):
        for s in self.sections:
            if s[1] <= va < s[1] + s[2]:
                return s
        return None

    def read(self, va, n):
        s = self.section(va)
        if not s:
            return b''
        off = va - s[1]
        return self.data[s[3] + off:s[3] + min(off + n, s[4])]


class Program:
    def __init__(self, xbe, dump):
        self.xbe = Xbe(xbe)
        self.kind, self.name = {}, {}
        for line in open(dump, encoding='utf-8', errors='replace'):
            f = line.split()
            if len(f) >= 3 and len(f[0]) == 8:
                a = int(f[0], 16)
                self.kind[a], self.name[a] = f[1], f[2]
        self.order = sorted(a for a in self.kind if self.kind[a] != 'O')
        self.end = {}
        for i, a in enumerate(self.order):
            s = self.xbe.section(a)
            e = s[1] + s[2] if s else a
            if i + 1 < len(self.order) and self.order[i + 1] < e:
                e = self.order[i + 1]
            self.end[a] = e
        self.hooked = {s[0] for s in (self.xbe.section(a) for a in self.order) if s}
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.cs.detail = True

    def owner(self, va):
        i = bisect.bisect_right(self.order, va) - 1
        if i >= 0 and va < self.end[self.order[i]]:
            return self.order[i]
        return None

    def label(self, a):
        if a in self.kind:
            return '0x%08X %s %s' % (a, self.kind[a], self.name[a])
        return '0x%08X U (not in the list, after %s)' % (a, self.name.get(self.owner(a), '?'))

    def scan(self, a, limit):
        """(direct targets, held addresses, indirect sites, end) of the code at a: up to its last ret / jmp / int3 that
        no branch of it goes past, or limit"""
        direct, held, indirect = [], [], []
        far, end = a, a
        for ins in self.cs.disasm(self.xbe.read(a, limit - a), a):
            end = ins.address + ins.size
            is_branch = ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP)
            for op in ins.operands:
                if op.type == x86.X86_OP_IMM:
                    v = op.imm & 0xFFFFFFFF
                    if is_branch:
                        direct.append((ins.address, ins.mnemonic, v))
                        if ins.group(capstone.CS_GRP_JUMP) and a <= v < limit:
                            far = max(far, v)
                    elif v in self.kind:
                        held.append((ins.address, v))
                elif op.type == x86.X86_OP_MEM:
                    if op.mem.disp & 0xFFFFFFFF in self.kind and not op.mem.base and not op.mem.index:
                        held.append((ins.address, op.mem.disp & 0xFFFFFFFF))
                    if is_branch:
                        k = self.xbe.thunks
                        kernel = not op.mem.base and not op.mem.index and k[0] <= op.mem.disp < k[1]
                        text = ins.mnemonic + ' ' + ins.op_str + (' (kernel import)' if kernel else '')
                        indirect.append((ins.address, text))
                elif op.type == x86.X86_OP_REG and is_branch:
                    indirect.append((ins.address, ins.mnemonic + ' ' + ins.op_str))
            switch = ins.mnemonic == 'jmp' and any(o.type == x86.X86_OP_MEM and o.mem.index for o in ins.operands)
            if ins.mnemonic in ('ret', 'retn', 'jmp', 'int3') and not switch and end > far:
                break  # (a jump table's jmp [reg*4+table] goes on to its cases)
        return direct, held, indirect, end

    def referenced(self):
        """every start address something can come to: E8 / E9 rel32 targets anywhere in the file, and aligned 32-bit
        values of the loaded sections (vtables, callbacks)"""
        out = set()
        for _, va, _, raw, rsize in self.xbe.sections:
            d = self.xbe.data[raw:raw + rsize]
            for op in (b'\xE8', b'\xE9'):
                i = d.find(op)
                while i != -1 and i + 5 <= len(d):
                    out.add((va + i + 5 + struct.unpack_from('<i', d, i + 1)[0]) & 0xFFFFFFFF)
                    i = d.find(op, i + 1)
            out.update(struct.unpack_from('<%dI' % (len(d) // 4), d))
        return out

    def pieces(self):
        """{start: limit} of the code the loader leaves as it is: the natively run functions, and the pieces of code
        after a function's end, before the next listed one, that something can come to (not in the function list:
        the loader does not touch them)"""
        out = {a: self.end[a] for a in self.order if self.kind[a] in NATIVE}
        refs = self.referenced()
        for f in self.order:
            s = self.xbe.section(f)
            limit = min(self.end[f], s[1] + s[4])  # the section's data, not its zero fill
            p = self.scan(f, limit)[3]
            while p < limit:
                while p < limit and self.xbe.read(p, 1) in (b'\xcc', b'\x90', b'\x00'):
                    p += 1  # padding
                if p >= limit:
                    break
                e = self.scan(p, limit)[3]
                if e <= p:
                    break  # not code: data up to the next listed function
                if p in refs:
                    out[p] = limit
                p = e
        return out

    def target(self, t, pieces, starts):
        """what a branch to t lands in: (listed function or piece start, kind)"""
        i = bisect.bisect_right(starts, t) - 1
        if i >= 0 and starts[i] not in self.kind and t < self.scan(starts[i], pieces[starts[i]])[3]:
            return starts[i], 'U'
        o = self.owner(t)
        return (o, self.kind[o]) if o is not None else (None, None)

    def walk(self):
        pieces = self.pieces()
        starts = sorted(pieces)
        direct, address, indirect = {}, {}, []
        for a in starts:
            d, h, ind, end = self.scan(a, pieces[a])
            for site, mn, t in d:
                o, k = self.target(t, pieces, starts)
                if o is None or o == a or k not in STOP:
                    continue  # outside the hooked sections, its own body, or code that is replaced or runs
                direct.setdefault(o, []).append((a, site, mn, t != o))
            for site, v in h:
                if self.kind[v] in STOP:
                    address.setdefault(v, []).append((a, site))
            indirect += [(a, site, text) for site, text in ind]
        indirect.sort(key=lambda x: x[2].endswith('(kernel import)'))
        return starts, direct, address, indirect

    def outside_callers(self, starts):
        """{piece: number of E8 / E9 rel32 sites outside the hooked sections landing on its start}"""
        want, out = set(starts), {}
        for n, va, vsize, raw, rsize in self.xbe.sections:
            if n in self.hooked:
                continue
            d = self.xbe.data[raw:raw + rsize]
            for op in (b'\xE8', b'\xE9'):
                i = d.find(op)
                while i != -1 and i + 5 <= len(d):
                    t = (va + i + 5 + struct.unpack_from('<i', d, i + 1)[0]) & 0xFFFFFFFF
                    if t in want:
                        out[t] = out.get(t, 0) + 1
                    i = d.find(op, i + 1)
        return out


def report(prog, out):
    starts, direct, address, indirect = prog.walk()
    natives = [a for a in starts if a in prog.kind]
    unlisted = [a for a in starts if a not in prog.kind]
    outside = prog.outside_callers(starts)
    w = out.write
    w('%d functions in the hooked sections (%s): %d replaced, %d run natively, %d stop; %d pieces of code not in the '
      'list\n' % (len(prog.order), ' '.join(sorted(prog.hooked)), sum(prog.kind[a] in REPLACED for a in prog.order),
                  len(natives), sum(prog.kind[a] in STOP for a in prog.order), len(unlisted)))
    w('\n== code that runs as it is (roots): natively run functions, then code not in the function list; with the\n'
      '   direct call sites outside the hooked sections that land on each\n')
    for a in starts:
        w('  %s  called from outside: %d\n' % (prog.label(a), outside.get(a, 0)))
    w('\n== direct: stops that code calls or jumps to (%d)\n' % len(direct))
    for s in sorted(direct):
        w('  %s\n' % prog.label(s))
        for a, site, mn, mid in direct[s]:
            into = ' (into its body, not its start)' if mid else ''
            w('      %s at 0x%08X from %s%s\n' % (mn, site, prog.label(a), into))
    w('\n== address: stops whose start that code holds (%d)\n' % len(address))
    for s in sorted(address):
        w('  %s\n' % prog.label(s))
        for a, site in address[s]:
            w('      at 0x%08X in %s\n' % (site, prog.label(a)))
    w('\n== indirect: calls and jumps through a register or memory in that code (%d sites)\n' % len(indirect))
    for a, site, text in indirect:
        w('  0x%08X %-36s in %s\n' % (site, text, prog.label(a)))
    unknown = sum(not t.endswith('(kernel import)') for _, _, t in indirect)
    return len(natives), len(unlisted), len(direct), len(address), unknown


def main(argv):
    if len(argv) == 2:
        report(Program(*argv), sys.stdout)
        return 0
    if len(argv) != 5 or argv[0] != '--all':
        sys.exit(__doc__)
    tsv, ab, side, out = argv[1:]
    os.makedirs(out, exist_ok=True)
    errors, totals = [], [0, 0, 0, 0, 0]
    print('%-34s %7s %8s %6s %7s %8s' % ('program', 'native', 'unlisted', 'direct', 'address', 'indirect'))
    for line in open(tsv, encoding='utf-8'):
        f = line.rstrip('\n').split('\t')
        if len(f) < 6:
            continue
        tag, path = f[0], f[5]
        d = os.path.join(ab, '%s_%s' % (side, tag))
        dump = next((p for p in (os.path.join(d, x) for x in ('hooks.first.txt', 'hooks.txt')) if os.path.exists(p)),
                    None)
        if not dump or os.path.getsize(dump) == 0:
            print('%-34s no hooks dump (no hooked section, or the run failed)' % tag)
            if not dump:
                errors.append('%s: no hooks dump in %s' % (tag, d))
            continue
        with open(os.path.join(out, 'stop_reach_%s.txt' % tag), 'w', encoding='utf-8') as o:
            r = report(Program(path, dump), o)
        for i, v in enumerate(r):
            totals[i] += v
        print('%-34s %7d %8d %6d %7d %8d' % (tag, *r))
    print('%-34s %7d %8d %6d %7d %8d' % ('all', *totals))
    for e in errors:
        print('ERROR ' + e, file=sys.stderr)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
