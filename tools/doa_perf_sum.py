"""Sums up tools/doa_ab_igpu.ps1's runs, grouped by the run's name without its _rN (mean and min..max). The columns:
  avg ms, p99 ms  the recorded frames' time (perf/summary.txt, written by --perf-at)
  late %          recorded frames that missed their vblank
  >33 ms, >50 ms  recorded frames over 33 and 50 ms (perf/frames.csv)
  hitches         [hitch] lines in the whole log: frames over 50 ms, recording or not
  shaders         shaders made new in the recording: D3DCompile runs started, on the render thread or a compile thread
  cache hits      shaders the shader cache had instead (the seed, an earlier run, a compile thread's, a source
                  compiled earlier in the run)
  build ms        the render thread's time getting shaders in the recording (compiles and cache reads)
  warm ms         the seed's draw states drawn at start ([warm] ... drawn in N ms)
Recordings before the counts were fixed (2026-12-13) differ: "shaders" counted every draw that asked for a shader its
caches in memory lacked, cache hits and a shader on a compile thread asked for again (DOA3: 61 to 114 on one
build), and a recording's first frame and the [hitch] right after --perf-at's start were the recording's own
start. Those runs show no cache hits column ("-").

Usage: python -I tools/doa_perf_sum.py <folder of runs>
"""
import csv
import glob
import os
import re
import statistics
import sys

out = sys.argv[1]
rows = {}
for run in sorted(os.listdir(out)):
    d = os.path.join(out, run)
    s = os.path.join(d, 'perf', 'summary.txt')
    if not os.path.exists(s):
        if os.path.isdir(d):
            print('%s: no perf/summary.txt (the run did not record)' % run)
        continue
    t = open(s, encoding='utf-8', errors='replace').read()
    late = re.search(r'Late frames: \d+ of \d+ \(([\d.]+)%\)', t)
    ft = re.search(r'average ([\d.]+)\s+median ([\d.]+)\s+90% ([\d.]+)\s+99% ([\d.]+)\s+max ([\d.]+)', t)
    f = list(csv.DictReader(open(os.path.join(d, 'perf', 'frames.csv'))))
    cpu = [float(x['cpu_ms']) for x in f]
    log = ''.join(open(L, encoding='utf-8', errors='replace').read() for L in glob.glob(os.path.join(d, 'run*.log')))
    warm = re.findall(r'\[warm\] \d+ draw states drawn in (\d+) ms', log)
    hits = sum(float(x['shader_cache_hits']) for x in f) if f and 'shader_cache_hits' in f[0] else float('nan')
    vals = [float(ft.group(1)), float(ft.group(4)), float(late.group(1)), sum(c > 33 for c in cpu), sum(c > 50 for c in cpu),
            len(re.findall(r'\[hitch\] frame', log)), sum(float(x['compiles']) for x in f), hits,
            sum(float(x['compile_ms']) for x in f), float(warm[-1]) if warm else 0.0]
    rows.setdefault(re.sub(r'_r\d+$', '', run), []).append(vals)

cols = ['avg ms', 'p99 ms', 'late %', '>33 ms', '>50 ms', 'hitches', 'shaders', 'cache hits', 'build ms', 'warm ms']
print('%-16s %2s ' % ('group', 'n') + ''.join('%11s' % c for c in cols))
for g, vs in rows.items():
    mean = [statistics.mean(c) for c in zip(*vs)]
    rng = [(min(c), max(c)) for c in zip(*vs)]
    print('%-16s %2d ' % (g, len(vs)) + ''.join('%11s' % ('-' if m != m else '%.1f' % m) for m in mean))
    print('%-19s ' % '  (min..max)' + ''.join('%11s' % ('-' if r[0] != r[0] else '%.0f..%.0f' % r) for r in rng))
