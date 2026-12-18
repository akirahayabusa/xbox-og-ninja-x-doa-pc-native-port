"""Every XBE under the given folders: the XDK layer it gets (xdk/xdk.cpp's choice, from its D3D8 and DSOUND library builds),
whether it has the network library (XNET: net/online.cpp turns online off without it), and whether it fits the stub's
reserve with room to spare (docs/35 §7 item 3: Dead or Alive 2's program once ended 9 KB before it).

  python -I tools/check_xdk.py [--margin KB] [--program TARGET] FOLDER...

Exit status 1 if a program ends closer than the margin (default 64 KB) to the end of the reserve of the game program that
runs it: --program names it (its target in its game's loader/src/games/<game>/game.cmake, e.g. doa2, or its file name), whose RESERVE there is
read; without it, or for a program given none, the stub's default (loader/stub/stub.c). The numbers are only there.
"""
import glob
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
STUB = os.path.join(HERE, '..', 'loader', 'stub', 'stub.c')
GAME_CMAKES = os.path.join(HERE, '..', 'loader', 'src', 'games', '*', 'game.cmake')


def programs():
    """{target: (file name, reserve size or None)} from the games' game.cmake: ngb_game_program(target game "name" ... [RESERVE n])"""
    out = {}
    text = '\n'.join(open(f, encoding='utf-8').read() for f in sorted(glob.glob(GAME_CMAKES)))
    for m in re.finditer(r'^ngb_game_program\((\w+) \d+ "([^"]+)"([^\n]*)\)', text, re.M):
        r = re.search(r'RESERVE (0x[0-9A-Fa-f]+)', m.group(3))
        out[m.group(1)] = (m.group(2), int(r.group(1), 16) if r else None)
    return out


def reserve_end(program=None):
    s = open(STUB, encoding='utf-8').read()
    size = int(re.search(r'#define XBOX_RESERVE_SIZE (0x[0-9A-Fa-f]+)u', s).group(1), 16)
    where = 'loader/stub/stub.c'
    if program:
        found = [(t, v) for t, v in programs().items() if program in (t, v[0], v[0] + '.exe')]
        if not found:
            sys.exit('no game program %s in the games\' game.cmake (%s)' % (program, ', '.join(programs())))
        if found[0][1][1]:
            size, where = found[0][1][1], 'RESERVE of %s in its game.cmake' % found[0][0]
        else:
            where = '%s: the default of loader/stub/stub.c' % found[0][0]
    return 0x10000 + size, where  # linked at /BASE:0x10000, the array right after the headers: an upper bound


def read_xbe(path):
    d = open(path, 'rb').read()
    if d[:4] != b'XBEH':
        return None
    base, _, size_of_image = struct.unpack_from('<III', d, 0x104)
    nsec, sec_addr = struct.unpack_from('<II', d, 0x11C)
    nlib, lib_addr = struct.unpack_from('<II', d, 0x160)

    def cstr(va):
        o = va - base
        return d[o:d.index(b'\0', o)].decode('latin-1')
    libs = {}
    for i in range(nlib):
        o = lib_addr - base + i * 16
        name = d[o:o + 8].rstrip(b'\0').decode('latin-1')
        libs[name] = struct.unpack_from('<H', d, o + 12)[0]
    sections = [cstr(struct.unpack_from('<I', d, sec_addr - base + i * 0x38 + 0x14)[0]) for i in range(nsec)]
    return base, size_of_image, libs, sections


def layer(libs):  # xdk/xdk.cpp xdk_install
    d3d8, dsound = libs.get('D3D8', 0), libs.get('DSOUND', 0)
    out = []
    if d3d8 and d3d8 < 4361:
        out.append('oldxdk(%s)' % ('4134' if d3d8 >= 4134 else '3925'))
    elif d3d8 and d3d8 < 5000:
        out.append('x4928')
    if dsound and dsound < 4134 and (dsound <= 3936 or dsound - 3936 < 4134 - dsound):
        out.append('dsound-mask')
    return ' '.join(out) or '-'


def main():
    args = sys.argv[1:]
    margin = 64 * 1024
    if args[:1] == ['--margin']:
        margin = int(args[1]) * 1024
        args = args[2:]
    program = None
    if args[:1] == ['--program']:
        program = args[1]
        args = args[2:]
    end, where = reserve_end(program)
    bad = 0
    for root in args:
        for dirpath, _, files in os.walk(root):
            for f in sorted(files):
                # dashupdate.xbe: the dashboard's update on the disc, which the port never runs
                if not f.lower().endswith('.xbe') or f.lower() == 'dashupdate.xbe':
                    continue
                p = os.path.join(dirpath, f)
                x = read_xbe(p)
                if not x:
                    continue
                base, size, libs, sections = x
                xbe_end = (base + size + 0xFFF) & ~0xFFF
                spare = end - xbe_end
                ok = spare >= margin
                bad += not ok
                d3d = 'D3D8 %u' % libs['D3D8'] if 'D3D8' in libs else 'D3D8LTCG %u' % libs.get('D3D8LTCG', 0)
                print('%-60s %-14s DSOUND %-5u %-22s %-8s ends 0x%08x, %6d KB spare%s' % (
                    os.path.relpath(p, root if len(args) == 1 else os.path.dirname(root)), d3d, libs.get('DSOUND', 0),
                    layer(libs), 'XNET' if 'XNET' in sections else 'no XNET', xbe_end, spare // 1024,
                    '' if ok else '  <- under %d KB' % (margin // 1024)))
    print('reserve ends 0x%08x (%s); %d program(s) without %d KB to spare' % (end, where, bad, margin // 1024))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
