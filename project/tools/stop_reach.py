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
            value in a run of numbers, in packed 16-bit numbers or text, a copy at an unaligned place in data, or one
            in code that no instruction (as the code is decoded) has as its operand, is not an address. A jump from
            a compiler's adjustor thunk (sub ecx, n; jmp) in the game's code is not the game's call: the thunk is a
            class's method, come to as its vtable is, so its own ways count.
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
# Instructions compilers do not make for these programs: decoded where data sits in a code section (NinjaFCU .text
# 0x96755 `lcall 0x8E0B, 0x1E335A`; Dead or Alive 2's title update .text 0x1CD1B7 `les`, 0x20746F `loop`)
NOT_COMPILED = {'lcall', 'ljmp', 'les', 'lds', 'lss', 'lfs', 'lgs', 'loop', 'loope', 'loopne', 'jecxz', 'arpl',
                'bound', 'into', 'hlt', 'in', 'out', 'insb', 'insd', 'outsb', 'outsd', 'aaa', 'aas', 'daa', 'das',
                'aam', 'aad', 'salc', 'int1', 'sahf', 'lahf', 'xlatb', 'cmc', 'retf', 'iretd', 'enter'}
# The replaced functions that are handed a table of the library's (a device type with its callbacks, or a table of
# such types) and never call what it holds (loader/src/input/xinput.cpp): a table passed to one of them blocks the
# ways up through it. Any other replaced function may call what it is given (a thread's start, a callback), so a
# table passed to one does not block.
TABLE_READERS = {
    'xinput::XInitDevices': 'loads XInput; does not read the table of types (XInitDevices)',
    'xinput::XGetDevices': 'compares the type pointer with the profile\'s gamepad type, reads nothing of it',
    'xinput::XGetDeviceChanges': 'compares the type pointer with the profile\'s gamepad type, reads nothing of it',
    'xinput::XGetDevicesWithMasks': 'XGetDevices of the type pointer, writes the two masks',
    'xinput::XInputOpen': 'keeps the type pointer for the log only; the device is the loader\'s own',
}
# Values the rules take for addresses that a reading of the code found are not, written by hand (read_not_addresses)
NOT_ADDRESSES_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'reach_not_addresses.txt')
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
        self.kind, self.name, self.impl = {}, {}, {}
        for line in open(dump, encoding='utf-8', errors='replace'):
            f = line.split()
            if len(f) >= 3 and len(f[0]) == 8:
                a = int(f[0], 16)
                self.kind[a], self.name[a] = f[1], f[2]
                if len(f) >= 5 and f[3] == '->':
                    self.impl[a] = f[4]  # the replacement's name, e.g. xinput::XInitDevices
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

    def __init__(self, prog, ignore=()):
        """ignore: addresses holding a value that a hand reading found is not an address (gen_reach_lists.py's
        reach_not_addresses.txt); ignored_used: those of them met. dropped: {rule: {(holder, value)}}, the holders
        each rule took as no address, for checking the rules by hand"""
        self.p, self.calls = prog, {}
        self.ignore, self.ignored_used, self.dropped = set(ignore), set(), {}
        self._jump_slots = None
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
                        (op.type == x86.X86_OP_MEM and op.mem.disp & 0xFFFFFFFF == value) for op in ins.operands) \
                        and self.on_stream(ins.address):
                    return ins
        return None

    def jump_slots(self):
        """{slot: (branch, table)} of the switches' jump tables: a jmp / call through [reg*4 + table] (FF 24 / FF 14
        with no base register: NinjaTomoe .text 0x77CC1 `jmp [edx*4 + 0x77ED4]`), or a mov r, [reg*4 + table] the
        jmp r / call r of the next three instructions goes through, decoded on the instruction stream; the table's
        slots run from its start while each holds an address of code (of CODE_SECTIONS or a hooked section)"""
        if self._jump_slots is not None:
            return self._jump_slots
        out, x = {}, self.p.xbe
        code = [s for s in x.sections if s[0] in CODE_SECTIONS or s[0] in self.p.hooked]
        for n, va, _, raw, rsize in code:
            d = x.data[raw:raw + rsize]
            for op in (b'\xff', b'\x8b'):
                i = d.find(op)
                while i != -1:
                    if i + 3 <= len(d) and d[i + 1] & 0xC7 == 0x04 and d[i + 2] & 0xC7 == 0x85 and \
                            (op == b'\x8b' or d[i + 1] & 0x38 in (0x10, 0x20)):
                        self.add_jump_table(va + i, out)
                    i = d.find(op, i + 1)
        self._jump_slots = out
        return out

    def add_jump_table(self, a, out):
        ins = next(self.p.cs.disasm(self.p.xbe.read(a, 16), a, 1), None)
        if ins is None or not ins.operands or not self.on_stream(a):
            return
        mem = ins.operands[-1] if ins.mnemonic == 'mov' else ins.operands[0]
        if mem.type != x86.X86_OP_MEM or mem.mem.base or mem.mem.scale != 4:
            return
        branch = a if ins.mnemonic in ('jmp', 'call') else None
        if ins.mnemonic == 'mov':
            reg = ins.operands[0].reg
            for nxt in list(self.p.cs.disasm(self.p.xbe.read(a + ins.size, 48), a + ins.size))[:3]:
                if nxt.mnemonic in ('jmp', 'call') and nxt.operands and nxt.operands[0].type == x86.X86_OP_REG and \
                        nxt.operands[0].reg == reg:
                    branch = nxt.address
                    break
                if any(o.type == x86.X86_OP_REG and o.reg == reg for o in nxt.operands[:1]):
                    break  # (the register written again)
        if branch is None:
            return
        table = mem.mem.disp & 0xFFFFFFFF
        for k in range(1024):
            v = struct.unpack('<I', self.p.xbe.read(table + 4 * k, 4) or b'\0' * 4)[0]
            s = self.p.xbe.section(v)
            if not s or not (s[0] in CODE_SECTIONS or s[0] in self.p.hooked):
                break
            out.setdefault(table + 4 * k, (branch, table))

    def drop(self, rule, h, value):
        self.dropped.setdefault(rule, set()).add((h, value))

    def not_code_address(self, h, value):
        """None when the instruction holding value at h takes it as the address of code: pushes or moves it (an
        immediate), or loads it (lea with no register); else the rule that says it does not:
          rule 1  it computes or compares with it (or, and, test, cmp...: the 2004 downloader .text 0x1CE11
                  `or esi, 0x80000`), adds it to a register's value (Dead or Alive 3 Europe .text 0x140659
                  `lea edx, [eax + 0x1DE7B4]`, eax a buffer's base), or reads memory there
          rule 2  it, or one of the three instructions after it, is NOT_COMPILED: data in a code section
        (no instruction: the bytes of other instructions)"""
        ins = self.instruction_at(h, value)
        if ins is None:
            return 'no instruction holds it'
        if any(i.mnemonic in NOT_COMPILED for i in self.p.cs.disasm(self.p.xbe.read(ins.address, 64), ins.address, 4)):
            return 'rule 2: decoded from data (an instruction compilers do not make)'
        for op in ins.operands:
            if op.type == x86.X86_OP_IMM and op.imm & 0xFFFFFFFF == value:
                return None if ins.mnemonic in ('push', 'mov') else 'rule 1: a constant of %s' % ins.mnemonic
            if op.type == x86.X86_OP_MEM and op.mem.disp & 0xFFFFFFFF == value:
                if ins.mnemonic == 'lea' and not op.mem.base and not op.mem.index:
                    return None
                return 'rule 1: added to a register or read' if op.mem.base or op.mem.index else \
                    'rule 1: memory read there'
        return 'no instruction holds it'

    def on_stream(self, a):
        """a is where an instruction starts as the code is decoded: of the decodings started 33 to 64 bytes before
        it that get as far, most come to a, as x86 decoding falls in step (one started inside another instruction's
        bytes reads them as others: Ninja Gaiden Black x2.1 .text 0x32FEB2, `add eax, 3; cmp eax, 0x100` read as one
        holding 0x3D03C0); one that meets bytes that are no instruction (data, padding) does not count"""
        hits = votes = 0
        for start in range(a - 64, a - 32):
            for ins in self.p.cs.disasm(self.p.xbe.read(start, a - start + 16), start):
                if ins.address >= a:
                    votes += 1
                    hits += ins.address == a
                    break
        return hits * 2 > votes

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
        immediate of push or mov), indexes from it ([value + reg], reading 32 bits, or lea), or (k 0) reads the slot
        itself (32 bits); a store into [value], a read of another slot, a constant to compute or compare with (test,
        and, cmp...: NinjaTomoe .text 0x22DF9 `test ecx, 0xC0000`) or a table of bytes (0x68720 `movsx eax, byte
        [.. + 0x8E3F8]`; the 2004 European title update .text 0x172EB6 `movzx esi, byte [0x42B7DC]`) does not"""
        for back in range(1, 8):
            for ins in self.p.cs.disasm(self.p.xbe.read(h - back, 16), h - back, 1):
                if not ins.address < h < ins.address + ins.size or ins.address + ins.size < h + 4 or \
                        not self.on_stream(ins.address):
                    continue
                for i, op in enumerate(ins.operands):
                    if op.type == x86.X86_OP_IMM and op.imm & 0xFFFFFFFF == value:
                        return ins.mnemonic in ('push', 'mov')
                    if op.type == x86.X86_OP_MEM and op.mem.disp & 0xFFFFFFFF == value:
                        if op.mem.base or op.mem.index:
                            return ins.mnemonic == 'lea' or op.size == 4
                        if ins.mnemonic == 'lea':
                            return True
                        written = i == 0 and ins.mnemonic.startswith(('mov', 'and', 'or', 'add', 'sub', 'inc', 'dec'))
                        if k == 0 and not written and op.size != 4:
                            self.drop('rule 4: a read of %d byte(s) of the slot' % op.size, h, value)
                        return k == 0 and not written and op.size == 4
        return False  # no instruction has it as an operand: the bytes of other instructions

    def adjustor(self, r):
        """the start of the adjustor thunk (sub ecx, imm8 then jmp rel32: 83 E9 xx E9) whose jmp is at r, or None"""
        b = self.p.xbe.read(r - 3, 4)
        return r - 3 if len(b) == 4 and b[:2] == b'\x83\xe9' and b[3] == 0xE9 else None

    def number_run(self, h):
        """the value at h is not an address that happens to be the same, but one of
          a run of numbers: its neighbours differ from it by the same small step; or the first, middle or last of
            three in records of two (the slots 8 bytes apart step by 1 to 3, closer than two functions' starts: DOA3
            Japan .data 0x28B2BC, pairs of 16-bit numbers);
          packed 16-bit numbers: three slots in a row with it, not all the same, have the same low 16 bits (Ninja
            Gaiden Black x2.1 .data 0x45AFF0, 0x322FFF, 0x332FFF...; 0x45B100, 0x330078, 0x3D0078...);
          text: the slots either side are four printable characters each, and its bytes printable or 0 (x2.1
            .rdata 0x3E208C, "E200" "4090" "218");
          small 16-bit numbers: it and a slot up to 8 bytes from it are two numbers under 0x100 (or 0xFFFF) each, not
            0 (Dead or Alive 1 .data 0x2C28B0 ... 0x00150000 [0x00170016] 0x00190018; DOA2 .data 0x64CD88, records
            of 16-bit pairs and floats). Of the slots of the 47 programs holding a listed function's start this way
            (work/tenchu3/audit_half.txt, 801), none is among addresses of code"""
        def word(q):
            return struct.unpack('<I', self.p.xbe.read(q, 4) or b'\0' * 4)[0]

        def run(at, most):
            v = [word(q) for q in at]
            return 0 < abs(v[1] - v[0]) <= most and v[1] - v[0] == v[2] - v[1]

        def packed(at):
            v = [word(q) for q in at]
            return len(set(v)) > 1 and len({x & 0xFFFF for x in v}) == 1

        def text(q, zero):
            return all(0x20 <= c < 0x7F or (zero and c == 0) for c in self.p.xbe.read(q, 4))

        def small(q):
            v = word(q)
            return v != 0 and all(x < 0x100 or x == 0xFFFF for x in (v >> 16, v & 0xFFFF))
        if run((h - 4, h, h + 4), 16):
            return 'a run of numbers'
        if any(run((h + o - 8, h + o, h + o + 8), 3) for o in (-8, 0, 8)):
            return 'records of two numbers'
        if any(packed((h + o - 4, h + o, h + o + 4)) for o in (-4, 0, 4)):
            return 'packed 16-bit numbers'
        if text(h - 4, False) and text(h + 4, False) and text(h, True):
            return 'text'
        if small(h) and any(small(h + o) for o in (-8, -4, 4, 8)):
            return 'rule 3: small 16-bit numbers'
        return None

    def refs_to(self, a, data_depth=0):
        """the code sites that come to a: calls / jmps, instructions holding it, and (through up to two tables) the
        code holding the start of a table that holds it; and the data holding it where no code was found"""
        sites, loose = [], []
        sites += [(c, 'call / jmp') for c in self.calls.get(a, [])]
        for h, sec in self.holders(a):
            if h in self.ignore:
                self.ignored_used.add(h)
                continue
            if h in self.jump_slots():
                branch, table = self.jump_slots()[h]
                sites.append((branch, 'jump table 0x%X (slot +%d) of the branch' % (table, h - table)))
                continue
            if self.is_code(h):
                why = self.not_code_address(h, a)  # (bytes of other instructions can read as the address)
                if why is None:
                    sites.append((h, 'holds it'))
                elif why.startswith('rule 1: added') and a in self.jump_slots() and self.jump_slots()[a][1] == a:
                    self.drop('code: a jump table\'s start (its slots are counted as held)', h, a)
                else:
                    self.drop(why if why.startswith('rule') else 'code: ' + why, h, a)
                continue
            numbers = self.number_run(h) if sec != '.XTLID' and not h % 4 else None
            if sec == '.XTLID' or h % 4:
                self.drop('data: .XTLID (the library\'s function numbers)' if sec == '.XTLID' else
                          'data: not aligned', h, a)
                continue
            if numbers:
                self.drop(numbers if numbers.startswith('rule') else 'data: ' + numbers, h, a)
            if not numbers:  # (.XTLID: the library's function
                # numbers, which no code reads; a table of addresses is aligned: an unaligned copy is the bytes of
                # other values, as a float's)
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
                else:
                    loose.append('%s 0x%X' % (sec, h))
        return sites, loose

    def why(self, a):
        """('reached' / 'open' / 'blocked', [chains]) for the code starting at a"""
        return self.ways(a)[:2]

    def blockers(self, a):
        """the replaced and stopped functions where the ways up from a end (a blocked root holds while none of them
        runs natively): {address: its kind}"""
        return self.ways(a)[2]

    def site(self, r, how):
        """what one way to a piece of code is (r: the site of refs_to, how: its text): ('game', step) code outside the
        hooked sections; ('up', step, code) code that runs as it is, whose own ways count (an adjustor thunk of the
        game's, a natively run function, a piece not in the list); ('blocked', step, {function: kind}) a replaced or
        stopped function, a table passed to one that does not call what it holds, data"""
        kind, at = self.code_at(r)
        step = '0x%X %s in %s' % (r, how, at if kind == 'game' else self.p.label(at))
        thunk = self.adjustor(r) if kind == 'game' else None
        if thunk is not None:  # a compiler's this-adjusting thunk: the class's, come to as its vtable is
            return 'up', '0x%X adjustor thunk 0x%X <- ' % (r, thunk), thunk
        # a table passed to a function, or a table holding the table (Dead or Alive 3 .text 0xA0685 pushes 0x331C40,
        # which holds the gamepad type 0x1E59E0 and its callbacks, for XInitDevices); not a function's own address,
        # which a replaced function may call (a thread's start, a vblank callback)
        held = struct.unpack('<I', self.p.xbe.read(r, 4) or b'\0' * 4)[0]
        table = how.startswith('holds') and how != 'holds it'
        via = self.passed_to(r, held) if kind == 'game' and table else None
        if via and via[0] in REPLACED and self.p.impl.get(via[1]) in TABLE_READERS:
            return 'blocked', step + ': passed to %s, replaced by %s (%s)' % \
                (self.p.label(via[1]), self.p.impl[via[1]], TABLE_READERS[self.p.impl[via[1]]]), {via[1]: via[0]}
        if via and via[0] in NATIVE and not self.calls_through(via[1]):
            return 'blocked', step + ': passed to %s, which runs natively and calls nothing through a register or ' \
                'memory (it reads the table, it does not call what it holds)' % self.p.label(via[1]), {}
        if kind == 'game':
            return 'game', step
        if kind in NATIVE + 'U':
            return 'up', step + ' <- ', at
        return 'blocked', step + ': ' + ('replaced, its body does not run' if kind in REPLACED else
                                         'stops on its first call' if kind in STOP else 'not code'), \
            {at: kind} if kind in REPLACED + STOP else {}

    def from_game(self, a):
        """the sites outside the hooked sections that come to a themselves (not through a thunk or a replaced
        function): what the game's code calls"""
        return [r for r, how in self.refs_to(a)[0] if self.site(r, how)[0] == 'game']

    def ways(self, a, depth=0, path=()):
        """why's status and chains, and blockers'"""
        if a in self.memo:
            return self.memo[a]
        if a in path or depth > 8:
            return 'blocked', ['(back to 0x%X)' % a], {}
        sites, loose = self.refs_to(a)
        reached, blocked, ends = [], [], {}
        open_ = ['0x%X held in data only: %s' % (a, ', '.join(loose))] if loose else []

        def up(at, step):
            st, chains, b = self.ways(at, depth + 1, path + (a,))
            (reached if st == 'reached' else open_ if st == 'open' else blocked).extend(step + c for c in chains[:2])
            ends.update(b)

        for r, how in sites:
            v = self.site(r, how)
            if v[0] == 'game':
                reached.append(v[1])
            elif v[0] == 'up':
                up(v[2], v[1])
            else:
                blocked.append(v[1])
                ends.update(v[2])
        if not sites and not loose:
            blocked.append('0x%X: nothing calls it or holds its address' % a)
        r = ('reached', reached, ends) if reached else ('open', open_, ends) if open_ else ('blocked', blocked, ends)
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


def bytes_check(xbe, h, n=16):
    """what reach_not_addresses.txt keeps of the n bytes at h: their count and the start of their SHA-256 (the game's
    bytes themselves stay on the machine)"""
    return '%d:%s' % (n, hashlib.sha256(xbe.read(h, n)).hexdigest()[:16])


def read_not_addresses(path=NOT_ADDRESSES_FILE):
    """{sha: {holder: (check, why)}} of reach_not_addresses.txt: SHA-256, holder, bytes_check of the holder's bytes,
    why (tabs)"""
    out = {}
    for n, line in enumerate(open(path, encoding='utf-8'), 1):
        if not line.strip() or line.startswith('#'):
            continue
        f = line.rstrip('\n').split('\t')
        if len(f) != 4:
            sys.exit('%s:%d: not SHA-256, holder, bytes check, why (tabs)' % (path, n))
        out.setdefault(f[0].lower(), {})[int(f[1], 16)] = (f[2], f[3])
    return out


def ignored(prog, rows):
    """the holders of rows (read_not_addresses' for the program's SHA-256) whose bytes are the program's"""
    return {h for h, (check, _) in rows.items() if bytes_check(prog.xbe, h, int(check.split(':')[0])) == check}


def collect(prog, tag, unique, indirect, ignore=()):
    """adds the program's stops (direct and address) to unique: {(library, code, size): [(tag, address, name, how,
    status, chain)]}, the status the best of its roots' (Reach.why): reached, open (held in data no code was found
    to read), blocked"""
    starts, direct, address, _ = prog.walk()
    reach = Reach(prog, ignore)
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
    not_addresses = read_not_addresses()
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
        collect(prog, tag, unique, indirect, ignored(prog, not_addresses.get(f[4].lower(), {})))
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
