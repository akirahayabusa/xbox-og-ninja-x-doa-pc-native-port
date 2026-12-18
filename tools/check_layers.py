"""The loader's layers keep to their order (docs/35 §2.1): games/ > xdk/ > the shared code (core).

- core (loader/src outside games/ and xdk/) includes nothing from games/ but the registry (games/games.h: install_game,
  GameHooks), names no build (kProfile...) and no game's own program kind (Program::Arcade, ::Snes), and asks no program
  which game it is (Game::, running_game, a title ID compared) outside game_features.cpp, which defines running_game for
  the games: what a game needs it sets in GameHooks from its install, or a field of its BuildProfile says (docs/43);
- core includes no HLE table (a game's rows, *_table(s).inc, *_functions.inc, *_rows.inc, auxtab/): the tables are data a
  game registers (d3d/dispatch.h hle_register), the core files name their replacements only (HLE_IMPL);
- core includes nothing of xdk/ but the layers' choice (xdk/xdk.h): what it calls of a layer is xdk_hooks.h, a core header;
- xdk/ includes nothing from games/ and asks no program which game it is either: it is chosen by the XDK version;
- loader/CMakeLists.txt names no game's sources or programs: each game's are in its games/<game>/game.cmake;
- neither names a game's own disc files (videos, archives, sound banks): which file a game opens is its own code's
  business (games.h GameHooks; BLACK's --skip-videos once sat in kernel/k_file.cpp).

Anything found: exit status 1. (Up to docs/35 step 3 E an ALLOWED list kept what was still so; it is empty now and gone:
a new exception is a design question, not a line here.)

Usage: python -I tools/check_layers.py
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'loader', 'src')
INCLUDE_OK = {'games/games.h'}
ASK_OK = {'game_features.cpp', 'game_features.h'}  # running_game, defined for the games
ASK = re.compile(r'\bGame::\w+|\brunning_game\s*\(|\btitle_id\s*==|\bkTitle\w+\b|\bkProfile[A-Z]\w*|\bProgram::(?:Arcade|Snes)\b')
CMAKE = os.path.join(ROOT, '..', 'CMakeLists.txt')
CMAKE_GAME = re.compile(r'src/games/[a-z0-9_]+/|^\s*ngb_game_program\s*\(')
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"')
TABLE = re.compile(r'(?:^|/)(?:auxtab/|[^/]*_(?:tables?|functions|rows)\.inc$)')
XDK_OK = {'xdk/xdk.h'}
DISC_FILE = re.compile(r'"[^"\n]*\.(?:xmv|sfd|afs|xpr|wmv|bik|xwb|xsb|rws|txd)"', re.I)

def code_lines(text):
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group().count('\n'), text, flags=re.S)
    return [re.sub(r'//.*', '', l) for l in text.split('\n')]


def main():
    found = []
    for dirpath, _, files in os.walk(ROOT):
        for f in files:
            if not f.endswith(('.cpp', '.h', '.inc')):
                continue
            rel = os.path.relpath(os.path.join(dirpath, f), ROOT).replace('\\', '/')
            if rel.startswith('games/'):
                continue
            layer = 'xdk' if rel.startswith('xdk/') else 'core'
            raw = open(os.path.join(dirpath, f), encoding='utf-8', errors='replace').read()
            for n, line in enumerate(code_lines(raw), 1):
                m = INCLUDE.match(line)
                if m and m.group(1).startswith('games/') and (layer == 'xdk' or m.group(1) not in INCLUDE_OK):
                    found.append('%s:%d: includes %s' % (rel, n, m.group(1)))
                    continue
                if m and layer == 'core' and TABLE.search(m.group(1)):
                    found.append('%s:%d: includes an HLE table: %s' % (rel, n, m.group(1)))
                    continue
                if m and layer == 'core' and m.group(1).startswith('xdk/') and m.group(1) not in XDK_OK:
                    found.append('%s:%d: includes a layer\'s own: %s (core calls a layer through xdk_hooks.h)' % (rel, n, m.group(1)))
                    continue
                if layer == 'core' and os.path.basename(rel) in ASK_OK and '/' not in rel:
                    continue
                for a in ASK.finditer(line):
                    found.append('%s:%d: asks which game it is: %s' % (rel, n, line.strip()))
                for d in DISC_FILE.finditer(line):
                    found.append('%s:%d: names a game\'s disc file: %s' % (rel, n, d.group()))
    for n, line in enumerate(open(CMAKE, encoding='utf-8').read().split('\n'), 1):
        if CMAKE_GAME.search(re.sub(r'#.*', '', line)):
            found.append('loader/CMakeLists.txt:%d: names a game\'s sources or programs (its game.cmake): %s' % (n, line.strip()))
    print('layer rules broken: %d' % len(found))
    for l in found:
        print('  ' + l)
    sys.exit(1 if found else 0)


if __name__ == '__main__':
    main()
