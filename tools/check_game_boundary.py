"""What game knowledge the shared code still holds (docs/43, docs/46 R1): a report, not a gate (exit status 0).

check_layers.py is the gate for the rules that hold today; this one counts what docs/43 moves out of the shared code
(loader/src outside games/ and xdk/) step by step, so each step can show its numbers going down:

- includes of games/ (games/games.h, games/patch_sites.h, the profiles) and of build_profile.h / game_features.h;
- program kinds asked (Program::): the platform's roles (Main, Boot, Dashboard, Updater, Downloader) apart from a
  game's own (Snes, Arcade);
- builds named (kProfile*), a game's install functions called (those games/games.h declares), the Patches fields;
- the builds described in build_profile.h, the rows of shared/known_xbes.inc and shared/known_games.inc;
- (for information) the DirectSound library's code found by its bytes in the shared audio code: the library's, in
  whatever game links it (docs/46 R5), not a game's;
- loader/CMakeLists.txt lines naming a game's sources or programs;
- BuildProfile fields nothing reads.

Usage: python -I tools/check_game_boundary.py [--list]   (--list: every place, not only the counts)
"""
import glob
import os
import re
import sys

REPO = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(REPO, 'loader', 'src')
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"')
ROLES = {'Main', 'Boot', 'Dashboard', 'Updater', 'Downloader'}


def code_lines(text):
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group().count('\n'), text, flags=re.S)
    return [re.sub(r'//.*', '', l) for l in text.split('\n')]


def sources():
    for dirpath, _, files in os.walk(SRC):
        for f in sorted(files):
            if f.endswith(('.cpp', '.h', '.inc')):
                path = os.path.join(dirpath, f)
                yield os.path.relpath(path, SRC).replace('\\', '/'), open(path, encoding='utf-8', errors='replace').read()


def main():
    show = '--list' in sys.argv[1:]
    all_src = dict(sources())
    core = {rel: text for rel, text in all_src.items() if not rel.startswith(('games/', 'xdk/'))}
    games_h = all_src.get('games/games.h', '')
    # the per-game installs games/games.h declares (install_game is the contract: the one call the shared code makes)
    installs = sorted(set(re.findall(r'\bvoid\s+(install_\w+)\s*\(', '\n'.join(code_lines(games_h)))) - {'install_game'})
    install_call = re.compile(r'\b(' + '|'.join(installs) + r')\s*\(') if installs else None

    found = {}  # category -> places
    def put(cat, place):
        found.setdefault(cat, []).append(place)

    for rel, text in sorted(core.items()):
        describes = os.path.basename(rel) in ('build_profile.h', 'game_features.h', 'game_features.cpp')
        for n, line in enumerate(code_lines(text), 1):
            where = '%s:%d' % (rel, n)
            m = INCLUDE.match(line)
            if m:
                inc = m.group(1)
                if inc.startswith('games/'):
                    put('includes games/', '%s %s' % (where, inc))
                elif inc in ('build_profile.h', 'game_features.h') and not describes:
                    put('includes ' + inc, where)
                continue
            if describes:
                continue  # the files that describe the builds and choose the features: counted below as a whole
            for p in re.findall(r'\bProgram::(\w+)', line):
                put('asks the program role (Program::%s)' % p if p in ROLES else "asks a game's own program kind (Program::%s)" % p, where)
            for p in re.findall(r'\bkProfile[A-Z]\w*', line): # a build's profile (kProfiles: shader models)
                put('names a build (kProfile*)', '%s %s' % (where, p))
            if install_call:
                for p in install_call.findall(line):
                    put("calls a game's install function", '%s %s' % (where, p))
            if re.search(r'\bpatches_for\s*\(|\bpt\.\w+', line):
                put('uses the Patches fields', where)
        if rel.startswith('audio/'):
            for name in sorted(set(re.findall(r'\b(k\w*Pattern\w*)\s*\[\]\s*=', '\n'.join(code_lines(text))))):
                put('(info) DirectSound code found by its bytes (the library\'s)', '%s %s' % (rel, name))

    bp = '\n'.join(code_lines(core.get('build_profile.h', '')))
    profiles = len(re.findall(r'\bBuildProfile\s+kProfile\w+\s*=', bp)) # in the shared header (0 since docs/43 stage 2)
    game_profiles = 0 # in the games' own (games/<game>/profiles.h)
    for f in glob.glob(os.path.join(REPO, 'loader', 'src', 'games', '*', 'profiles.h')):
        game_profiles += len(re.findall(r'\bBuildProfile\s+kProfile\w+\s*=', open(f, encoding='utf-8').read()))
    fields = re.search(r'struct BuildProfile\s*\{(.*?)\n\};', bp, re.S)
    unread = []
    if fields:
        everything_else = '\n'.join(t for r, t in all_src.items() if r != 'build_profile.h')
        for name in re.findall(r'[\w\s\*:<>]+?\b(\w+)\s*(?:\[\d+\])?\s*(?:=[^;]*)?;', fields.group(1)):
            if not re.search(r'(?:\.|->)\s*' + name + r'\b', everything_else):
                unread.append(name)
    gf = '\n'.join(code_lines(core.get('game_features.h', '')))
    patches = re.search(r'struct Patches\s*\{(.*?)\};', gf, re.S)
    n_patches = len(re.findall(r'\bbool\s+\w+', patches.group(1))) if patches else 0
    known_xbes = len(re.findall(r'^\s*X\(', open(os.path.join(REPO, 'shared', 'known_xbes.inc'), encoding='utf-8').read(), re.M))
    known_games = len(re.findall(r'^\s*G\(', open(os.path.join(REPO, 'shared', 'known_games.inc'), encoding='utf-8').read(), re.M))
    cmake = open(os.path.join(REPO, 'loader', 'CMakeLists.txt'), encoding='utf-8').read().split('\n')
    cmake_games = ['loader/CMakeLists.txt:%d' % (i + 1) for i, l in enumerate(cmake)
                   if re.search(r'src/games/[a-z0-9_]+/|^\s*ngb_game_program\s*\(\s*\w', re.sub(r'#.*', '', l)) # as check_layers.py
                   and not l.lstrip().startswith('#')
                   and 'function(' not in l]

    print('game knowledge in the shared code (docs/43; a report, not a gate)')
    for cat in sorted(found):
        print('  %-58s %4d' % (cat, len(found[cat])))
        if show:
            for p in found[cat]:
                print('      ' + p)
    print('  %-58s %4d' % ('builds described in build_profile.h (kProfile*)', profiles))
    print('  %-58s %4d' % ('builds described in games/<game>/profiles.h', game_profiles))
    print('  %-58s %4d' % ('Patches fields (game_features.h)', n_patches))
    print('  %-58s %4d' % ('rows of shared/known_xbes.inc', known_xbes))
    print('  %-58s %4d' % ('rows of shared/known_games.inc', known_games))
    print('  %-58s %4d' % ('loader/CMakeLists.txt lines naming a game', len(cmake_games)))
    if show:
        for p in cmake_games:
            print('      ' + p)
    print('  %-58s %4d  %s' % ('BuildProfile fields nothing reads', len(unread), ' '.join(unread)))


if __name__ == '__main__':
    main()
