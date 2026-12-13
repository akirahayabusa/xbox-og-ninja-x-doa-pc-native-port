"""The Xbox kernel's RtlNtStatusToDosError table (xboxkrnl export 301), for loader/src/kernel/status_dos.inc.

The port used to forward the call to the host's ntdll, whose table is the host's own: Windows 11 differs from the Xbox
kernel in 4 of its 614 codes, and Wine has its own table. The kernel's function, as disassembled from the retail
kernels 5838 and 4627 (the same code and the same table in both), is:
  - the customer bit (0x20000000) set: the status itself;
  - a status 0x8007xxxx: its low word;
  - a status 0xDxxxxxxx is read as 0xCxxxxxxx;
  - a table of runs {first status, run length, code size in words}: the run whose range holds the status gives its code
    (one word, or two words: low then high, a code that is a full status);
  - none: a status 0xC001xxxx gives its low word, any other ERROR_MR_MID_NOT_FOUND (317).
This tool reads the table from a dump of a kernel as it is loaded (RVA = offset), finds its addresses in the function
itself, and writes the codes as pairs of the status and its code. The dump is the user's own console's kernel and stays
out of the repository; the pairs are numbers only (the same mapping Wine and ReactOS publish for most of them).

Dump (xemu, its own config and a test hdd copy): start it with  -monitor tcp:127.0.0.1:45551,server,nowait  and send
  pmemsave 0x10000 0x200000 "<file>"
(the kernel is at physical 0x10000, 0x80010000 as the kernel sees it).

  python -I project/tools/gen_status_dos.py DUMP [DUMP ...] -o loader/src/kernel/status_dos.inc
Several dumps: each must give the same pairs, or nothing is written.
"""
import argparse
import random
import struct
import sys

BASE = 0x80010000
ORDINAL = 301  # RtlNtStatusToDosError


def export(d, ordinal):
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    exp = struct.unpack_from('<I', d, pe + 0x78)[0]
    first = struct.unpack_from('<I', d, exp + 0x10)[0]
    funcs = struct.unpack_from('<I', d, exp + 0x1C)[0]
    return struct.unpack_from('<I', d, funcs + 4 * (ordinal - first))[0]


def version(d):
    return struct.unpack_from('<HHHH', d, export(d, 324))  # XboxKrnlVersion


def table_of(d):
    """The run table, its count and the codes, from the function's own instructions (the 5838 / 4627 shape)."""
    import capstone
    rva = export(d, ORDINAL)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    runs = count = codes = None
    shape = []
    for ins in md.disasm(d[rva:rva + 0x100], BASE + rva):
        shape.append(ins.mnemonic)
        if ins.mnemonic == 'cmp' and len(ins.operands) == 2:
            a, b = ins.operands
            if a.type == capstone.x86.X86_OP_REG and b.type == capstone.x86.X86_OP_MEM and b.mem.scale == 8 and runs is None:
                runs = (b.mem.disp & 0xFFFFFFFF) - 8  # the next run's first status
            if a.type == capstone.x86.X86_OP_REG and b.type == capstone.x86.X86_OP_IMM and runs is not None and count is None:
                count = b.imm
        if ins.mnemonic == 'movzx' and ins.operands[1].type == capstone.x86.X86_OP_MEM and ins.operands[1].mem.scale == 2:
            codes = ins.operands[1].mem.disp & 0xFFFFFFFF
            break
        if ins.mnemonic == 'ret':
            break
    if runs is None or count is None or codes is None:
        sys.exit('RtlNtStatusToDosError at 0x%08x is not of the known shape: %s' % (BASE + rva, ' '.join(shape)))
    return runs - BASE, count, codes - BASE


def kernel_map(d):
    """The kernel's function over its own table (as disassembled; module docstring)."""
    runs, count, codes = table_of(d)

    def run(i):
        return struct.unpack_from('<IHH', d, runs + 8 * i)

    def f(status):
        if status & 0x20000000:
            return status
        if status & 0xFFFF0000 == 0x80070000:
            return status & 0xFFFF
        if status & 0xF0000000 == 0xD0000000:
            status &= 0xCFFFFFFF
        off = 0
        for i in range(count):
            if status < run(i + 1)[0]:
                base, length, size = run(i)
                k = status - base
                if k >= length:
                    break
                off += size * k
                if size == 1:
                    return struct.unpack_from('<H', d, codes + 2 * off)[0]
                lo, hi = struct.unpack_from('<HH', d, codes + 2 * off)
                return hi << 16 | lo
            base, length, size = run(i)
            off += length * size
        if status & 0xFFFF0000 == 0xC0010000:
            return status & 0xFFFF
        return 317

    statuses = [run(i)[0] + k for i in range(count) for k in range(run(i)[1])]
    return f, statuses


def pairs_map(pairs):
    """The loader's function (kernel/status_dos.cpp): the same rules around a sorted list of pairs."""
    table = dict(pairs)

    def f(status):
        if status & 0x20000000:
            return status
        if status & 0xFFFF0000 == 0x80070000:
            return status & 0xFFFF
        if status & 0xF0000000 == 0xD0000000:
            status &= 0xCFFFFFFF
        if status in table:
            return table[status]
        if status & 0xFFFF0000 == 0xC0010000:
            return status & 0xFFFF
        return 317
    return f


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dumps', nargs='+')
    ap.add_argument('-o', '--out')
    a = ap.parse_args()
    result = None
    for path in a.dumps:
        d = open(path, 'rb').read()
        f, statuses = kernel_map(d)
        # a run's status the function does not reach (a guard run past the last one) is no pair: it falls back
        pairs = sorted({(s, f(s)) for s in statuses if f(s) != pairs_map([])(s)})
        g = pairs_map(pairs)
        # the pairs and the rules give the kernel's answer: every run's statuses and their neighbours, each special
        # prefix, and random statuses
        rnd = random.Random(5838)
        probe = set()
        for s in statuses:
            probe.update(((s - 1) & 0xFFFFFFFF, s, (s + 1) & 0xFFFFFFFF, s | 0x10000000, s | 0x20000000))
        for hi in (0x8007, 0xC001, 0xD000, 0xD001, 0xD007, 0x2000, 0x0000, 0xFFFF):
            probe.update((hi << 16) | lo for lo in (0, 1, 0x57, 0xFFFF))
        probe.update(rnd.getrandbits(32) for _ in range(200000))
        bad = [s for s in probe if f(s) != g(s)]
        if bad:
            sys.exit('%s: the pairs differ from the kernel at %s' % (path, ', '.join('0x%08x' % s for s in sorted(bad)[:10])))
        print('%s: kernel %d.%d.%d.%d, %d pairs, %d statuses probed: same' % ((path,) + version(d) + (len(pairs), len(probe))))
        if result is not None and pairs != result:
            sys.exit('%s gives other pairs than %s' % (path, a.dumps[0]))
        result = pairs
    if a.out:
        with open(a.out, 'w', newline='\n') as o:
            o.write('// The Xbox kernel\'s RtlNtStatusToDosError codes (status, Win32 error), written by\n'
                    '// project/tools/gen_status_dos.py from the retail kernels 5838 and 4627 (the same in both); the\n'
                    '// rules around them: kernel/status_dos.cpp\n')
            for s, e in result:
                o.write('{0x%08Xu, %uu},\n' % (s, e))
        print('wrote %d pairs to %s' % (len(result), a.out))


if __name__ == '__main__':
    main()
