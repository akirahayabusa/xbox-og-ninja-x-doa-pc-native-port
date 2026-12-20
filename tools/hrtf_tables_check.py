r"""Are the sound library's HRTF tables still the game's own when the mixer reads them?

The tables stand in the middle of the library's code, and some lists of its functions took a piece of them for a
function: up to 1.2.2 a stop was written there, so Ninja Gaiden Black (all but the European one), DOA1 and 2004 with its
update played one direction with a damaged filter, and 2004's Japanese demo read a damaged index ("29928 filters").
docs/05 section 14.

Each program starts with an empty hard disk and is ended as soon as its log names the tables. It passes when:
  - the checksum its log gives of the tables in memory, decoded a moment before, is that of the XBE file's own bytes;
  - there are 1111 filters;
  - --hooks-dump shows nothing written in the tables: a function listed there is marked W (left alone), none other.
That the programs run on without a fault is ngb_checks.ps1's and doa_checks.ps1's to say.
A program whose tables the loader does not find has no HRTF; only the ones marked so below may do that.

  python -I tools/hrtf_tables_check.py BIN OUT FOLDER[,FOLDER...] [--only x21,doa1] [--allow-missing]
BIN: the programs' folder. The folders hold the unpacked games (x21\, ng04\, dou\, doa3\, tenchu3\ ...). OUT gets each
program's log and dump. Exit status 1 if one fails or is missing. All of them take about two minutes.
"""
import glob
import os
import re
import shutil
import struct
import subprocess
import sys
import time
import winreg

PREFS = r'Software\Microsoft\DirectX\UserGpuPreferences'  # the loader writes its program in there
NGB, NG04 = 'Ninja Gaiden Black.exe', 'Ninja Gaiden.exe'
DOA3, TENCHU = 'Dead or Alive 3.exe', 'Tenchu Return from Darkness.exe'
# name, program, game, whether its tables are found (docs/05 section 13)
GAMES = [(n, NGB, n + r'\default.xbe', True) for n in ('x21', 'us', 'us_retail', 'eu', 'jk', 'jp_x21', 'va_x2')] + [
    ('ng04', NG04, r'ng04\default.xbe', True),
    ('ng04tu', NG04, r'ng04\default_tu.xbe', True),
    ('ng04_eu', NG04, r'ng04_eu\default.xbe', True),
    ('ng04_jpd', NG04, r'ng04_jpd\default.xbe', True),
    ('doa1', 'Dead or Alive 1 Ultimate.exe', r'dou\Doa1.xbe', True),
    ('doa2', 'Dead or Alive 2 Ultimate.exe', r'dou\DOA2.xbe', True),
    ('doa3', DOA3, r'doa3\default.xbe', False),
    ('doa3eu', DOA3, r'doa3eu\Default.xbe', True),
    ('doa3jp', DOA3, r'doa3jp\Default.xbe', True),
    ('doa3as', DOA3, r'doa3as\default.xbe', True),
    ('doax', 'Dead or Alive Xtreme Beach Volleyball.exe', r'doax\default.xbe', False),
    ('tenchu_us', TENCHU, r'tenchu3\disc_us\default.xbe', True),
    ('tenchu_uk', TENCHU, r'tenchu3\disc_eu\UK.xbe', True),  # (the European disc's default.xbe only picks one of the two)
    ('tenchu_fr', TENCHU, r'tenchu3\disc_eu\France.xbe', True),
    ('tenchu_jp', TENCHU, r'tenchu3\disc_jp\default.xbe', True),
]
FILTERS, INDEX_BYTES, SECONDS = 1111, 61 * 31 * 2, 35
FOUND = re.compile(r"HRTF: the library's tables at 0x([0-9a-f]+) \(index\) and 0x([0-9a-f]+) \((\d+) filters.*checksum ([0-9a-f]{8})")

NONE = "HRTF: the library's tables were not found"


def file_bytes(xbe, addr, n):
    """n bytes of the XBE file at an address, through its section table."""
    base, = struct.unpack_from('<I', xbe, 0x104)
    count, at = struct.unpack_from('<II', xbe, 0x11C)
    for i in range(count):
        _, va, _, raw, raw_size = struct.unpack_from('<5I', xbe, at - base + i * 0x38)
        if va <= addr and addr + n <= va + raw_size:
            return xbe[raw + addr - va:raw + addr - va + n]
    raise ValueError('0x%08x is in no section' % addr)


def fnv1a(data):
    h = 2166136261
    for b in data:
        h = (h ^ b) * 16777619 & 0xFFFFFFFF
    return h


