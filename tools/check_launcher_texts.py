"""The launcher's texts, each series as its pages show them (launcher/src/strings*.inc). Stops the build on:

- a text whose Chinese and English take other values (%s, %d ...: swprintf would read the wrong ones);
- a text no code names, and a series' own wording that is the shared one word for word (it would miss a later change);
- a series shown a text of another's: strings.inc's wording is the one every series gets unless strings_ng.inc,
  strings_doa.inc or strings_tenchu.inc has its own. Until 1.2.5 Dead or Alive's Online help spoke of the Ranking menu and
  Tenchu 3's shape help of ultrawides;
- a long sentence written twice: it goes in strings_parts.h once, and each text that says it names the part (until 1.2.6
  the failed-update note was written in four texts, each its own way).

A text is read as the compiler joins it: literals and the parts of strings_parts.h, expanded.

Usage: python -I tools/check_launcher_texts.py
"""
import glob
import os
import re
import sys

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'launcher', 'src')
OWN = ('strings_ng.inc', 'strings_doa.inc', 'strings_tenchu.inc')
# What a series' pages must not say. Every text is looked at but those only shown with what the series lacks (ONLY_NG).
NOT_IN = {
    'strings_doa.inc': r'「排行榜」|Ranking|带鱼|ultrawide|21:9|chapter 1|第 ?[1一] ?章|屏幕白光|screen flashes',
    'strings_tenchu.inc': r'「排行榜」|Ranking|带鱼|ultrawide|21:9|chapter 1|第 ?[1一] ?章|屏幕白光|screen flashes|720×480|导出存档|导入、导出|exporting',
}
# Shown only for Ninja Gaiden (its shapes, move glow, Hurricane Packs, xRevive), or Dead or Alive's update card
ONLY_NG = re.compile(r'Aspect\d+Note|AspectSoon|(Help)?MoveFlash(Note)?|SubtitleNg04|HelpDlc|Dlc\w+|AskUninstall|\w*[Xx]revive\w*|'
                     r'ExportX|ExportDone|AskExport|HelpTu|Tu\w+|ResetFlash')
ENUM_RANGES = ('In', 'Nav')  # reached by adding to the first one
# A sentence this long, written in two places, is one to share (shorter ones are labels and the like)
LONG = {'zh': 20, 'en': 50}

TOKEN = re.compile(r'L"((?:[^"\\]|\\.)*)"|([A-Za-z_]\w*)|([(),])|(//[^\n]*)|\s+|(.)')


def unescape(s):
    return re.sub(r'\\(u[0-9a-fA-F]{4}|.)', lambda m: chr(int(m[1][1:], 16)) if m[1][0] == 'u' and len(m[1]) == 5
                  else {'n': '\n', 't': '\t'}.get(m[1], m[1]), s)


def tokens(src):
    """('s', text) for a literal, ('id', name), ('p', '(' ')' ','); comments dropped"""
    out = []
    for m in TOKEN.finditer(src):
        if m[1] is not None:
            out.append(('s', unescape(m[1])))
        elif m[2]:
            out.append(('id', m[2]))
        elif m[3]:
            out.append(('p', m[3]))
        elif m[5]:
            raise SystemExit('check_launcher_texts: cannot read %r in %r' % (m[5], src[max(0, m.start() - 40):m.end() + 40]))
    return out


def args(toks, i):
    """toks[i] is '(': the arguments split at top-level commas, and the index after ')'"""
    depth, cur, out = 0, [], []
    for j in range(i, len(toks)):
        t = toks[j]
        if t == ('p', '('):
            depth += 1
            if depth == 1:
                continue
        elif t == ('p', ')'):
            depth -= 1
            if depth == 0:
                out.append(cur)
                return out, j + 1
        elif t == ('p', ',') and depth == 1:
            out.append(cur)
            cur = []
            continue
        cur.append(t)
    raise SystemExit('check_launcher_texts: unclosed (')


