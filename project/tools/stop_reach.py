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
call it; "called from outside" counts the rel32 branch sites outside the hooked sections that land on it).

How each root can be come to (Reach.why), up its callers and the tables holding its address (rel32 branches; 32-bit
copies of the address, decoded as the instruction holding them or as a table slot; up to two tables deep):
  reached   up to code outside the hooked sections (the game's, or a library's the loader leaves whole) through only
            code that runs as it is
  open      held in data that no code was found to read
  blocked   every way up ends at a replaced function (its body does not run), at a stop, at nothing, or at a table
            passed to a replaced function, or to a natively run one that calls nothing through a register or memory
            (it reads the table, it does not call what it holds). A table slot counts only for an instruction that
            passes the table's address, indexes it, or reads that slot (not one that stores into another field); a
            value in a run of numbers, a copy at an unaligned place in data, or one in code that no instruction has as
            its operand, is not an address.
With --all, the stops of every program are put together (unique.txt): one entry a distinct function, by its library's
version (the XBE's library table) and its code with the addresses left out (so the same library code moved to other
addresses is one entry), with the best status of its programs and one chain. These are static findings: "reached"
is a lead to read against the disassembly, "blocked" holds while the blocking functions stay replaced or stopped.

Usage:
  python -I project/tools/stop_reach.py <xbe> <hooks dump>                        one program, the full report
  python -I project/tools/stop_reach.py --all <programs.tsv> <hooks A/B dir> <side> <out dir>
      every program of program_list.py's list, from hooks_ab.ps1's run folders (<side>_<tag>: old or new): a report a
      program in <out dir> and one summary line each, and unique.txt; several A/B dirs can be given, separated by
      os.pathsep (";" on Windows), each program's taken from the first that has it
