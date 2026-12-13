"""The replacements written from the library's disassembly but not yet seen running: every HLE_IMPL_STATIC_ONLY in
loader/src (d3d/dispatch.h HleImpl::static_only), with where its comparison is written down. Their first call is logged
("hle: first call of ..."); the mark comes off, with that run's log, once it has run right.

Usage: python -I tools/static_only.py
"""
import os
import re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'loader', 'src')
MARK = re.compile(r'HLE_IMPL_STATIC_ONLY\(\s*([\w:]+)\s*,\s*"([^"]*)"\s*\)')


def main():
    found = []
    for dirpath, _, files in os.walk(ROOT):
        for f in files:
            if f.endswith(('.cpp', '.h', '.inc')) and f != 'dispatch.h':
                path = os.path.join(dirpath, f)
                for m in MARK.finditer(open(path, encoding='utf-8').read()):
                    found.append((os.path.relpath(path, ROOT).replace('\\', '/'), m[1], m[2]))
    for path, fn, where in sorted(found):
        print('%-40s %-45s %s' % (path, fn, where))
    print('%d replacement(s) statically checked only' % len(found))


if __name__ == '__main__':
    main()
