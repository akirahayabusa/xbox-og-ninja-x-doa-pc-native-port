"""Can the game reach a library function? Read-only: the XBE, the disassembler's output, the generated tables.

  python -I project/tools/lib_reach.py up   <xbe> <disasm dir> <functions.csv> <tables dir> <table suffix> <hex>...
  python -I project/tools/lib_reach.py dtor <xbe> <disasm dir> <functions.csv> <tables dir> <table suffix> <hex>

up: the callers of each function, upward. A chain stops at a function the game's tables replace whole (a row whose
impl is a name, not nullptr: its body never runs) and is printed "[HLE]"; a row with impl nullptr runs the library's
own code, "[run natively]". Only rows with an address are read: a replacement found by name (address 0 in the
catalogue) is not seen, so its chain goes on upward (it can say reachable wrongly, never unreachable). For every function on the way: the places in the XBE holding its
address as a 32-bit value, with their section (a vtable or callback the call graph does not show; .XTLID is the
library's table of function numbers and addresses, which no code reads).

dtor: for a C++ deleting destructor (call the destructor; when bit 0 of the argument is set, free): the "sub ecx, N; jmp"
adjustor thunks that jump to it, the vtable slots holding it or a thunk, the code installing those vtables (the class's
constructors and destructor), then "up" from those.

<disasm dir>: route A's tools.disasm output (xrefs.json). <functions.csv>: address,name,size,section,refs.
<tables dir>: games/<game>/ (its *_tables.inc); <table suffix>: the table name's end (DOA1, DOA2TU, TENCHU3US...).
"""
import bisect, csv, json, os, re, struct, sys


class Xbe:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        base = struct.unpack_from('<I', self.data, 0x104)[0]
        count, headers = struct.unpack_from('<II', self.data, 0x11C)
        self.sections = []
        for i in range(count):
            _, va, vsize, raw, rsize, name = struct.unpack_from('<IIIIII', self.data, headers - base + i * 56)
            n = self.data[name - base:self.data.index(b'\0', name - base)].decode()
            self.sections.append((n, va, vsize, raw, rsize))

    def va_of(self, off):
        for n, va, _, raw, rsize in self.sections:
            if raw <= off < raw + rsize:
                return va + off - raw, n
        return None, None

    def holders(self, value):
        """(va, section) of every aligned or unaligned 32-bit copy of value in the file's loaded sections"""
        b, out = struct.pack('<I', value), []
        i = self.data.find(b)
        while i != -1:
            va, n = self.va_of(i)
            if va is not None:
                out.append((va, n))
            i = self.data.find(b, i + 1)
        return out


class Program:
    def __init__(self, xbe, disasm, fcsv, tables, suffix):
        self.xbe = Xbe(xbe)
        self.funcs = {int(r[0], 16): (r[1], int(r[2]), r[3]) for r in csv.reader(open(fcsv)) if r[0] != 'address'}
        self.order = sorted(self.funcs)
        self.hle = self._tables(tables, suffix)
        self.callers, self.data_refs, self.jumps = {}, {}, []
        for x in json.load(open(os.path.join(disasm, 'xrefs.json'))):
            src, dst, kind = int(x['from'], 16), int(x['to'], 16), x['type']
            if kind in ('call', 'jump'):
                o = self.owner(src)
                self.callers.setdefault(dst, set()).add(src if o is None else o)
                if kind == 'jump':
                    self.jumps.append((src, dst))
            elif kind.startswith('data'):
                self.data_refs.setdefault(dst, []).append(src)

    @staticmethod
    def _tables(folder, suffix):
        head = re.compile(r'static const HleEntry k\w*?' + re.escape(suffix) + r'\[\]')
        row = re.compile(r'\{0x([0-9a-fA-F]+)u, "[^"]*", (nullptr|"[^"]*"), "[^"]*", (?:true|false)\}')
        out = {}
        for f in sorted(os.listdir(folder)):
            if not f.endswith('.inc'):
                continue
            on = False
            for line in open(os.path.join(folder, f), encoding='utf-8'):
                if line.startswith('static const HleEntry'):
                    on = bool(head.search(line))
                elif on and (m := row.search(line)):
                    out[int(m.group(1), 16)] = m.group(2) != 'nullptr'  # impl nullptr: the library's own code runs
        return out

    def owner(self, a):
        i = bisect.bisect_right(self.order, a) - 1
        if i >= 0 and a < self.order[i] + max(self.funcs[self.order[i]][1], 1):
            return self.order[i]
        return None

    def label(self, a):
        name, _, sec = self.funcs.get(a, ('(no function starts here)', 0, '?'))
        tag = {True: ' [HLE]', False: ' [run natively]'}.get(self.hle.get(a), '')
        return '0x%X %s %s%s' % (a, name, sec, tag)

    def up(self, start):
        print('==', self.label(start))
        seen, todo = set(), [(start, 0)]
        while todo:
            a, depth = todo.pop()
            if a in seen:
                continue
            seen.add(a)
            held = ', '.join('0x%X %s' % h for h in self.xbe.holders(a))
            print('  ' * (depth + 1) + self.label(a) + ('  address held at ' + held if held else ''))
            if self.hle.get(a):
                continue
            for c in sorted(self.callers.get(a, ())):
                todo.append((c, depth + 1))

    def is_adjustor(self, va):
        """83 E9 xx (sub ecx, imm8) then E9 (jmp rel32)"""
        for _, sva, vsize, raw, _ in self.xbe.sections:
            if sva <= va < sva + vsize:
                b = self.xbe.data[raw + va - sva:raw + va - sva + 4]
                return b[:2] == b'\x83\xe9' and b[3] == 0xE9
        return False

    def dtor(self, target):
        thunks = [src - 3 for src, dst in self.jumps if dst == target and self.is_adjustor(src - 3)]
        print('deleting destructor', self.label(target))
        print('  adjustor thunks:', ', '.join('0x%X' % t for t in thunks) or 'none')
        installers = set()
        for f in [target] + thunks:
            for slot, sec in self.xbe.holders(f):
                print('  0x%X held at 0x%X %s' % (f, slot, sec))
                for k in range(32):  # the vtable's start: the nearest slot at or before it that code refers to
                    if slot - 4 * k in self.data_refs:
                        refs = self.data_refs[slot - 4 * k]
                        print('    vtable 0x%X (this slot +%d), installed at %s' % (slot - 4 * k, 4 * k,
                              ', '.join('0x%X' % r for r in refs)))
                        installers.update(o for o in map(self.owner, refs) if o is not None)
                        break
        for o in sorted(installers):
            self.up(o)


def main(argv):
    if len(argv) < 8 or argv[1] not in ('up', 'dtor'):
        sys.exit(__doc__)
    p = Program(*argv[2:7])
    for a in argv[7:]:
        getattr(p, argv[1])(int(a, 16))


if __name__ == '__main__':
    main(sys.argv)