Reads only.
"""
import bisect
import hashlib
import os
import re
import struct
import sys

import capstone
from capstone import x86

REPLACED, NATIVE, STOP = 'HO', 'N', 'SI'
# sections of x86 code outside the hooked ones (the game's and the libraries' the loader leaves whole); every other
# section is data (the section flags do not tell: .rdata is marked executable as .text is)
CODE_SECTIONS = {'.text', 'D3DX', 'XGRPH', 'XNET', 'XONLINE', 'XACTENG', 'WMADEC', 'HANZI'}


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
        nlib, lib = struct.unpack_from('<II', self.data, 0x160)
        self.libs = {}
        for i in range(nlib):
            o = lib - base + i * 16
            name = self.data[o:o + 8].rstrip(b'\0').decode('ascii', 'replace')
            major, minor, build, flags = struct.unpack_from('<HHHH', self.data, o + 8)
            self.libs[name] = '%s %d.%d.%d qfe%d' % (name, major, minor, build, flags & 0x1FFF)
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

    def branch_sites(self):
        """(site, target, section) of every E8 / E9 rel32 call / jmp and 0F 8x rel32 jcc in the loaded sections:
        a byte sweep (data that looks like one is in it too)"""
        if not hasattr(self, '_branches'):
            self._branches = []
            for n, va, _, raw, rsize in self.sections:
                d = self.data[raw:raw + rsize]
                for op, size in ((b'\xE8', 5), (b'\xE9', 5)) + tuple((bytes((0x0F, c)), 6) for c in range(0x80, 0x90)):
                    i = d.find(op)
                    while i != -1 and i + size <= len(d):
                        t = (va + i + size + struct.unpack_from('<i', d, i + size - 4)[0]) & 0xFFFFFFFF
                        self._branches.append((va + i, t, n))
                        i = d.find(op, i + 1)
        return self._branches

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
        """every start address something can come to: rel32 branch targets anywhere in the file, and aligned 32-bit
        values of the loaded sections (vtables, callbacks)"""
        out = {t for _, t, _ in self.xbe.branch_sites()}
        for _, va, _, raw, rsize in self.xbe.sections:
            d = self.xbe.data[raw:raw + rsize]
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
                if p in refs and self.kind.get(p) not in tuple(REPLACED):  # (an O row there is replaced)
                    out[p] = limit
                p = e
        return out

    def library(self, a):
        """the XDK library (with its version) whose code a hooked section holds"""
        n = (self.xbe.section(a) or ('?',))[0]
        names = {'D3D': ('D3D8LTCG', 'D3D8'), 'DSOUND': ('DSOUND',), 'XPP': ('XAPILIB',)}.get(n, ())
        return next((self.xbe.libs[x] for x in names if x in self.xbe.libs), n)

    def fingerprint(self, a, limit=None):
        """a function's code (or a piece's, up to limit) with its addresses left out (any number from 0x1000 up): the
        same for the same library code wherever it lies, as in a build whose library sections are only moved"""
        s = self.xbe.section(a)
        end = self.scan(a, min(limit or self.end[a], s[1] + s[4]))[3]
        out = []
        for ins in self.cs.disasm(self.xbe.read(a, end - a), a):
            ops = re.sub(r'0x[0-9a-f]{4,}', 'A', ins.op_str)
            out.append(ins.mnemonic + ' ' + ops)
        return hashlib.sha256('\n'.join(out).encode()).hexdigest()[:16], end - a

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
        """{piece: number of rel32 branch sites outside the hooked sections landing on its start}"""
        want, out = set(starts), {}
        for _, t, n in self.xbe.branch_sites():
            if t in want and n not in self.hooked:
                out[t] = out.get(t, 0) + 1
        return out


class Reach:
    """how a piece of code that runs as it is can be come to: up its callers and the tables holding its address, to
    code outside the hooked sections (the game's, or a library's the loader leaves whole), or to nothing but replaced
    and stopped code"""

    def __init__(self, prog):
        self.p, self.calls = prog, {}
        self.pieces = prog.pieces()
        self.starts = sorted(self.pieces)
        self.piece_end = {a: prog.scan(a, self.pieces[a])[3] for a in self.starts if a not in prog.kind}
        self.real_end = {}
        for site, t, _ in prog.xbe.branch_sites():
            self.calls.setdefault(t, []).append(site)
        self.memo = {}

    def holders(self, value):
        """(address, section) of every 32-bit copy of value in the loaded sections"""
        x, b, out = self.p.xbe, struct.pack('<I', value), []
        for n, va, _, raw, rsize in x.sections:
            d = x.data[raw:raw + rsize]
            i = d.find(b)
            while i != -1:
                out.append((va + i, n))
                i = d.find(b, i + 1)
        return out

    def code_at(self, r):
        """what the code at r is: ('game', section) outside the hooked sections, or (kind, start) within them"""
        s = self.p.xbe.section(r)
        if s[0] not in self.p.hooked:
            return 'game', s[0]
        i = bisect.bisect_right(self.starts, r) - 1
        if i >= 0 and self.starts[i] in self.piece_end and r < self.piece_end[self.starts[i]]:
            return 'U', self.starts[i]
        o = self.p.owner(r)
        return (self.p.kind[o], o) if o is not None else ('?', r)

    def is_code(self, r):
        """r lies in code: a section of CODE_SECTIONS, or within a hooked section a function's or piece's code"""
        s = self.p.xbe.section(r)
        if not s:
            return False
        if s[0] not in self.p.hooked:
            return s[0] in CODE_SECTIONS and not self.in_table(r)
        kind, at = self.code_at(r)
        if kind == 'U':
            return True
        if kind == '?':
            return False
        if at not in self.real_end:
            sec = self.p.xbe.section(at)
            self.real_end[at] = self.p.scan(at, min(self.p.end[at], sec[1] + sec[4]))[3]
        return r < self.real_end[at]

    def in_table(self, r):
        """r is a slot of a table of code addresses in a code section (a small program's .text holds its constant
        data too): aligned, and a neighbouring slot holds an address of code as well"""
        if r % 4:
            return False
        for q in (r - 4, r + 4):
            v = struct.unpack('<I', self.p.xbe.read(q, 4) or b'\0' * 4)[0]
            s = self.p.xbe.section(v)
            if s and (s[0] in CODE_SECTIONS or s[0] in self.p.hooked):
                return True
        return False

    def instruction_at(self, h, value):
        """the instruction whose operand at h is value (an immediate or a displacement), or None"""
        for back in range(1, 8):
            for ins in self.p.cs.disasm(self.p.xbe.read(h - back, 16), h - back, 1):
                if ins.address < h and h + 4 <= ins.address + ins.size and any(
                        (op.type == x86.X86_OP_IMM and op.imm & 0xFFFFFFFF == value) or
                        (op.type == x86.X86_OP_MEM and op.mem.disp & 0xFFFFFFFF == value) for op in ins.operands):
                    return ins
        return None

    def passed_to(self, h, value):
        """the function the address held at h is passed to: the first call after its instruction, when that is
        within 12 instructions and goes to a function of the hooked sections ((kind, start) or None)"""
        ins = self.instruction_at(h, value)
        if ins is None:
            return None
        for n, nxt in enumerate(self.p.cs.disasm(self.p.xbe.read(ins.address, 96), ins.address)):
            if n > 12 or nxt.mnemonic in ('ret', 'jmp'):
                return None
            if nxt.mnemonic == 'call':
                op = nxt.operands[0]
                if op.type != x86.X86_OP_IMM:
                    return None
                t = op.imm & 0xFFFFFFFF
                return (self.p.kind[t], t) if t in self.p.kind else None
        return None

    def calls_through(self, a):
        """the calls / jmps through a register or memory (the kernel import table's left out) that the natively run
        function a, and the natively run functions it calls, make"""
        out, todo, seen = [], [a], set()
        while todo:
            f = todo.pop()
            if f in seen:
                continue
            seen.add(f)
            direct, _, indirect, _ = self.p.scan(f, self.p.end[f])
            out += [site for site, text in indirect if not text.endswith('(kernel import)')]
            todo += [t for _, _, t in direct if self.p.kind.get(t) in tuple(NATIVE)]
        return out

    def uses_slot(self, h, value, k):
        """the instruction holding value at h comes to the slot 4 * k bytes after it: it passes the address (an
        immediate: push, mov reg, lea), indexes from it ([value + reg]), or (k 0) reads the slot itself; a store into
        [value] or a read of another slot does not"""
        for back in range(1, 8):
            for ins in self.p.cs.disasm(self.p.xbe.read(h - back, 16), h - back, 1):
                if not ins.address < h < ins.address + ins.size or ins.address + ins.size < h + 4:
                    continue
                for i, op in enumerate(ins.operands):
                    if op.type == x86.X86_OP_IMM and op.imm & 0xFFFFFFFF == value:
                        return True
                    if op.type == x86.X86_OP_MEM and op.mem.disp & 0xFFFFFFFF == value:
                        if op.mem.base or op.mem.index:
                            return True
                        if ins.mnemonic == 'lea':
                            return True
                        written = i == 0 and ins.mnemonic.startswith(('mov', 'and', 'or', 'add', 'sub', 'inc', 'dec'))
                        return k == 0 and not written
        return False  # no instruction has it as an operand: the bytes of other instructions

    def number_run(self, h):
        """the value at h is one of a run of numbers (its neighbours differ from it by the same small step), not an
        address that happens to be the same"""
        v = [struct.unpack('<I', self.p.xbe.read(q, 4) or b'\0' * 4)[0] for q in (h - 4, h, h + 4)]
        return 0 < abs(v[1] - v[0]) <= 16 and v[1] - v[0] == v[2] - v[1]

    def refs_to(self, a, data_depth=0):
        """the code sites that come to a: calls / jmps, instructions holding it, and (through up to two tables) the
        code holding the start of a table that holds it; and the data holding it where no code was found"""
        sites, loose = [], []
        sites += [(c, 'call / jmp') for c in self.calls.get(a, [])]
        for h, sec in self.holders(a):
            if self.is_code(h):
                if self.instruction_at(h, a):  # (bytes of other instructions can read as the address)
                    sites.append((h, 'holds it'))
            elif sec != '.XTLID' and not h % 4:  # (.XTLID: the library's function numbers, which no code reads;
                # a table of addresses is aligned: an unaligned copy is the bytes of other values, as a float's)
                found = []
                for k in range(64):  # the table's start: the nearest slot at or before it that something holds
                    for h2, sec2 in self.holders(h - 4 * k):
                        if self.is_code(h2):
                            if not self.uses_slot(h2, h - 4 * k, k):
                                continue
                            found.append((h2, 'holds table 0x%X (slot +%d, at %s)' % (h - 4 * k, 4 * k, sec)))
                        elif data_depth < 2 and sec2 != '.XTLID' and not h2 % 4:
                            s2, _ = self.refs_to(h2, data_depth + 1)
                            found += [(c, w + ' <- table 0x%X (slot +%d, at %s)' % (h - 4 * k, 4 * k, sec))
                                      for c, w in s2]
                    if found:
                        break
                if found:
                    sites += found
                elif not self.number_run(h):
                    loose.append('%s 0x%X' % (sec, h))
        return sites, loose

    def why(self, a, depth=0, path=()):
        """('reached' / 'open' / 'blocked', [chains]) for the code starting at a"""
        if a in self.memo:
            return self.memo[a]
        if a in path or depth > 8:
            return 'blocked', ['(back to 0x%X)' % a]
        sites, loose = self.refs_to(a)
        reached, blocked = [], []
        open_ = ['0x%X held in data only: %s' % (a, ', '.join(loose))] if loose else []
        for r, how in sites:
            kind, at = self.code_at(r)
            step = '0x%X %s in %s' % (r, how, at if kind == 'game' else self.p.label(at))
            via = self.passed_to(r, int(how.split()[2], 16)) if kind == 'game' and how.startswith('holds table') \
                else None
            if via and via[0] in REPLACED:
                blocked.append(step + ': passed to %s, replaced (it does not call what the table holds)' %
                               self.p.label(via[1]))
            elif via and via[0] in NATIVE and not self.calls_through(via[1]):
                blocked.append(step + ': passed to %s, which runs natively and calls nothing through a register or '
                               'memory (it reads the table, it does not call what it holds)' % self.p.label(via[1]))
            elif kind == 'game':
                reached.append(step)
            elif kind in NATIVE + 'U':
                st, chains = self.why(at, depth + 1, path + (a,))
                (reached if st == 'reached' else open_ if st == 'open' else blocked).extend(
                    step + ' <- ' + c for c in chains[:2])
            else:
                blocked.append(step + ': ' + ('replaced, its body does not run' if kind in REPLACED else
                                              'stops on its first call' if kind in STOP else 'not code'))
        if not sites and not loose:
            blocked.append('0x%X: nothing calls it or holds its address' % a)
        r = ('reached', reached) if reached else ('open', open_) if open_ else ('blocked', blocked)
        if not path:
            self.memo[a] = r
        return r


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


RANK = {'reached': 0, 'open': 1, 'blocked': 2}


def collect(prog, tag, unique, indirect):
    """adds the program's stops (direct and address) to unique: {(library, code, size): [(tag, address, name, how,
    status, chain)]}, the status the best of its roots' (Reach.why): reached, open (held in data no code was found
    to read), blocked"""
    starts, direct, address, _ = prog.walk()
    reach = Reach(prog)
    for how, found in (('direct', direct), ('address', address)):
        for s, uses in found.items():
            best = None
            for root in sorted({u[0] for u in uses}):
                st, chains = reach.why(root)
                site = next(u[1] for u in uses if u[0] == root)
                chain = '0x%X in %s <- %s' % (site, prog.label(root), chains[0] if chains else '?')
                if best is None or RANK[st] < RANK[best[0]]:
                    best = (st, chain)
            key = (prog.library(s),) + prog.fingerprint(s)
            unique.setdefault(key, []).append((tag, s, prog.name[s], how) + best)
    # calls through a register or memory (not the kernel import table's): {(library, code of the root, offset):
    # [(tag, site, instruction, status of the root, chain)]}
    for root, site, text in prog.walk()[3]:
        if text.endswith('(kernel import)'):
            continue
        st, chains = reach.why(root)
        key = (prog.library(root), prog.fingerprint(root, reach.pieces[root])[0], site - root)
        indirect.setdefault(key, []).append((tag, site, text, prog.label(root), st, chains[0] if chains else '?'))


def write_unique(unique, out):
    """one entry a distinct function, grouped by library version, with its status and a chain; returns
    {library: [reached, open, blocked]}"""
    w = out.write
    by_lib, counts = {}, {}
    for key, seen in unique.items():
        by_lib.setdefault(key[0], []).append((key, seen))
    for lib in sorted(by_lib):
        c = counts[lib] = [0, 0, 0]
        entries = []
        for (_, fp, size), seen in by_lib[lib]:
            st, chain = min(((x[4], x[5]) for x in seen), key=lambda x: RANK[x[0]])
            c[RANK[st]] += 1
            entries.append((RANK[st], seen[0][1], fp, size, seen, st, chain))
        w('== %s: %d (reached %d, open %d, blocked %d)\n' % (lib, len(entries), *c))
        for _, _, fp, size, seen, st, chain in sorted(entries):
            names = sorted({x[2] for x in seen})
            w('  [%s] %s (code %s, 0x%X bytes), %s, in %d programs\n' % (st, ' / '.join(names), fp, size,
              ' + '.join(sorted({x[3] for x in seen})), len({x[0] for x in seen})))
            w('      e.g. %s\n' % chain)
            for tag, a, _, how, st2, _ in sorted(seen):
                w('      %-34s 0x%08X %-7s %s\n' % (tag, a, how, st2))
    return counts


def write_indirect(indirect, out):
    """one entry a distinct call through a register or memory (by its library, its code's and its offset in it), with
    the best status of the code it is in; returns [reached, open, blocked]"""
    w, c = out.write, [0, 0, 0]
    entries = []
    for key, seen in indirect.items():
        best = min(seen, key=lambda x: RANK[x[4]])
        c[RANK[best[4]]] += 1
        entries.append((RANK[best[4]], key, seen, best))
    w('\n== calls through a register or memory, by library and code: %d (in code reached %d, open %d, blocked %d)\n'
      % (len(entries), *c))
    for _, key, seen, best in sorted(entries):
        w('  [%s] %s: +0x%X %s in %s, in %d programs\n' % (best[4], key[0], key[2], best[2], best[3], len(seen)))
        w('      e.g. %s\n' % best[5])
        for tag, site, _, _, st, _ in sorted(seen):
            w('      %-34s 0x%08X %s\n' % (tag, site, st))
    return c


def main(argv):
    if len(argv) == 2:
        report(Program(*argv), sys.stdout)
        return 0
    if len(argv) != 5 or argv[0] != '--all':
        sys.exit(__doc__)
    tsv, ab, side, out = argv[1:]
    os.makedirs(out, exist_ok=True)
    errors, totals, unique, indirect = [], [0, 0, 0, 0, 0], {}, {}
    print('%-34s %7s %8s %6s %7s %8s' % ('program', 'native', 'unlisted', 'direct', 'address', 'indirect'))
    for line in open(tsv, encoding='utf-8'):
        f = line.rstrip('\n').split('\t')
        if len(f) < 6:
            continue
        tag, path = f[0], f[5]
        dirs = [os.path.join(x, '%s_%s' % (side, tag)) for x in ab.split(os.pathsep)]
        d = next((x for x in dirs if os.path.isdir(x)), dirs[0])
        dump = next((p for p in (os.path.join(d, x) for x in ('hooks.first.txt', 'hooks.txt')) if os.path.exists(p)),
                    None)
        if not dump or os.path.getsize(dump) == 0:
            print('%-34s no hooks dump (no hooked section, or the run failed)' % tag)
            if not dump:
                errors.append('%s: no hooks dump in %s' % (tag, d))
            continue
        prog = Program(path, dump)
        with open(os.path.join(out, 'stop_reach_%s.txt' % tag), 'w', encoding='utf-8') as o:
            r = report(prog, o)
        collect(prog, tag, unique, indirect)
        for i, v in enumerate(r):
            totals[i] += v
        print('%-34s %7d %8d %6d %7d %8d' % (tag, *r))
    print('%-34s %7d %8d %6d %7d %8d' % ('all', *totals))
    with open(os.path.join(out, 'unique.txt'), 'w', encoding='utf-8') as o:
        counts = write_unique(unique, o)
        ind = write_indirect(indirect, o)
    print('\ndistinct functions by library and code (%s): reached / open / blocked' % os.path.join(out, 'unique.txt'))
    for lib, c in sorted(counts.items()):
        print('  %-28s %3d %3d %3d' % (lib, *c))
    print('  %-28s %3d %3d %3d' % ('all', *(sum(c[i] for c in counts.values()) for i in range(3))))
    print('distinct calls through a register or memory, by the status of the code they are in: %d %d %d' % tuple(ind))
    for e in errors:
        print('ERROR ' + e, file=sys.stderr)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