def read_parts():
    """{name: (params, body tokens)} from strings_parts.h"""
    with open(os.path.join(SRC, 'strings_parts.h'), encoding='utf-8') as f:
        src = re.sub(r'\\\n', ' ', f.read())  # a #define continued on the next lines
    parts = {}
    for m in re.finditer(r'(?m)^#define (P(?:ZH|EN)_\w+)(\(([^)]*)\))?[ \t]+(.*)$', src):
        params = [p.strip() for p in m[3].split(',')] if m[2] else None
        parts[m[1]] = (params, tokens(m[4]))
    return parts


def expand(toks, parts, env=None):
    """The text the compiler makes of these tokens"""
    out, i = '', 0
    while i < len(toks):
        kind, v = toks[i]
        if kind == 's':
            out += v
            i += 1
        elif kind == 'id' and env and v in env:
            out += env[v]
            i += 1
        elif kind == 'id' and v in parts:
            params, body = parts[v]
            if params is None:
                out += expand(body, parts)
                i += 1
            else:
                a, i = args(toks, i + 1)
                if len(a) != len(params):
                    raise SystemExit('check_launcher_texts: %s takes %d values' % (v, len(params)))
                out += expand(body, parts, dict(zip(params, (expand(x, parts, env) for x in a))))
        else:
            raise SystemExit('check_launcher_texts: %r in a text is neither a literal nor a part' % (v,))
    return out


def entries(name):
    """[(key, [argument tokens])] as written in the file"""
    with open(os.path.join(SRC, name), encoding='utf-8') as f:
        toks = tokens(f.read())
    out, i = [], 0
    while i < len(toks):
        if toks[i] == ('id', 'X') and i + 1 < len(toks) and toks[i + 1] == ('p', '('):
            a, i = args(toks, i + 1)
            out.append((a[0][0][1], a[1:]))
        else:
            i += 1
    return out


def sentences(text, lang):
    """the whole sentences of a text: a piece with no end of its own (a name given to a part, the start of a sentence a
    part ends) is not one"""
    cut = r'(?<=[。！？；])|\n' if lang == 'zh' else r'(?<=[.!?;])\s+|\n'
    ends = '。！？；：' if lang == 'zh' else '.!?;:'
    return [s.strip() for s in re.split(cut, text) if len(s.strip()) >= LONG[lang] and s.strip()[-1] in ends]


def written(toks):
    """The runs of adjacent literals in these tokens: what is written there, not taken from a part"""
    runs, cur = [], ''
    for kind, v in toks:
        if kind == 's':
            cur += v
        else:
            runs.append(cur)
            cur = ''
    return [r for r in runs + [cur] if r]


def main():
    parts = read_parts()
    files = {name: entries(name) for name in ('strings.inc',) + OWN}
    table = {name: {key: tuple(expand(a, parts) for a in al) for key, al in e} for name, e in files.items()}
    shared = table['strings.inc']
    code = ''
    for path in glob.glob(os.path.join(SRC, '*.cpp')) + glob.glob(os.path.join(SRC, '*.h')):
        with open(path, encoding='utf-8') as f:
            code += f.read()
    used = set(re.findall(r'\bStr::(\w+)', code))
    bad = []
    for name, t_all in table.items():
        for key, t in t_all.items():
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
        for key, t in {**shared, **table[name]}.items():
            m = None if ONLY_NG.fullmatch(key) else re.search(words, ' '.join(t))
            if m:
                bad.append('%s: its pages would show "%s" in %s' % (name, m[0], key))
    # each long sentence written once: in a text or in a part
    where = {}
    places = [('%s %s' % (name, key), al) for name, e in files.items() for key, al in e]
    places += [(p, [body]) for p, (_, body) in parts.items()]
    for place, al in places:
        for lang, a in zip(('zh', 'en'), al) if not place.startswith('P') else [(place[1:3].lower(), al[0])]:
            for run in written(a):
                for s in sentences(run, lang):
                    where.setdefault(s, []).append(place)
    for s, at in where.items():
        if len(at) > 1:
            bad.append('written %d times (%s), make it a part: %s' % (len(at), ', '.join(at), s))
    for b in bad:
        print('check_launcher_texts:', b)
    print('check_launcher_texts: %d texts, %d parts, %d problems' % (sum(map(len, table.values())), len(parts), len(bad)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    sys.exit(main())
