#!/usr/bin/env python3
"""一个 XBE 的 BuildProfile 事实（build_profile.h），全部从 XBE 本身和它的符号读出，每项附出处。只读。

  python -I project/tools/profile_facts.py <xbe> <symbols_<名>.json> <functions_<名>.csv> [挂钩的段 ...]

输出：
  sha256、title id、标题名
  init_tables   _rtinit、_cinit 里 `mov <reg>, 起` / `mov edi, 止` 两两成对的表范围，顺序 _rtinit、C++、C（XAPI 5849 的
                _cinit 先跑 C 表再跑 C++ 表，BuildProfile 的顺序是 _rtinit、C++、C，与 ngb_family 的注释一致）
  gamepad       XbSymbolDatabase 的变量 g_DeviceType_Gamepad
  fiber         XAPI SwitchToFiber 的指令形状（mov edx,[TLS 序号]; mov ecx,fs:[4]; mov eax,[esp+4]; push ebp/esi/edi/ebx;
                push fs:[0]）在可执行段里的每处，和它读的 TLS 序号所在的 dword；没有就是 0, 0
  rdtsc         函数表里、不在挂钩段（默认 D3D DSOUND XPP）的函数中的每条 rdtsc（逐函数反汇编，不做线性扫描，
                免得把数据当指令），并标出 QueryPerformanceCounter 里的那条
  fs            可执行段里 fs:[0x04/0x20/0x24/0x28/0x58] 的条数，挂钩段之外与之内分开；照加载器 patch_fs_accesses 的
                逐字节扫描数（同样的段、同样的指令形状），即加载器改写、并与 profile 对照的条数（main.cpp 不符时警告）
"""
import csv
import hashlib
import json
import re
import struct
import sys

from capstone import Cs, CS_ARCH_X86, CS_MODE_32


FIBER = re.compile(rb'\x8B\x15(....)\x64\x8B\x0D\x04\x00\x00\x00\x8B\x44\x24\x04\x55\x56\x57\x53\x64\xFF\x35\x00\x00\x00\x00',
                   re.S)
FS_DISPS = {0x04, 0x20, 0x24, 0x28, 0x58}
# The loader's fs scan (loader/src/xthread.cpp patch_fs_accesses), byte by byte as it does, so that the count is the
# one it patches and compares with the profile: an instruction-by-instruction scan loses its way over data in the code
# (Tenchu 3 Japan: 41 against the loader's 42).
MODRM_OPS = {0x01, 0x03, 0x09, 0x0B, 0x21, 0x23, 0x29, 0x2B, 0x31, 0x33, 0x38, 0x39, 0x3A, 0x3B, 0x84, 0x85, 0x88, 0x89,
             0x8A, 0x8B, 0x80, 0x81, 0x83, 0xC6, 0xC7, 0xF6, 0xF7, 0xFF, 0x8F}


def fs_sites(code):
    """offsets of the fs: accesses the loader remaps in one section's bytes"""
    out, i, n = [], 0, len(code)
    while i + 7 <= n:
        if code[i] != 0x64:
            i += 1
            continue
        op = code[i + 1]
        if op in (0xA0, 0xA1, 0xA2, 0xA3):
            at = i + 2
        elif op == 0x0F and code[i + 2] in (0xB6, 0xB7, 0xBE, 0xBF) and code[i + 3] & 0xC7 == 0x05:
            at = i + 4
        elif op in MODRM_OPS and code[i + 2] & 0xC7 == 0x05:
            at = i + 3
        else:
            i += 1
            continue
        if at + 4 > n:
            i += 1
            continue
        disp = struct.unpack_from('<I', code, at)[0]
        if disp in FS_DISPS:
            out.append(i)
            i = at + 4
        else:
            i += 1
    return out


def sections(d):
    base = struct.unpack_from('<I', d, 0x104)[0]
    n = struct.unpack_from('<I', d, 0x11C)[0]
    hdr = struct.unpack_from('<I', d, 0x120)[0] - base
    out = []
    for i in range(n):
        flags, va, vs, raw, rs, namep = struct.unpack_from('<IIIIII', d, hdr + i * 0x38)
        name = d[namep - base:d.index(b'\0', namep - base)].decode('latin-1')
        out.append((name, flags, va, vs, raw, rs))
    return base, out


def read(d, secs, va, n):
    for name, flags, sva, vs, raw, rs in secs:
        if sva <= va < sva + rs:
            return d[raw + va - sva: raw + va - sva + n]
    return b''