def judge(text, dump, xbe, found_expected):
    """What is wrong with one run, and what to say of it."""
    bad = []
    m = FOUND.search(text)
    if not m:
        if NONE not in text:
            bad.append('its log says nothing of the HRTF tables in %d seconds' % SECONDS)
        elif found_expected:
            bad.append('its HRTF tables were not found')
        return bad, 'no HRTF here'
    index, blocks, filters = int(m[1], 16), int(m[2], 16), int(m[3])
    if filters != FILTERS:
        bad.append('%d filters, not %d' % (filters, FILTERS))
    own = fnv1a(file_bytes(xbe, index, INDEX_BYTES) + file_bytes(xbe, blocks, FILTERS * 64))
    if int(m[4], 16) != own:
        bad.append("the tables read are not the file's: checksum %s, the file's %08x" % (m[4], own))
    left = []
    if not dump:
        bad.append('no dump of the hooks')
    for line in dump.splitlines():
        addr, kind, name = (line.split(' ', 2) + [''])[:3]
        a = int(addr, 16)
        if index <= a < index + INDEX_BYTES or blocks <= a < blocks + FILTERS * 64:
            if kind == 'W':
                left.append('0x' + addr)
            else:
                bad.append('%s (0x%s, %s) was written into the tables' % (name, addr, kind))
    return bad, "%d filters, the file's own bytes (%s)%s" % (filters, m[4], ', left alone: ' + ' '.join(left) if left else '')


def running(exe):
    """The processes of this copy of the program (a game may start itself again)."""
    q = '@(Get-Process | Where-Object { $_.Path -eq \'%s\' }).Id -join " "' % exe.replace("'", "''")
    return [int(x) for x in subprocess.run(['powershell', '-NoProfile', '-Command', q], capture_output=True, text=True).stdout.split()]


def run(name, prog, xbe, found_expected, bin_, out):
    d = os.path.join(out, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(os.path.join(d, 'bin'))
    os.makedirs(os.path.join(d, 'hdd'))
    for f in (prog, 'hayabusa.dll'):
        shutil.copy(os.path.join(bin_, f), os.path.join(d, 'bin'))
    exe = os.path.join(d, 'bin', prog)
    dump = os.path.join(d, 'hooks.txt')

    def log():
        return ''.join(open(f, encoding='utf-8', errors='replace').read() for f in sorted(glob.glob(os.path.join(d, 'run*.log'))))

    subprocess.Popen([exe, xbe, '--hdd', os.path.join(d, 'hdd'), '--log', os.path.join(d, 'run.log'), '--hooks-dump', dump,
                      '--offline', '--background', '--window', '1280x720', '--shot-every', '100000000', '--timeout', str(SECONDS)],
                     cwd=os.path.join(d, 'bin'))
    end = time.time() + SECONDS
    while time.time() < end:
        text = log()
        if (FOUND.search(text) or NONE in text) and os.path.exists(dump): # (the dump is written before the game's first instruction)
            break
        time.sleep(0.5)
    while (ids := running(exe)): # this check's own copy of the program, by its path
        for i in ids:
            subprocess.run(['taskkill', '/F', '/PID', str(i)], capture_output=True)
        time.sleep(0.5)
    with winreg.CreateKey(winreg.HKEY_CURRENT_USER, PREFS) as k:
        try:
            winreg.DeleteValue(k, exe)
        except FileNotFoundError:
            pass
    result = judge(log(), open(dump, encoding='utf-8', errors='replace').read() if os.path.exists(dump) else '', open(xbe, 'rb').read(), found_expected)
    shutil.rmtree(os.path.join(d, 'bin'), ignore_errors=True)
    shutil.rmtree(os.path.join(d, 'hdd'), ignore_errors=True)
    return result


def main():
    a, only, allow = [], [], False
    it = iter(sys.argv[1:])
    for x in it:
        if x == '--only':
            only = next(it).split(',')
        elif x == '--allow-missing':
            allow = True
        else:
            a.append(x)
    if len(a) < 3:
        sys.exit(__doc__)
    bin_, out = os.path.abspath(a[0]), os.path.abspath(a[1])
    folders = [os.path.abspath(p) for p in ','.join(a[2:]).split(',') if p]
    if set(only) - {g[0] for g in GAMES}:
        sys.exit('no such program: ' + ', '.join(sorted(set(only) - {g[0] for g in GAMES})))
    failed = done = 0
    for name, prog, rel, found_expected in GAMES:
        if only and name not in only:
            continue
        xbe = next((os.path.join(f, rel) for f in folders if os.path.exists(os.path.join(f, rel))), None)
        if not xbe:
            print('%s: not in %s%s' % (name, ' or '.join(folders), ', left out' if allow else ''), flush=True)
            failed += not allow
            continue
        bad, said = run(name, prog, xbe, found_expected, bin_, out)
        done += 1
        failed += bool(bad)
        print('%s: %s' % (name, 'FAIL: ' + '; '.join(bad) if bad else said), flush=True)
    print('the HRTF tables: %s' % ('%d failed or missing' % failed if failed else '%d programs passed' % done))
    sys.exit(1 if failed or not done else 0)


if __name__ == '__main__':
    main()
