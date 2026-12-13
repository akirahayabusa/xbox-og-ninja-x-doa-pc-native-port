"""Sums up the performance recordings of tools/ab_igpu.ps1: each run's perf/summary.txt (written by --perf-at), grouped by
the run's name without its _rN, as mean and (min..max). The columns:
  speed %                     the game's speed against real time
  late %                      recorded frames that missed their vblank
  avg ms, median, p90, p99, max  the recorded frames' time
  shaders                     shaders made new in the recording (perf/frames.csv): D3DCompile runs started, on the render
                              thread or a compile thread
  cache hits                  shaders the shader cache had instead (the seed, an earlier run, a compile thread's,
                              a source compiled earlier in the run)
Recordings before the counts were fixed (2026-12-13): "shaders" counted every draw that asked for a shader its caches in
memory lacked (cache hits, and a shader on a compile thread asked for again), and their first frame was the recording's
own start; they show no cache hits ("-").

Usage: python -I tools/perf_sum.py <folder of runs>
"""
import csv
import os
import re
import statistics
import sys

out = sys.argv[1]
rows = {}
for run in sorted(os.listdir(out)):
    s = os.path.join(out, run, 'perf', 'summary.txt')
    if not os.path.exists(s):
        print('%s: no perf/summary.txt (the run did not record)' % run)
        continue
    t = open(s, encoding='utf-8', errors='replace').read()
    speed = re.search(r'Game speed: ([\d.]+)%', t)
    late = re.search(r'Late frames: \d+ of \d+ \(([\d.]+)%\)', t)
    ft = re.search(r'average ([\d.]+)\s+median ([\d.]+)\s+90% ([\d.]+)\s+99% ([\d.]+)\s+max ([\d.]+)', t)
    if not (speed and late and ft):
        print('%s: summary.txt not understood' % run)
        continue
    f = list(csv.DictReader(open(os.path.join(out, run, 'perf', 'frames.csv'))))
    hits = sum(float(x['shader_cache_hits']) for x in f) if f and 'shader_cache_hits' in f[0] else float('nan')
    vals = [float(speed.group(1)), float(late.group(1))] + [float(x) for x in ft.groups()]
    vals += [sum(float(x['compiles']) for x in f), hits]
    rows.setdefault(re.sub(r'_r\d+$', '', run), []).append(vals)

cols = ['speed %', 'late %', 'avg ms', 'median', 'p90', 'p99', 'max', 'shaders', 'cache hits']
print('%-28s %2s ' % ('group', 'n') + ''.join('%14s' % c for c in cols))
for g, vs in rows.items():
    mean = [statistics.mean(c) for c in zip(*vs)]
    rng = [(min(c), max(c)) for c in zip(*vs)]
    print('%-28s %2d ' % (g, len(vs)) + ''.join('%14s' % ('-' if m != m else '%.2f' % m) for m in mean))
    print('%-31s ' % '  (min..max)' + ''.join('%14s' % ('-' if r[0] != r[0] else '%.2f..%.2f' % r) for r in rng))
