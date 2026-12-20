"""Every edition the port supports must have its game on this machine before a release is packed (tools/make_release.ps1
runs this first): a game whose files are not there used to be left out of the checks with a warning only, as Tenchu 3
was in 1.2.2.

  python -I tools/release_games.py FOLDER [FOLDER ...]

The editions are those of shared/known_xbes.inc's Main programs; an edition with several builds (the US release and its
retail certificate) needs one of them. A FOLDER holds unpacked games, each in a folder of its own (or one deeper) with its
default.xbe; a default.xbe without the game's files beside it does not count (tools/ngb_checks.ps1 cannot start it).
A program's SHA-256 is taken as the loader takes it (shared/xbe_identity.h). Exit status 1: an edition is missing.
"""
import glob
import hashlib
import os
import re
import sys

REPO = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
ROW = re.compile(r'^X\("([0-9a-f]{64})", "([^"]+)", (\w+(?: \| \w+)*), Main, (\w+)\)', re.M)
CHANGED, CHECKED = bytes.fromhex('E8CAFDFFFF85C0EB'), 0x7D  # extract-xiso's start-up byte, and the disc's
GAME_FILES = 6  # fewer files in the folder and below: the program alone (ngb_checks.ps1's rule)


def identity(path):
    b = bytearray(open(path, 'rb').read())
    at = b.find(CHANGED)
    while at >= 0:
        b[at + 7] = CHECKED
        at = b.find(CHANGED, at + 8)
    return hashlib.sha256(b).hexdigest()


def main(folders):
    if not folders:
        sys.exit(__doc__)
    text = open(os.path.join(REPO, 'shared', 'known_xbes.inc'), encoding='utf-8').read()
    rows = ROW.findall(text)
    if len(rows) != len(re.findall(r'^X\(.*, Main,', text, re.M)):
        sys.exit('shared/known_xbes.inc has a Main row this script does not read')
    found = {}
    for folder in folders:
        if not os.path.isdir(folder):
            sys.exit('no folder %s' % folder)
        root = glob.escape(folder)
        for xbe in glob.glob(os.path.join(root, '*', 'default.xbe')) + glob.glob(os.path.join(root, '*', '*', 'default.xbe')):
            if sum(len(files) for _, _, files in os.walk(os.path.dirname(xbe))) >= GAME_FILES:
                found.setdefault(identity(xbe), xbe)
    editions = {}
    for sha, _, edition, profile in rows:
        editions.setdefault(edition, []).append((profile, found.get(sha)))
    missing = [e for e, builds in editions.items() if not any(path for _, path in builds)]
    for e in missing:
        print('no game of %s (%s)' % (e, ', '.join(p for p, _ in editions[e])))
    print('%d of %d editions have their game' % (len(editions) - len(missing), len(editions)))
    return 1 if missing else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