def table_pairs(md, d, secs, addr):
    """the (start, end) pairs of a CRT initializer loop: mov <reg>, imm ... mov edi, imm, up to its ret"""
    pairs, start = [], None
    for ins in md.disasm(read(d, secs, addr, 0x80), addr):
        if ins.mnemonic == 'mov' and ins.operands[1].type == 2:  # imm
            if ins.op_str.startswith('edi,'):
                if start is not None:
                    pairs.append((start, ins.operands[1].imm))
                start = None
            elif ins.operands[1].imm > 0x10000:
                start = ins.operands[1].imm
        if ins.mnemonic in ('ret', 'retn'):
            break
    return pairs


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    xbe, symf, funcf = sys.argv[1:4]
    hooked = sys.argv[4:] or ['D3D', 'DSOUND', 'XPP']
    d = open(xbe, 'rb').read()
    base, secs = sections(d)
    cert = struct.unpack_from('<I', d, 0x118)[0] - base
    title_id = struct.unpack_from('<I', d, cert + 8)[0]
    title = d[cert + 0xC:cert + 0xC + 80].decode('utf-16-le').split('\0')[0]
    print('xbe       %s' % xbe)
    print('sha256    %s' % hashlib.sha256(d).hexdigest())
    print('title     %08X %s' % (title_id, title))
    syms = json.load(open(symf, encoding='utf-8'))
    by = {}
    for s in syms:
        by.setdefault((s['kind'], s['name']), s['addr'])
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True

    rt = by.get(('FUN', '_rtinit'))
    ci = by.get(('FUN', '_cinit'))
    rt_pairs = table_pairs(md, d, secs, rt) if rt else []
    ci_pairs = table_pairs(md, d, secs, ci) if ci else []
    print('_rtinit   %s: %s' % ('0x%08X' % rt if rt else '-', ' '.join('0x%X-0x%X' % p for p in rt_pairs)))
    print('_cinit    %s: %s  (in the order it runs them: C, C++)' % ('0x%08X' % ci if ci else '-',
                                                                   ' '.join('0x%X-0x%X' % p for p in ci_pairs)))
    if len(rt_pairs) == 1 and len(ci_pairs) == 2:
        t = [rt_pairs[0], ci_pairs[1], ci_pairs[0]]
        print('init_tables {%s}' % ', '.join('{0x%X, 0x%X}' % p for p in t))
    else:
        print('init_tables ? (not the XAPI 5849 shape: read the code)')

    pad = by.get(('VAR', 'g_DeviceType_Gamepad'))
    print('gamepad   %s (g_DeviceType_Gamepad)' % ('0x%08X' % pad if pad else '0: not named'))

    fib = []
    for name, flags, va, vs, raw, rs in secs:
        if flags & 4:
            for m in FIBER.finditer(d[raw:raw + rs]):
                fib.append((name, va + m.start(), struct.unpack('<I', m.group(1))[0]))
    print('fiber     %s' % (' '.join('%s 0x%08X (TLS index at 0x%08X)' % f for f in fib) or
                            '0, 0: no SwitchToFiber of XAPI\'s shape in an executable section'))

    qpc = by.get(('FUN', 'QueryPerformanceCounter'))
    sec_of = {}
    funcs = list(csv.DictReader(open(funcf, encoding='utf-8')))
    sites = []
    for r in funcs:
        a, size, sec = int(r['address'], 16), int(r['size']), r['section']
        sec_of[a] = sec
        if sec in hooked:
            continue
        if not any(n == sec and fl & 4 for n, fl, *_ in secs):
            continue
        for ins in md.disasm(read(d, secs, a, size), a):
            if ins.mnemonic == 'rdtsc':
                sites.append((ins.address, sec, r['name'], qpc is not None and a == qpc))
    for a, sec, name, is_qpc in sorted(sites):
        print('rdtsc     0x%08X %-8s %s%s' % (a, sec, name, '  <- QueryPerformanceCounter' if is_qpc else ''))
    if not sites:
        print('rdtsc     none outside the hooked sections')

    counts = {'outside': 0, 'hooked': 0}
    for name, flags, va, vs, raw, rs in secs:
        if not flags & 4 or name in ('.rdata', '.data', '.XTLID') or name.startswith('$$'):
            continue
        for a in fs_sites(d[raw:raw + rs]):
            counts['hooked' if name in hooked else 'outside'] += 1
    print('fs        %d outside the hooked sections, %d inside (the loader\'s byte scan)' % (counts['outside'], counts['hooked']))


if __name__ == '__main__':
    main()
