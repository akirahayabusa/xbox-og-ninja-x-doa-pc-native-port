"""The launcher's texts, each series as its pages show them (launcher/src/strings*.inc). Stops the build on:

- a text whose Chinese and English take other values (%s, %d ...: swprintf would read the wrong ones);
- a text no code names, and a series' own wording that is the shared one word for word (it would miss a later change);
- a series shown a text of another's: strings.inc's wording is Ninja Gaiden's, and a series without its own gets it.
  Until 1.2.5 Dead or Alive's Online help spoke of the Ranking menu and Tenchu 3's shape help of ultrawides.

Usage: python -I tools/check_launcher_texts.py
"""
import glob
import os
import re
import sys

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'launcher', 'src')
# What a series' pages must not say. Every text is looked at but those only shown with what the series lacks (ONLY_NG).
NOT_IN = {
    'strings_doa.inc': r'「排行榜」|Ranking|带鱼|ultrawide|21:9|chapter 1|第 ?[1一] ?章|屏幕白光|screen flashes',
    'strings_tenchu.inc': r'「排行榜」|Ranking|带鱼|ultrawide|21:9|chapter 1|第 ?[1一] ?章|屏幕白光|screen flashes|720×480|导出存档|导入、导出|exporting',
}
# Shown only for Ninja Gaiden (its shapes, move glow, Hurricane Packs, xRevive), or Dead or Alive's update card
ONLY_NG = re.compile(r'Aspect\d+Note|AspectSoon|(Help)?MoveFlash(Note)?|SubtitleNg04|HelpDlc|Dlc\w+|AskUninstall|\w*[Xx]revive\w*|'
                     r'ExportX|ExportDone|AskExport|HelpTu|Tu\w+')
ENUM_RANGES = ('In', 'Nav')  # reached by adding to the first one


def texts(name):
    """{text: (zh, en)} as written in the source, literals joined"""
    with open(os.path.join(SRC, name), encoding='utf-8') as f:
        lines = ['' if l.lstrip().startswith('//') else l for l in f.read().split('\n')]
    out = {}
    for block in re.split(r'(?m)^(?=X\()', '\n'.join(lines))[1:]:
        cut = block.index(',')
        parts = ['']
        for m in re.finditer(r'L"((?:[^"\\]|\\.)*)"|\b(UPDATE_FAILED_\w+)\b|(,)', block[cut + 1:]):
            if m[3]:
                parts.append('')
            else:
                parts[-1] += m[1] if m[1] is not None else '<%s>' % m[2][:13]
        out[block[2:cut].strip()] = tuple(p for p in parts if p)
    return out


def main():
    shared = texts('strings.inc')
    own = {name: texts(name) for name in NOT_IN}
    code = ''
    for path in glob.glob(os.path.join(SRC, '*.cpp')) + glob.glob(os.path.join(SRC, '*.h')):
        with open(path, encoding='utf-8') as f:
            code += f.read()
    used = set(re.findall(r'\bStr::(\w+)', code))
    bad = []
    for name, table in [('strings.inc', shared)] + list(own.items()):
        for key, t in table.items():
            if len(t) != 2:
                bad.append('%s %s: %d wordings, not two' % (name, key, len(t)))
                continue
            zh, en = (re.findall(r'%[-0-9.]*(?:l?[sduf]|g)', x) for x in t)
            if zh != en:
                bad.append('%s %s: Chinese takes %s, English %s' % (name, key, zh, en))
            if key not in shared:
                bad.append('%s %s: not in strings.inc' % (name, key))
            elif name == 'strings.inc':
                if key not in used and not re.match(r'(%s)[A-Z]' % '|'.join(ENUM_RANGES), key):
                    bad.append('strings.inc %s: no code names it' % key)
            elif t == shared[key]:
                bad.append('%s %s: the same as strings.inc' % (name, key))
    for name, words in NOT_IN.items():
        for key, t in {**shared, **own[name]}.items():
            m = None if ONLY_NG.fullmatch(key) else re.search(words, ' '.join(t))
            if m:
                bad.append('%s: its pages would show "%s" in %s' % (name, m[0], key))
    for b in bad:
        print('check_launcher_texts:', b)
    print('check_launcher_texts: %d texts, %d problems' % (len(shared) + sum(map(len, own.values())), len(bad)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    sys.exit(main())
