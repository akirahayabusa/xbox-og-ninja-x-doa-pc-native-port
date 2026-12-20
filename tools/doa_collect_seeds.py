"""The runs Dead or Alive's and Tenchu 3's seeds are made from, for the merged repository (seed\\<name>\\, its docs/35 section 5d):
collect_seeds_merged.py <job name prefix>...  (all when none). From collect_scenes.py (doa-native's seeds, 2026-12-04): the same
jobs, plus one for each of Dead or Alive 3's European, Japanese and Asian discs. Three at a time; every job in a folder of its
own (its game program, hayabusa.dll, an empty cache, no seed), so that what it learns belongs to one game; doa_make_seeds.sh
then puts each game's into its seed (dou: 1 and 2 Ultimate; doa3: the four discs; doax; tenchu3)."""
import glob, os, queue, shutil, subprocess, sys, threading, time
from PIL import Image, ImageStat
# DOA_WORK: a folder holding game\ (the player's own unpacked games: dou, doa3, doa3eu, doa3jp, doa3as, doax) and run\
# (run\hdd_base: DOA2's hard disk with its title's files, for the menus); DOA_BIN: the built programs; SEED_OUT: where the runs go
root = os.environ['DOA_WORK']
os.chdir(root)
B = os.environ['DOA_BIN']
# TENCHU3: the folder of Tenchu 3's unpacked discs (disc_us, disc_eu, disc_jp)
TENCHU3 = os.environ.get('TENCHU3', r'game\tenchu3')
OUT = os.environ.get("SEED_OUT", r"run\seed_merged")
# job's game -> (XBE, its program, the seed it goes into)
GAME = {'doa1': (r'game\dou\Doa1.xbe', 'Dead or Alive 1 Ultimate.exe', 'dou'),
        'doa2': (r'game\dou\DOA2.xbe', 'Dead or Alive 2 Ultimate.exe', 'dou'),
        'doa3': (r'game\doa3\default.xbe', 'Dead or Alive 3.exe', 'doa3'),
        'doa3eu': (r'game\doa3eu\Default.xbe', 'Dead or Alive 3.exe', 'doa3'),
        'doa3jp': (r'game\doa3jp\Default.xbe', 'Dead or Alive 3.exe', 'doa3'),
        'doa3as': (r'game\doa3as\default.xbe', 'Dead or Alive 3.exe', 'doa3'),
        'doax': (r'game\doax\default.xbe', 'Dead or Alive Xtreme Beach Volleyball.exe', 'doax'),
        'tenchu': (TENCHU3 + r'\disc_us\default.xbe', 'Tenchu Return from Darkness.exe', 'tenchu3')}


def job(game, name, pre, keys, secs, after=None, step=2.4, extra=('start', 'a')):
    """secs: of play after the title"""
    k = [(3.5, x) for x in pre] + [(step, x) for x in keys]
    if after:
        k += [(3.6, x) for x in after] + [(3, 'a'), (3, '-'), (3, '-')]
    return (game, name, secs, k, extra)


def press(f, line):
    if line != '-':
        with open(f, 'a') as h:
            h.write((line if '*' in line else line + '*130') + '\n')


def bright(r, n):
    """the mean brightness of the next whole frame"""
    tag = 'probe%03d' % n
    press_raw(r + r'\keys.txt', 'shot:' + tag)
    for _ in range(30):
        time.sleep(0.3)
        g = glob.glob(r + r'\shots\*%s*' % tag)
        if g:
            time.sleep(0.4)
            try:
                return ImageStat.Stat(Image.open(g[0]).convert('L')).mean[0]
            except Exception:
                return 0
    return 0


def press_raw(f, line):
    with open(f, 'a') as h:
        h.write(line + '\n')


