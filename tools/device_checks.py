r"""Does every game go on after its Direct3D device is reset, and after it is made anew?

A player's driver hung in Xtreme, the port made a new device, and the picture stood while the music played on: an object
kept in a static of its own held the old device (ca22cbd). It showed only in a match, so each game here is driven into
play first; a title screen would have passed. In play, through --press-file: the device made anew twice (what is made on
demand after the first must be let go by the second), then a visibility test left open and a Reset (as after sleep).

A game passes when, each time:
  - the Reset succeeds, and the old device is released with 0 references left;
  - the new device draws, and is not refused what the old one had (no failed CreateDeviceEx, no fall back to COPY);
  - afterwards the game goes on: two pictures some seconds apart are not both black and not the same;
and the run has no unimplemented function, no unhandled exception, and ends at its timeout.

A menu's background can be a picture the game took once and does not draw again: up to 1.2.2 a Reset threw it away, and
the background came back black (Xtreme's bag after Alt+Enter). So one menu is opened too (STILL), the device reset behind
it, and the picture after must be the one before, but for what moves in the menu.

  python -I tools/device_checks.py BIN OUT NG_GAMES DOA_GAMES[,FOLDER...] [--only black,doax] [--gpu 1|2] [--ask LINE]
BIN: the programs' folder. NG_GAMES holds x21\ and ng04\; the DOA folders hold dou\, doa3\, doax\ and tenchu3\disc_us\
(as tools\doa_checks.ps1). OUT gets each game's log and pictures: look at them once when a game's keys change, a run that
never reached play proves little. A missing game stops the check. Exit status 1 if any game fails.
--ask: a line for the press file at the start of every run, to show that a fault is caught: --only doax-bag --ask cfg:keeppics:0
fails (the bag black, 2026-12-21), and so does --only tenchu --ask cfg:msstencil:0 on an Intel GPU (Tenchu 3 runs with MSAA: its
character select crashed there, d3d/draw.cpp begin_draw).

Shown to catch that fault (2026-12-20): with ca22cbd's line taken out of today's code again (cpu_rt_sys's keep_for_drop),
Xtreme fails with 1 reference left and the flip chain refused, the player's case; as one object left out counts as one,
no release too many hides it. The published 1.2.1, which has the fault in its source, passes; why is not known.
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
import zlib

PREFS = r'Software\Microsoft\DirectX\UserGpuPreferences'


def fight(a, b):
    return ''.join(',%ds:x*130,%ds:right*400,%ds:a*130' % (t, t + 1, t + 2) for t in range(a, b, 3))


# name, program, game, keys into play, the second play is reached
GAMES = [
    ('black', 'Ninja Gaiden Black.exe', r'x21\default.xbe', '', 130),  # its attract demo is play
    ('ng04', 'Ninja Gaiden.exe', r'ng04\default.xbe',
     '4220:start*1200,4460:a*600,4700:start*80,4940:a,5180:a,' + ','.join('%d:a' % (9480 + i * 360) for i in range(15)), 285),
    ('doa1', 'Dead or Alive 1 Ultimate.exe', r'dou\Doa1.xbe',
     '14s:start*130,18s:start*130,22s:a*130,26s:a*130,30s:a*130' + fight(34, 110), 60),
    ('doa2', 'Dead or Alive 2 Ultimate.exe', r'dou\default.xbe',  # installs first, about a minute
     '92s:start*130,95s:start*130,98s:start*130,101s:a*130,104s:a*130,107s:a*130,110s:a*130,113s:a*130' + fight(117, 190), 140),
    ('doa3', 'Dead or Alive 3.exe', r'doa3\default.xbe',
     '42s:start*130,46s:start*130,50s:start*130,53s:a*130,56s:a*130,59s:a*130' + fight(63, 130), 80),
    ('doax', 'Dead or Alive Xtreme Beach Volleyball.exe', r'doax\default.xbe',
     '40s:start*130,45s:start*130,49s:start*130,52s:down*130,55s:a*130,58s:a*130' + fight(61, 160), 108),
    ('tenchu', 'Tenchu Return from Darkness.exe', r'tenchu3\disc_us\default.xbe',
     '14s:start,18s:start,22s:a,28s:start,34s:a,40s:a,46s:a,54s:a,62s:a,70s:a,78s:start,86s:a,94s:a,104s:a,114s:a,124s:a,142s:a,162s:a,182s:a', 165),
]
# seconds after the first picture that is not black: what is asked. Each change is followed by two pictures.
STEPS = [(0, 'shot:0_before'), (2, 'recreate'), (9, 'shot:1_new_a'), (12, 'shot:1_new_b'), (14, 'recreate'),
         (21, 'shot:2_again_a'), (24, 'shot:2_again_b'), (26, 'visquery'), (27, 'reset'), (32, 'shot:3_reset_a'), (35, 'shot:3_reset_b')]
TAIL = 40
# The first picture is taken again while it is black, for this many seconds at most: the second play is reached is a guess,
# and 285 falls on the end of Ninja Gaiden 2004's loading (black in two runs of three, 1.3.0 the same, 2026-12-24)
LATE = 20
# a menu over a picture taken once: name, program, game, keys into it, the second it is open
STILL = [
    ('doax-bag', 'Dead or Alive Xtreme Beach Volleyball.exe', r'doax\default.xbe',  # a new vacation, its talk, the shop, the map, the bag
     # The shop's stock and talk are dealt at random: what timing moves (1.2.6 tells reads later) changes them, and one B
     # can fall in a line of talk and be used up there; three leave the shop whatever it said (2026-12-22)
     '28s:start,34s:a,43s:start,48s:a,59s:a,64s:a,69s:a,77s:a,' + ','.join('%ds:a' % t for t in range(83, 150, 3)) + ',156s:b,160s:b,164s:b,170s:x', 180),
]
STILL_STEPS = [(0, 'shot:0_open'), (3, 'reset'), (8, 'shot:1_reset')]
STILL_MOST = 15  # of 255, the mean difference: what moves in the menu made 1.5 at most, a black background 70 to 133


def png_rows(path):
    """The picture's bytes, unfiltered (8-bit RGB or RGBA, as the port writes them)."""
    b = open(path, 'rb').read()
    w, h, depth, kind = struct.unpack_from('>IIBB', b, 16)
    if depth != 8 or kind not in (2, 6):
        raise ValueError('%s: depth %d, colour type %d' % (path, depth, kind))
    at, data = 8, b''
    while at < len(b):
        n, t = struct.unpack_from('>I4s', b, at)
        if t == b'IDAT':
            data += b[at + 8:at + 8 + n]
        at += 12 + n
    raw, px = zlib.decompress(data), 3 if kind == 2 else 4
    stride, prev, rows = w * px, bytearray(w * px), []
    for y in range(h):
        f, row = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a, up, c = row[i - px] if i >= px else 0, prev[i], prev[i - px] if i >= px else 0
            if f == 1:
                row[i] = (row[i] + a) & 255
            elif f == 2:
                row[i] = (row[i] + up) & 255
            elif f == 3:
                row[i] = (row[i] + (a + up) // 2) & 255
            elif f == 4:
                p = a + up - c
                d = (abs(p - a), abs(p - up), abs(p - c))
                row[i] = (row[i] + (a if d[0] <= d[1] and d[0] <= d[2] else up if d[1] <= d[2] else c)) & 255
        rows.append(bytes(row))
        prev = row
    return w, px, rows


def look(path):
    """Every eighth pixel of every eighth row: enough to tell black and stood still."""
    w, px, rows = png_rows(path)
    return [v for row in rows[::8] for x in range(0, w * px, 8 * px) for v in row[x:x + 3]]


def is_black(p):
    return sum(p) / len(p) < 2


def log_of(d):
    """The run's log; a game that starts itself again writes more than one."""
    return ''.join(open(f, encoding='utf-8', errors='replace').read() for f in sorted(glob.glob(os.path.join(d, 'run*.log'))))


def first_picture(d, step, ask):
    """Asks for the first picture until it is not black, or LATE seconds are over; the judge then finds the last one taken."""
    name, end, taken = step[5:] + '.png', time.time() + LATE, 0
    while time.time() < end:
        ask(step)
        while (n := log_of(d).count(name + ': saved')) == taken and time.time() < end:
            time.sleep(0.2)
        if n > taken and not is_black(look(os.path.join(d, name))):
            return
        taken = n


def ran_well(text):
    """The faults of a run, in play or in a menu."""
    bad = []
    faults = re.findall(r'UNIMPLEMENTED (?:D3D|DSOUND|XPP|kernel).*|VIOLATION.*|UNHANDLED.*', text)
    if faults:
        bad.append('%d faults, first: %s' % (len(faults), faults[0][:120]))
    if 'exit requested: timeout' not in text:
        bad.append('did not run to its timeout')
    if 'device reset requested (tests: press-file reset)' not in text or 'the Direct3D device was reset; drawing again' not in text:
        bad.append('the Reset did not succeed')
    return bad


def judge_still(text, shots):
    """What is wrong with a run into a menu: its picture after the Reset is not the one before."""
    bad = ran_well(text)
    if len(shots) != 2:
        return bad + ['a picture is missing']
    a, b = look(shots['0_open']), look(shots['1_reset'])
    if is_black(a):
        return bad + ['the menu is black before the Reset: not reached']
    off = sum(abs(x - y) for x, y in zip(a, b)) / len(a) if len(a) == len(b) else 255
    if off > STILL_MOST:
        bad.append('the menu is not the same after the Reset: %.1f of 255 off' % off)
    return bad


def judge(text, shots):
    """What is wrong with one run, from its log after play was reached and its pictures."""
    bad = ran_well(text)
    left = [int(n) for n in re.findall(r'the old device released: (\d+) references left', text)]
    if len(left) != 2:
        bad.append('the device was made anew %d times, not 2' % len(left))
    if any(left):
        bad.append('references left on the old device: %s' % left)
    if len(re.findall(r'the new device draws', text)) != 2:
        bad.append('the new device does not draw')
    after = text[text.find('making a new Direct3D device'):] if 'making a new Direct3D device' in text else ''
    for what in (r'windows present by COPY.*', r'CreateDeviceEx .*failed.*'):
        m = re.search(what, after)
        if m:
            bad.append('the new device was refused what the old one had: ' + m[0][:120])
    seen = {}
    for _, step in STEPS:
        if not step.startswith('shot:'):
            continue
        name = step[5:]
        path = shots.get(name)
        if not path:
            bad.append('no picture ' + name)
            continue
        seen[name] = look(path)
    black = {name for name, p in seen.items() if is_black(p)}
    if '0_before' in black:
        bad.append('picture 0_before is black: play was not reached')
    for k in ('1_new', '2_again', '3_reset'):
        a, b = seen.get(k + '_a'), seen.get(k + '_b')
        # one black picture of the two can be the game's own cut: Dead or Alive 2 lost its fight, CONTINUE ran out, and the
        # picture fell on the black before the title (2026-12-22)
        if {k + '_a', k + '_b'} <= black:
            bad.append('the pictures are black after %s' % k)
        if a and b and (len(a) != len(b) or sum(x != y for x, y in zip(a, b)) / len(a) < 0.01):
            bad.append('the picture stands after %s' % k)
    return bad


def running(exe):
    """The processes of this copy of the program (a game may start itself again)."""
    q = '@(Get-Process | Where-Object { $_.Path -eq \'%s\' }).Id -join " "' % exe.replace("'", "''")
    out = subprocess.run(['powershell', '-NoProfile', '-Command', q], capture_output=True, text=True).stdout
    return [int(x) for x in out.split()]


def run(game, bin_, out, gpu, steps, judge, first):
    name, prog, xbe, keys, play = game
    d = os.path.join(out, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(os.path.join(d, 'bin'))
    os.makedirs(os.path.join(d, 'hdd'))
    for f in (prog, 'hayabusa.dll'):
        shutil.copy(os.path.join(bin_, f), os.path.join(d, 'bin'))
    if os.path.isdir(os.path.join(bin_, 'seed')):
        shutil.copytree(os.path.join(bin_, 'seed'), os.path.join(d, 'bin', 'seed'))
    exe, ask = os.path.join(d, 'bin', prog), os.path.join(d, 'ask.txt')

    def say(line):
        with open(ask, 'a') as f:
            f.write(line + '\n')
    open(ask, 'w').close()
    if first:
        say(first)
    args = [exe, xbe, '--hdd', os.path.join(d, 'hdd'), '--log', os.path.join(d, 'run.log'), '--offline', '--background',
            '--window', '1280x720', '--shot-every', '100000000', '--hitch-detail', '--timeout', str(play + LATE + TAIL), '--press-file', ask, '--screenshot', d]
    if name == 'ng04':
        args += ['--timer-vblank']
    if name == 'tenchu':
        args += ['--msaa', '4']
    if keys:
        args += ['--press', keys]
    with winreg.CreateKey(winreg.HKEY_CURRENT_USER, PREFS) as k:
        winreg.SetValueEx(k, exe, 0, winreg.REG_SZ, 'GpuPreference=%d;' % gpu)
        try:
            start = time.time()
            subprocess.Popen(args, cwd=os.path.join(d, 'bin'))
            time.sleep(play)
            first_picture(d, steps[0][1], say)
            reached = time.time()
            for at, step in steps[1:]:
                time.sleep(max(0, reached + at - time.time()))
                say(step)
            while (ids := running(exe)):
                if time.time() - start > play + LATE + TAIL + 90:
                    for i in ids:
                        subprocess.run(['taskkill', '/F', '/PID', str(i)], capture_output=True)
                    break
                time.sleep(1)
        finally:
            winreg.DeleteValue(k, exe)
    text = log_of(d)
    shots = {}
    for _, step in steps:
        if step.startswith('shot:'):
            for p in glob.glob(os.path.join(d, '*' + step[5:] + '*.png')):
                shots[step[5:]] = p
    bad = judge(text, shots)
    shutil.rmtree(os.path.join(d, 'bin'), ignore_errors=True)
    shutil.rmtree(os.path.join(d, 'hdd'), ignore_errors=True)
    return bad


def main():
    a, opt = [], {'only': '', 'gpu': '1', 'ask': ''}
    it = iter(sys.argv[1:])
    for x in it:
        if x.startswith('--'):
            opt[x[2:]] = next(it)
        else:
            a.append(x)
    if len(a) != 4:
        sys.exit(__doc__)
    bin_, out = os.path.abspath(a[0]), os.path.abspath(a[1])
    folders = [os.path.abspath(p) for p in ','.join(a[2:]).split(',') if p]
    only = [x for x in opt['only'].split(',') if x]
    unknown = set(only) - {g[0] for g in GAMES + STILL}
    if unknown:
        sys.exit('no such game: ' + ', '.join(sorted(unknown)))
    todo, missing = [], []
    for games, steps, how, good in ((GAMES, STEPS, judge, 'made anew twice, 0 references left, reset once, the picture moves'),
                                    (STILL, STILL_STEPS, judge_still, 'reset behind an open menu, its background stays')):
        for g in games:
            if only and g[0] not in only:
                continue
            at = next((os.path.join(f, g[2]) for f in folders if os.path.exists(os.path.join(f, g[2]))), None)
            if at:
                todo.append((g[:2] + (at,) + g[3:], steps, how, good))
            else:
                missing.append(g[2])
    if missing:
        sys.exit('not in %s: %s' % (' or '.join(folders), ', '.join(missing)))
    if not GAMES or not STILL:
        sys.exit('a list of runs is empty')
    failed = 0
    for g, steps, how, good in todo:
        bad = run(g, bin_, out, int(opt['gpu']), steps, how, opt['ask'])
        failed += bool(bad)
        print('%s: %s' % (g[0], '; '.join(bad) if bad else good), flush=True)
    print('the device: %s' % ('%d of %d runs failed' % (failed, len(todo)) if failed else '%d runs passed' % len(todo)))
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main()
