"""Count the CRI library's idle-thread loop in XBEs, by the bytes loader/src/kernel/cri_lock.cpp install_cri_idle looks for.

    python -I cri_idle_scan.py <default.xbe> [...]

One line each: how many (the port patches exactly one), where, and whether the program names the library at all. A program
with the library and no loop, or more than one, needs a look: exit code 1.
"""
import re, struct, sys

LOOP = re.compile(
    rb"\xE8....\x85\xC0\x74\x08(\x39[\x35\x3D](....))\x75.\1\x75."
    rb"(?:\xC7\x05\2\0\0\0\0\x8B\x0D....\x8B\x15....\x51\x52|\x8B\x0D....\x8B\x15....\x51\x52\xC7\x05\2\0\0\0\0)", re.S)

bad = 0
for path in sys.argv[1:]:
    b = open(path, "rb").read()
    base, = struct.unpack_from("<I", b, 0x104)
    count, headers = struct.unpack_from("<II", b, 0x11C)
    for i in range(count):
        h = headers - base + i * 0x38
        _, va, _, raw, size = struct.unpack_from("<5I", b, h)
        name, = struct.unpack_from("<I", b, h + 0x14)
        if b[name - base:name - base + 6] == b".text\0":
            break
    else:
        print(f"{path}: no .text")
        bad = 1
        continue
    hits = [hex(va + m.start()) for m in LOOP.finditer(b[raw:raw + size])]
    library = b"ADXT/" in b
    odd = len(hits) > 1 or (library and not hits)
    bad |= odd
    print(f"{path}: {len(hits)} {' '.join(hits)}{'' if library else ' (no ADXT library)'}{'  <-- look' if odd else ''}")
sys.exit(bad)
