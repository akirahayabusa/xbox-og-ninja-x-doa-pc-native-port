"""Every place where the port's code calls the game's is reviewed (tools/game_calls.txt; docs/49).

The pass scheduler may stop a thread for as long as it likes in the game's code (kernel/pass.cpp preempt_thread). Where the
port's code has called that code, whatever lock the caller holds is held as long: another thread that needs it stands still,
and with it the game. So each such call has a line in the list that says on which thread it is made and why no lock of the
port's is held there, or why the thread cannot be stopped (at IRQL 2 and above it is not).

What is taken for such a call: a cast to a pointer to a function of the game's calling conventions, the call of a callback or
routine the game gave (by its name), and `call [address]` in inline assembly. A new one, or a line of the list whose call is
gone: exit status 1.

Usage: python -I tools/check_game_calls.py
"""
import os
import re
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(TOOLS, '..', 'loader', 'src')
LIST = os.path.join(TOOLS, 'game_calls.txt')
CALL = re.compile(r'\([\w ]+\(__(?:cdecl|stdcall|fastcall|thiscall) ?\*\)\([^()]*\)\)'         # (void(__cdecl *)(int))
                  r'|\(\w+Fn\)\(uintptr_t\)'                                                    # (SoundFn)(uintptr_t)
                  r'|\b(?!apc_routine|gpu_callback|TrySubmit)(?:\w*[cC]allback|\w*[rR]outine|cb)\)?\((?!void)'  # c.o->callback(
                  r'|\bg_idle_pass\('
                  r'|\bcall dword ptr\b')
DECLARATION = re.compile(r'^\s*(?:typedef|using|struct|class|(?:static |extern "C" )*[\w:<>*]+ (?:__\w+ )?\w+\()(?!.*[;}]\s*$)')


def main():
    listed = {}
    for n, line in enumerate(open(LIST, encoding='utf-8'), 1):
        if line.strip() and not line.startswith('#'):
            path, code, why = (x.strip() for x in line.split(' | '))
            listed[path, code] = [n, why, 0]
    wrong = []
    for folder, _, files in os.walk(ROOT):
        for name in files:
            if not name.endswith(('.cpp', '.h')):
                continue
            path = os.path.relpath(os.path.join(folder, name), ROOT).replace('\\', '/')
            for n, line in enumerate(open(os.path.join(folder, name), encoding='utf-8', errors='replace'), 1):
                line = re.sub(r'//.*', '', re.sub(r'"[^"]*"', '""', line)).strip()
                if not CALL.search(line) or DECLARATION.search(line):
                    continue
                entry = next((e for (p, code), e in listed.items() if p == path and code in line), None)
                if entry:
                    entry[2] += 1
                else:
                    wrong.append('%s:%d: a call of the game\'s code that nobody has reviewed: %s' % (path, n, line))
    wrong += ['tools/game_calls.txt:%d: no such call any more: %s: %s' % (e[0], p, c) for (p, c), e in listed.items() if not e[2]]
    for w in wrong:
        print('  ' + w)
    print('check_game_calls: %d calls, %d problems' % (sum(e[2] for e in listed.values()), len(wrong)))
    return 1 if wrong else 0


if __name__ == '__main__':
    sys.exit(main())
