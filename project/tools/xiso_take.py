"""Take a disc's programs out of an Xbox disc image (XISO / XDVDFS), reading the image only.

Writes <outdir>/files.txt (one line per entry: f|d, path, size) and copies out the named files, by default every *.xbe
but dashupdate.xbe (the console's dashboard update, which no game runs). Paths are as on the disc, '/' between folders;
names are matched with case ignored. A copied file is named by its path with '/' as '_'.

Usage: python -I project/tools/xiso_take.py <image> <outdir> [path ...]
"""
import os
import struct
import sys

SECTOR = 2048
MAGIC = b'MICROSOFT*XBOX*MEDIA'
DIRECTORY = 0x10
SKIPPED = {'dashupdate.xbe'}


class Image:
    def __init__(self, path):
        self.f = open(path, 'rb')
        head = self.read(32, SECTOR)
        if head[:20] != MAGIC or head[0x7EC:0x800] != MAGIC:
            raise SystemExit('%s: not an Xbox disc image (no XDVDFS volume at sector 32)' % path)
        self.root = struct.unpack_from('<II', head, 20)

    def read(self, sector, size):
        self.f.seek(sector * SECTOR)
        return self.f.read(size)

    def walk(self, table=None, prefix=''):
        """(path, is_dir, sector, size) of every entry, sorted by name in each folder. A folder is an AVL tree of
        entries at 4-byte offsets in its table; 0xFFFF in the left link is padding."""
        sector, size = table or self.root
        if not size:
            return
        data = self.read(sector, size)
        entries, seen, todo = [], set(), [0]
        while todo:
            at = todo.pop()
            if at in seen or at * 4 + 14 > len(data):
                continue
            seen.add(at)
            left, right, sec, sz, attr, n = struct.unpack_from('<HHIIBB', data, at * 4)
            if left == 0xFFFF:
                continue
            entries.append((data[at * 4 + 14:at * 4 + 14 + n].decode('latin-1'), sec, sz, attr))
            todo += [link for link in (left, right) if link]
        for name, sec, sz, attr in sorted(entries, key=lambda e: e[0].lower()):
            path = prefix + name
            yield path, bool(attr & DIRECTORY), sec, sz
            if attr & DIRECTORY:
                yield from self.walk((sec, sz), path + '/')


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    image, out, wanted = Image(sys.argv[1]), sys.argv[2], {p.lower() for p in sys.argv[3:]}
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, 'files.txt'), 'w', encoding='utf-8') as listing:
        for path, is_dir, sector, size in image.walk():
            listing.write('%s\t%s\t%d\n' % ('d' if is_dir else 'f', path, size))
            p = path.lower()
            if is_dir or not (p in wanted if wanted else p.endswith('.xbe') and p not in SKIPPED):
                continue
            with open(os.path.join(out, path.replace('/', '_')), 'wb') as f:
                f.write(image.read(sector, size))
            print('took %s (%d bytes)' % (path, size))


if __name__ == '__main__':
    main()
