r"""What the game program sets up before a game's first instruction, per build: the proof a restructuring kept the
install order (docs/43 stage 1-4, docs/46 R1).

Everything the program logs on its main thread before "starting XBE entry point" (the build found, the hooks, the HLE
tables, the game's patches, the kernel's set-up) is kept with the time, the thread id and this run's folders taken
out, and lines that change from run to run (the GPU preference set the first time) left out. Two such sets from two
builds of the program, compared line by line, must be equal unless a change meant otherwise.

  python -I tools/startup_log.py run LIST BIN OUT     run each line of LIST ("<program>.exe | <xbe>"; # comments)
                                                      from the folder BIN, offline, with an empty hard disk folder of
                                                      its own, for a few seconds; OUT\<n>.txt the set-up lines
  python -I tools/startup_log.py diff OUT_A OUT_B     the two runs' differences; exit status 1 if any
  python -I tools/startup_log.py keep LOG DIR NAME SAVE BASE
                                                      one log's set-up lines (DIR, its run's folder, written <RUN>): kept
                                                      as SAVE\NAME.setup.txt unless SAVE is -, compared in order with
                                                      BASE\NAME.setup.txt unless BASE is - (tools\ngb_checks.ps1 and
                                                      doa_checks.ps1, -SaveGames / -GameBaseline); prints the line count;
                                                      exit status 1 if the log stops before the entry point or differs

LIST is the machine's own (where its games are): keep it with the runs, not in the repository.
"""
import os
import re
import shutil
import subprocess
import sys

END = 'starting XBE entry point'
LINE = re.compile(r'^\s*\d+\.\d+ \[\s*(\d+)\] (.*)$')
VOLATILE = re.compile(r'^gpu: ')


def setup_lines(log, run_dir):
    out, main_tid = [], None
    run_names = [run_dir]
    try:
        run_names.append(os.path.relpath(run_dir)) # how a program started here names it; none on another drive
    except ValueError:
        pass
    for raw in open(log, encoding='utf-8', errors='replace'):
        m = LINE.match(raw.rstrip('\n'))
        if not m:
            continue
        tid, text = m.groups()
        main_tid = main_tid or tid
        if tid != main_tid:
            continue
        if VOLATILE.match(text):
            continue
        for d in run_names:
            text = text.replace(d, '<RUN>')
        out.append(text)
        if text.startswith(END):
            return out, True
    return out, False


def run(list_file, bin_dir, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    n = 0
    for line in open(list_file, encoding='utf-8'):
        line = line.split('#', 1)[0].strip()
        if not line:
            continue
        exe, xbe = [p.strip() for p in line.split('|', 1)]
        n += 1
        work = os.path.abspath(os.path.join(out_dir, '_run%d' % n))
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(os.path.join(work, 'hdd'))
        log = os.path.join(work, 'run.log')
        cmd = [os.path.join(bin_dir, exe), xbe, '--hdd', os.path.join(work, 'hdd'), '--log', log, '--offline',
               '--background', '--timeout', '6']
        try:
            subprocess.run(cmd, cwd=bin_dir, timeout=60, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        except subprocess.TimeoutExpired:
            print('%d: %s did not stop by itself' % (n, exe))
        lines, whole = setup_lines(log, work) if os.path.exists(log) else ([], False)
        with open(os.path.join(out_dir, '%d.txt' % n), 'w', encoding='utf-8', newline='\n') as f:
            f.write('# %s | %s\n' % (exe, xbe))
            f.write('\n'.join(lines) + '\n')
        print('%d: %s | %s: %d set-up lines%s' % (n, exe, os.path.basename(xbe), len(lines), '' if whole else ' (no entry point reached)'))
        shutil.rmtree(work, ignore_errors=True)


def keep(log, run_dir, name, save, base):
    import difflib
    lines, whole = setup_lines(log, os.path.abspath(run_dir)) if os.path.exists(log) else ([], False)
    if not whole:
        print('%s: the log does not reach the entry point (%s)' % (name, log))
        sys.exit(1)
    text = '\n'.join(lines) + '\n'
    save, base = ('' if save == '-' else save), ('' if base == '-' else base) # PowerShell 5.1 drops "" arguments
    if save:
        os.makedirs(save, exist_ok=True)
        open(os.path.join(save, name + '.setup.txt'), 'w', encoding='utf-8', newline='\n').write(text)
    if base:
        path = os.path.join(base, name + '.setup.txt')
        if not os.path.exists(path):
            print('%s: no set-up baseline %s' % (name, path))
            sys.exit(1)
        want = open(path, encoding='utf-8').read()
        if want != text: # in order: what is set up when matters too
            print('%s: set up differently from %s' % (name, path))
            for l in difflib.unified_diff(want.split('\n'), text.split('\n'), 'baseline', 'this run', lineterm='', n=1):
                print('  ' + l)
            sys.exit(1)
    print(len(lines))


def diff(a, b):
    import difflib
    bad = 0
    names = sorted({f for f in os.listdir(a) if f.endswith('.txt')} | {f for f in os.listdir(b) if f.endswith('.txt')},
                   key=lambda f: int(f[:-4]) if f[:-4].isdigit() else 0)
    for f in names:
        pa, pb = os.path.join(a, f), os.path.join(b, f)
        la = open(pa, encoding='utf-8').read().split('\n') if os.path.exists(pa) else []
        lb = open(pb, encoding='utf-8').read().split('\n') if os.path.exists(pb) else []
        d = list(difflib.unified_diff(la, lb, a + '/' + f, b + '/' + f, lineterm='', n=1))
        print('%s: %s' % (f, (la[0] if la else lb[0]) + (': same' if not d else ': %d lines differ' % sum(
            1 for l in d if l[:1] in '+-' and l[:3] not in ('+++', '---')))))
        for l in d:
            print('    ' + l)
        bad += bool(d)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    if len(sys.argv) == 5 and sys.argv[1] == 'run':
        run(*sys.argv[2:])
    elif len(sys.argv) == 4 and sys.argv[1] == 'diff':
        diff(*sys.argv[2:])
    elif len(sys.argv) == 7 and sys.argv[1] == 'keep':
        keep(*sys.argv[2:])
    else:
        print(__doc__)
        sys.exit(2)