def play(r, p_alive, game, secs, keys, extra):
    """skips to the title, then the keys, then fights until secs have passed"""
    f = r + r'\keys.txt'
    if extra is None: # keys by the clock
        t0 = time.time()
        for at, line in keys + [(secs, '-')]:
            while p_alive() and time.time() - t0 < at:
                time.sleep(0.2)
            press(f, line)
        bright(r, 900)
        return
    time.sleep(14 if game == 'doa1' else 24)  # doa3eu/jp/as: as doa3
    n, t0 = 0, time.time()
    # the titles are bright, the warnings and black screens are not; movies are skipped by START
    while p_alive() and time.time() - t0 < 60:
        b = bright(r, n)
        n += 1
        if b > 34:
            break
        time.sleep(2)
    time.sleep(2)
    for wait, line in keys:
        press(f, line)
        time.sleep(wait)
    bright(r, 900)
    ks = ['x*130', 'right*400', 'y*130', 'lx+100*500', 'x*130', 'x*130', 'down*200', 'y*130']
    i, t0 = 0, time.time()
    while p_alive() and time.time() - t0 < secs:
        press(f, ks[i % len(ks)])
        time.sleep(0.8)
        i += 1
        if i % 8 == 0:
            for e in extra:
                press(f, e)
                time.sleep(0.8)
        if i % 60 == 0:
            bright(r, 900 + i // 60)


R, L, A, D = ['right'], ['left'], ['a'], ['down']
jobs = []
P2, P3, P1 = ['start', 'start', 'start', 'a', 'a'], ['start'] * 3, ['start', 'start']
for k in (0, 3, 6, 9):
    jobs.append(job('doa2', 'doa2_story%d' % k, P2, A + R * k + A * 3, 190))
for n, w in ((1, 'ta'), (2, 'surv'), (3, 'tag'), (4, 'team')):
    jobs.append(job('doa2', 'doa2_' + w, P2, R * n + A * (9 if n > 2 else 6), 120))
jobs.append(job('doa2', 'doa2_stages', P2, R * 6 + A * 5 + ['-', '-'], 60, after=R * 24))
jobs.append(job('doa2', 'doa2_watch', P2, R * 7 + A * 9, 120, extra=('a', 'a')))
for k in (0, 4, 8, 12):
    jobs.append(job('doa3', 'doa3_story%d' % k, P3, A + R * k + A * 3, 190))
for n, w in ((1, 'ta'), (2, 'surv'), (3, 'tag'), (4, 'team')):
    jobs.append(job('doa3', 'doa3_' + w, P3, R * n + A * (9 if n > 2 else 6), 120))
jobs.append(job('doa3', 'doa3_stages', P3, L * 2 + A * 5 + ['-', '-'], 120, after=R * 20))
jobs.append(job('doa3', 'doa3_watch', P3, R * 6 + A * 9, 120, extra=('a', 'a')))
for k in (0, 3, 6):
    jobs.append(job('doa1', 'doa1_arcade%d' % k, P1, A + R * k + A * 3, 180))
for n, w in ((2, 'ta'), (4, 'surv'), (5, 'kumite'), (6, 'train')):
    jobs.append(job('doa1', 'doa1_' + w, P1, D * n + A * 5, 180))
for k in (0, 2, 4, 6):
    jobs.append(job('doax', 'doax_ex%d' % k, P3, D + A * 2 + R * k + A * 2 + R * (k // 2) + A * 8, 150, extra=('a', 'a', 'a')))
# more fighters, so more of story mode's stages and opponents (2026-12-12: the first 17 DOA2 runs left 5 of a story run's 45
# shaders out, and the before / after on the integrated GPU built shaders 1.x's seed had)
for k in (1, 2, 4, 5, 7, 8, 10, 11):
    jobs.append(job('doa2', 'doa2_more%d' % k, P2, A + R * k + A * 3, 300))
for k in (2, 6, 10, 14):
    jobs.append(job('doa3', 'doa3_more%d' % k, P3, A + R * k + A * 3, 300))
for g in ('doa3eu', 'doa3jp', 'doa3as'):
    jobs.append(job(g, g + '_story0', P3, A + A * 3, 150))
jobs.append(job('doax', 'doax_vac', ['start'] * 3, A * 8, 150, extra=('a', 'a', 'a', 'right')))

# the start, the menus and the first mission's opening (the user, 2026-12-20: no more of it), by the clock: (second, key)
TENCHU_KEYS = [(14, 'start'), (18, 'start'), (22, 'a'), (28, 'start')] + [(t, 'a') for t in (34, 40, 46, 54, 62, 70)] + [(78, 'start')] + \
              [(t, 'a') for t in (86, 94, 104, 114, 124, 142, 162, 182)]
jobs.append(('tenchu', 'tenchu_first', 205, TENCHU_KEYS, None))

want = sys.argv[1:]
if want:
    jobs = [j for j in jobs if any(j[1].startswith(w) for w in want)]
jobs.sort(key=lambda j: -j[2])
q = queue.Queue()
for j in jobs:
    q.put(j)


def slot(n):
    while True:
        try:
            game, name, secs, keys, extra = q.get_nowait()
        except queue.Empty:
            return
        xbe, prog, seed = GAME[game]
        r = OUT + '\\' + name
        shutil.rmtree(r, ignore_errors=True)
        os.makedirs(r + r'\shots')
        d = r + r'\prog' # the job's own program folder: its cache\ is this job's alone
        os.makedirs(d)
        for f in (prog, 'hayabusa.dll'):
            shutil.copy2(B + '\\' + f, d)
        hdd = r + r'\hdd'
        if game == 'doa2':
            subprocess.run(['robocopy', r'run\hdd_base', hdd, '/E', '/COPY:DAT', '/NFL', '/NDL', '/NJH', '/NJS', '/NP'], stdout=subprocess.DEVNULL)
        else:
            os.makedirs(hdd, exist_ok=True)
        open(r + r'\keys.txt', 'w').close()
        exe = os.path.abspath(d + '\\' + prog)
        p = subprocess.Popen([exe, '--hdd', hdd, '--log', r + r'\game.log', '--screenshot', r + r'\shots', '--shot-every', '100000000',
                              '--background', '--offline', '--timeout', '900', '--hitch-detail', '--game-cpu', str(2 + 2 * n), '--vsh-record', r + r'\vsh.rec',
                              '--press-file', r + r'\keys.txt', xbe], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        open(r + r'\seed.txt', 'w').write(seed + '\n')

        def mine(act='Count'): # the game may have ended to start another program of the same file
            c = "$p = @(Get-Process -ErrorAction SilentlyContinue | ? { $_.Path -eq '%s' }); " % exe
            c += '$p.Count' if act == 'Count' else '$p | Stop-Process -Force -Confirm:$false'
            return subprocess.run(['powershell', '-NoProfile', '-Command', c], capture_output=True, text=True).stdout.strip()
        seen = [0.0]

        def alive():
            if p.poll() is None or time.time() - seen[0] < 15:
                return True
            if mine() in ('', '0'):
                return False
            seen[0] = time.time()
            return True
        play(r, alive, game, secs, keys, extra)
        time.sleep(1)
        mine('stop')
        time.sleep(2)
        bad = shots = 0
        for f in glob.glob(r + r'\*.log'):
            t = open(f, encoding='utf-8', errors='replace').read()
            bad += t.count('UNIMPLEMENTED') + t.count('VIOLATION') + t.count('UNHANDLED')
        print('%s done: faults %d, %d pictures' % (name, bad, len(os.listdir(r + r'\shots'))), flush=True)
        shutil.rmtree(hdd, ignore_errors=True) # the hard disk (DOA2's cache partition is ~0.7 GB) is not needed after the run


ts = [threading.Thread(target=slot, args=(i,)) for i in range(3)]
[t.start() for t in ts]
[t.join() for t in ts]
print('all done')
