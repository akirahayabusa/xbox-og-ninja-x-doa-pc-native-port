#!/usr/bin/env python3
"""Generate the loader tables for Ninja Gaiden Black's bundled programs (NinjaTomoe / NinjaTrilogy / NinjaFCJ / NinjaFCU).

These XBEs use the plain (non-LTCG) D3D8 and DSOUND libraries, so every HLE implementation written for BLACK or for
Ninja Gaiden Black applies to the same-named function; only the address and the parameter sources change. Inputs are
the port project's work/functions_<xbe>.csv (route A's xboxrecomp function boundaries + XbSymbolDatabase names) and
work/symbols_<xbe>.json (XbSymbolDatabase, with conventions). Outputs, in loader/src/games/ninja_gaiden/auxtab/ ("aux" is a
reserved device name on Windows), data only (d3d/dispatch.h HleEntry: the replacement by name), registered by
games/ninja_gaiden/aux_tables.cpp:
  functions.inc   every function of the D3D, DSOUND and XPP sections per XBE (replaced or stop-on-first-call)
  layout.inc      the D3D data addresses per XBE (0 = the loader allocates it)
  <tu>_tables.inc the HLE entries per translation unit and XBE, plus a selector function
Output holds addresses, sizes, names and conventions only, no game code.

The programs come in groups, each written to its own folder with its own names (docs/35 §2.4 (5)), one row a game in
GROUPS: Ninja Gaiden's to loader/src/games/ninja_gaiden/auxtab/ as above; Dead or Alive's to loader/src/games/doa/
(selectors and lists with a _doa ending), from the DOA port project's work dir, given as a third argument (without it
Dead or Alive's are not written); Tenchu 3's to loader/src/games/tenchu/ (_tenchu), from this project's work dir as
Ninja Gaiden's.

Usage: python -I tools/gen_aux_tables.py <port project work dir> loader/src [<DOA port project work dir>]
"""
import collections
import csv
import json
import struct

import capstone
import os
import re
import sys

# XbSymbolDatabase's parameters are wrong here: the code (0x349500 in DOA2.xbe) takes one and ends in ret 4
FIXED_PARAMS = {'D3DDevice_GetPixelShader'}
# The games on the plain D3D8 (Dead or Alive's, written for them first) and the programs bundled with Ninja Gaiden differ
# in a few replacements, so each group of programs leaves some out (generate's `skip`):
# - implementations written for the games: Ninja Gaiden's programs never call these, or run the library's own (native)
FOR_PLAIN_GAMES = {'XVoiceCreateMediaObjectEx', 'D3DDevice_Reset', 'D3DDevice_BeginVisibilityTest', 'D3DDevice_InsertCallback', 'D3DDevice_InsertFence',
            'D3DDevice_BlockOnFence', 'D3DDevice_KickPushBuffer', 'D3D_KickOffAndWaitForIdle', 'D3DDevice_SetTile',
            'D3DDevice_SetFlickerFilter', 'D3DDevice_SetSoftDisplayFilter', 'D3DDevice_GetVertexShader',
            'D3DDevice_GetPixelShader', 'D3DDevice_GetTexture2', 'D3DDevice_GetPalette2', 'D3DDevice_GetMaterial', 'D3DDevice_CopyRects',
            'D3DDevice_PersistDisplay', 'D3DDevice_SwitchTexture', 'D3DDevice_GetVertexShaderConstant',
            'D3DDevice_MakeSpace', 'D3DDevice_Begin', 'D3DDevice_CreateIndexBuffer2', 'D3DDevice_CreatePalette2',
            'XAudioDownloadEffectsImage', 'D3DDevice_SetBackBufferScale', 'IDirectSoundStream_PauseEx', 'D3DDevice_DrawIndexedVerticesUP',
            'IDirectSound_CreateSoundStream', 'IDirectSoundStream_SetMinDistance', 'IDirectSoundStream_SetMaxDistance', 'IDirectSoundStream_SetRolloffFactor', 'IDirectSoundStream_SetPosition'}
# The older XDKs' D3D8 (3925, 4134: Dead or Alive 3's) numbers states its own way, and only the library itself calls these
# there (its CreateDevice, its state blocks). What it has instead is in its XDK's layer (xdk/, docs/35 step 3).
NOT_OLD_XDK = {'D3DDevice_SetRenderStateNotInline', 'D3DDevice_SetTextureStageStateNotInline'}
# - the games have their own (D3DDevice_PersistDisplay)
NOT_FOR_PLAIN_GAMES = {'PersistDisplay', 'Reset'}  # Reset: the LTCG builds' (games/ngb/d3d_ngb.cpp), ebx = the parameters


SECTIONS = ['D3D', 'DSOUND', 'XPP']
# Builds of one set of libraries (a group's same_libraries) whose disassemblies differ in their wrong splits: each finds "functions"
# the others do not at the same place of the same code (Tenchu 3: starts inside another function with no callers, a
# switch's jump table, a pointer table, a data block of DSOUND; project/docs/39). Their replaced sections' functions are
# the ones all of them have, each of the size most of them give it, so no jump goes into code or data the others see
# inside a function (a group's agreed).
def agree_functions(g, funcs, members):
    """members' rows of their replaced sections made the functions they all have (at their shifts from the first, the
    one they are same_libraries of), with the size most of them give; returns what changed, for the report."""
    first = members[0]
    assert all(g.same_libraries[x][0] == first for x in members[1:]), members
    shift = {x: g.same_libraries[x][1] if x != first else 0 for x in members}
    starts = {x: {int(r['address'], 16) - shift[x]: r for r in funcs[x] if r['section'] in g.sections_of(x)} for x in members}
    agreed = set.intersection(*(set(v) for v in starts.values()))
    notes = []
    for x in members:
        rows, dropped, resized = [], [], []
        for r in funcs[x]:
            if r['section'] not in g.sections_of(x):
                rows.append(r)
                continue
            a = int(r['address'], 16) - shift[x]
            if a not in agreed:
                dropped.append(r['address'])
                continue
            sizes = collections.Counter(starts[y][a]['size'] for y in members).most_common()
            size = sizes[0][0] if len(sizes) == 1 or sizes[0][1] > sizes[1][1] else r['size']
            if size != r['size']:
                resized.append('%s %s->%s' % (r['address'], r['size'], size))
                r = dict(r, size=size)
            rows.append(r)
        funcs[x] = rows
        notes.append('  %s: functions all of %s have: %d dropped (%s), %d resized (%s)' % (
            x, '/'.join(members), len(dropped), ' '.join(dropped) or '-', len(resized), ', '.join(resized) or '-'))
    return notes
# translation unit -> (source file, selector function)
# the entries by the core file their replacements are in (the group lists them in this order: aux_tables.cpp), read from
# BLACK's rows and x2.1's own (games/black, games/ngb)
TUS = {
    'device': ('games/black/device_table.inc', 'hle_device_table_aux'),
    'draw': ('games/black/draw_table.inc', 'hle_draw_table_aux'),
    'resources': ('games/black/resources_table.inc', 'hle_resource_table_aux'),
    'dsound': ('games/black/dsound_table.inc games/ngb/dsound_rows.inc', 'hle_dsound_table_aux'),
    'input': ('games/black/input_table.inc games/ngb/input_table.inc', 'hle_input_table_aux'),
    'ngbextra': ('games/ngb/extra_table.inc', 'hle_ngb_extra_table_aux'),
}
# The xdk layers' replacements (docs/35 §5b D): for the programs built with that library, found by name as the core
# files' are; their names carry the layer's prefix and are found only while the layer is on. They come first: a core
# file's entry is not made for a function a layer replaces. From the DOA port (doa-v1.1.0-final: d3d/d3d_oldxdk.cpp,
# d3d/d3d_4928.cpp). Rows: (library name, replacement, parameter sources, returns a value).
OLDXDK_ROWS = [
    ('D3DDevice_SetRenderState_Deferred', 'SetRenderState_Deferred', 'ecx edx', 'false'),
    ('D3DDevice_SetTextureState_Deferred', 'SetTextureState_Deferred', 'ecx edx s', 'false'),
    ('D3DDevice_SetRenderState_MultiSampleType', 'SetRenderState_MultiSampleType', 's', 'false'),
    ('D3DDevice_SetVertexShaderConstant', 'SetVertexShaderConstant', 's s s', 'false'),
    ('D3DDevice_CreateTexture', 'CreateTexture', 's s s s s s s', 'true'),
    ('D3DDevice_CreateVolumeTexture', 'CreateVolumeTexture', 's s s s s s s s', 'true'),
    ('D3DVertexBuffer_Lock', 'VertexBuffer_Lock', 's s s s s', 'true'),
    ('D3DTexture_GetSurfaceLevel', 'Texture_GetSurfaceLevel', 's s s', 'true'),
    ('D3DVolumeTexture_GetLevelDesc', 'VolumeTexture_GetLevelDesc', 's s s', 'true'),
    ('D3DVolumeTexture_LockBox', 'VolumeTexture_LockBox', 's s s s s', 'true'),
    ('D3DDevice_SetIndices', 'SetIndices', 's s', 'true'),
    ('D3DDevice_GetBackBuffer', 'GetBackBuffer', 's s s', 'true'),
    ('D3DDevice_GetRenderTarget', 'GetRenderTarget', 's', 'true'),
    ('D3DDevice_GetDepthStencilSurface', 'GetDepthStencilSurface', 's', 'true'),
    ('D3DDevice_Present', 'Present', 's s s s', 'true'),
    ('D3DDevice_BeginStateBlock', 'BeginStateBlock', '', 'true'),
    ('D3DDevice_EndStateBlock', 'EndStateBlock', 's', 'true'),
    ('D3DDevice_CaptureStateBlock', 'CaptureStateBlock', 's', 'true'),
    ('D3DDevice_ApplyStateBlock', 'ApplyStateBlock', 's', 'true'),
    ('D3DDevice_DeleteStateBlock', 'DeleteStateBlock', 's', 'true'),
]
X4928_ROWS = [
    ('D3DDevice_GetViewport', 'GetViewport', 's', 'false'),
    ('D3DDevice_GetScreenSpaceOffset', 'GetScreenSpaceOffset', 's s', 'false'),
    ('D3DDevice_GetVisibilityTestResult', 'GetVisibilityTestResult', 's s s', 'true'),
    ('D3DDevice_SetIndices', 'SetIndices', 's s', 'true'),
]
# DSOUND 3936 (Dead or Alive 3's American disc): SetMixBinVolumes takes a bit mask and a list of volumes (12 bytes of
# parameters, not 8); the replacement is the shared code's (audio/dsound.cpp, where the mask form is: xdk_hooks.h)
DSOUND_MASK_ROWS = [
    ('IDirectSoundBuffer_SetMixBinVolumes_12', 'Voice_SetMixBinVolumes_12', 's s s', 'true'),
]


# ---- The groups (Recomp2 2026-12-12: one table, a game a row; nothing of a game anywhere else in this file). A group's
# programs are written to its own folder with its own names (docs/35 §2.4 (5)). Its fields:
#   name             the group, for the report
#   out, suffix      the folder in loader/src and the ending of its lists' and selectors' names
#   work             which work dir has its inputs: 'port' (the first argument) or 'doa' (the third; without it the group
#                    is not written)
#   programs         its programs, in the tables' order; files: their input file names where not the program's name
#   paths            where each program's XBE is, relative to the work dir; xbe_dir: <dir>/<file>.xbe for every one; else
#                    ../game/x21/<name>.xbe
#   skip             the replacements the group never gets; skip_more: more for some of its programs; keep: some of
#                    skip a program of it does get (its code calls them: the dashboard's Reset, its effects image)
#   from_x21         builds of x2.1's own libraries: their entries and D3D data layout are x2.1's (tools/x21_map.py)
#   extra_sections   library sections also replaced in a program
#   named            functions XbSymbolDatabase does not know, named from the code: {program: {address: (lib, name, args)}}
#   native           library functions left to run as they are: {program: [address]}
#   same_libraries   {program: (program it is of, shift)}: its named and native ones are that one's at the shift
#                    (native_more: more of its own)
#   agreed           tuples of same_libraries programs, the first the one the others are of, that decide their function
#                    splits together (agree_functions)
#   xdk_layers       {program: [(prefix of the replacements' names, '' for the shared code's; rows)]} (docs/35 §5b D)
class Group:
    def __init__(self, name, out, suffix, work, skip, programs=None, files=None, paths=None, xbe_dir=None, skip_more=None,
                 from_x21=(), extra_sections=None, named=None, native=None, same_libraries=None, native_more=None, agreed=(),
                 xdk_layers=None, keep=None):
        self.name, self.out, self.suffix, self.work, self.skip = name, out, suffix, work, skip
        self.files = files or {}
        self.programs = programs or list(self.files)
        self.paths, self.xbe_dir, self.skip_more, self.keep = paths or {}, xbe_dir, skip_more or {}, keep or {}
        self.from_x21, self.extra_sections = set(from_x21), extra_sections or {}
        self.named, self.native = dict(named or {}), dict(native or {})
        self.same_libraries, self.agreed, self.xdk_layers = same_libraries or {}, list(agreed), xdk_layers or {}
        for x, (frm, shift) in self.same_libraries.items():
            self.native[x] = [a + shift for a in self.native[frm]] + (native_more or {}).get(x, [])
            if frm in self.named:
                self.named[x] = {a + shift: v for a, v in self.named[frm].items()}
        assert all(x in self.programs for d in (self.paths, self.named, self.native, self.same_libraries, self.xdk_layers,
                                                self.skip_more, self.extra_sections, self.keep) for x in d), name

    def xbe(self, work, x):
        if self.xbe_dir:
            return os.path.join(work, self.xbe_dir, self.files.get(x, x) + '.xbe')
        return os.path.join(work, self.paths[x]) if x in self.paths else os.path.join(work, '..', 'game', 'x21', x + '.xbe')

    def work_file(self, work, pattern, x):
        return os.path.join(work, pattern % self.files.get(x, x))

    def sections_of(self, x):
        return SECTIONS + self.extra_sections.get(x, [])


GROUPS = [
    Group(
        'Ninja Gaiden', os.path.join('games', 'ninja_gaiden', 'auxtab'), '', 'port', FOR_PLAIN_GAMES,
        programs=['NinjaTomoe', 'NinjaTrilogy', 'NinjaFCJ', 'NinjaFCU', 'NG04TU', 'NG04DISC', 'NG04DL', 'NG04UP', 'XOD', 'EU',
                  'NG04EU', 'NG04EUTomoe', 'NG04EUTU', 'NG04JPD'],
        # NG04TU: Ninja Gaiden (2004) title update 1.06.04 (TDATA/54430003/$u/default.xbe), the main program the Hurricane
        # Packs need; NG04DISC: its disc program 1.02.04, run when the update is not installed; NG04DL: the disc's
        # downloader.xbe (the XDK content downloader the Xbox Live "NEW NOTICE!" starts); NG04UP: the disc's update.xbe (the
        # XDK's online updater, which fetches the title update when Xbox Live asks for it).
        paths={'NG04TU': os.path.join('ng04', 'tu_default.xbe'), 'NG04DISC': os.path.join('ng04', 'disc_default.xbe'),
               'NG04DL': os.path.join('ng04', 'downloader.xbe'), 'NG04UP': os.path.join('ng04', 'update.xbe'),
               # XOD: the Xbox Live part of the console's dashboard (C:\xodash\xonlinedash.xbe, 5971; the player's own,
               # taken from their xemu hard disk image, never shipped): Xbox Live account creation
               'XOD': os.path.join('xod', 'xonlinedash.xbe'),
               # EU: Ninja Gaiden Black's European release ("Ninja Gaiden Black (Europe) (En,Fr,De,Es,It)"), a build of its
               # own: the US code compiled again with five languages, every address moved (project/docs/13)
               'EU': os.path.join('..', 'game', 'eu', 'default.xbe'),
               # NG04EU: Ninja Gaiden (2004)'s European disc 1.10.05 ("Ninja Gaiden (Europe, Australia)
               # (En,Ja,Fr,De,Es,It)"), a build of its own (2004-03-28): its own disassembly (work/disasm_NG04EU) and symbols
               'NG04EU': os.path.join('ng04eu', 'eu_default.xbe'),
               # the European disc's title update 1.14.05 (Insignia; TDATA/54430003/$u/default.xbe), built as the US update
               'NG04EUTU': os.path.join('ng04eutu', 'eutu_default.xbe'),
               # its SNES trilogy programs (Japanese, US), builds of their own like it: tables by name as the bundled
               # programs'. Its NinjaTrilogy.xbe has the same tables at the same addresses (checked: every table the same),
               # so it uses these
               'NG04EUTomoe': os.path.join('ng04eu', 'eu_NinjaTomoe.xbe'),
               # NG04JPD: the Japanese shop demo ("Ninja Gaiden (Japan) (Demo)", title 54438003, 1.00.32, 2004-01-21), a
               # build of its own a month before the US disc
               'NG04JPD': os.path.join('ng04jpd', 'jpd_default.xbe')},
        # builds of x2.1's own libraries (same code at other addresses): carried over by code matching, so the register
        # conventions verified on x2.1 hold
        from_x21=['NG04TU', 'NG04DISC', 'EU', 'NG04EU', 'NG04EUTU', 'NG04JPD'],
        # the downloader's XACT engine (its sound; the program's few calls into it are answered "done", so XACT's own use
        # of the DirectSound streams never runs)
        extra_sections={'NG04DL': ['XACTENG']},
        # plain CPU code (or calls to XAPI in .text): the downloader's XPR loading (D3D_AllocContiguousMemory /
        # D3D_FreeContiguousMemory go to XPhysicalAlloc / Free, Register and GetType only read and write the resource
        # header) and the C runtime's vector constructor iterator and an XPP state read that the linker put in XPP (called
        # from XNET / XONLINE)
        native={'NG04DL': [0x000404D0, 0x00040440, 0x0004C620, 0x0004C660, 0x000AEC00, 0x000B0853],
                # the updater: the same XPR loading and helpers, SetIndices (the index data and base vertex into the
                # device, read by the inline DrawIndexedPrimitive) and CreateIndexBuffer2 (an XMemAlloc and a header)
                'NG04UP': [0x00042290, 0x00042200, 0x000418C0, 0x00041900, 0x0003F320, 0x00041920, 0x0003E270,
                           0x0008C9FB],
                # the dashboard's Xbox Live part: the same functions of the same D3D library (matched by name and bytes)
                'XOD': [0x000EBEF0, 0x000EBE60, 0x000EBFA0, 0x000EBFE0, 0x000E8FE0, 0x000EA4F0, 0x000E7EA0,
                        0x0014C793]},
        # the dashboard calls two of the plain games' replacements from its own code (.text 0x4D323, 0x71E1B): its
        # D3DDevice_Reset (0xE8270) and XAudioDownloadEffectsImage (0x1034BF, its "dspimage" section) are instruction
        # for instruction Dead or Alive 1's (0x163A10 / 0x1AB55A: 66 and 172 instructions, addresses aside; docs/41 §4)
        keep={'XOD': {'D3DDevice_Reset', 'XAudioDownloadEffectsImage'}}, skip_more={'XOD': {'Reset'}},
        # the dashboard's own code calls XAPI's MU_CreateDeviceObject (0x66CB2: port, slot, ANSI_STRING; ret 0xC; docs/41 §2)
        named={'XOD': {0x00145EE8: ('XAPILIB', 'MU_CreateDeviceObject', 3)}}),
    # Dead or Alive (moved from the DOA port's tools/gen_aux_tables.py at doa-v1.1.0-final). Its inputs are in the DOA
    # port project's work dir: functions_<file>.csv, symbols_<file>.json and xbe/<file>.xbe, by these names.
    Group(
        'Dead or Alive', os.path.join('games', 'doa'), '_doa', 'doa', NOT_FOR_PLAIN_GAMES,
        files={'DOA2': 'DOA2', 'DOA1': 'Doa1', 'DOA3': 'DOA3', 'DOA3EU': 'DOA3EU', 'DOA3JP': 'DOA3JP', 'DOA3AS': 'DOA3AS',
               'DOAX': 'DOAX', 'DOAUP': 'DOAUP', 'DOA2TU': 'DOA2TU',
               'DOA1TU': 'Doa1TU'},  # DOAUP: Ultimate's update.xbe; *TU: its title update
        xbe_dir='xbe',
        # GetPalette2 returns the device's palette of a stage (+0xF98, which SetPalette writes) with a reference added;
        # CreateSurface2 (width, height, usage, format) makes a surface with data of its own (type word 0x81050001)
        named={'DOA3': {0x001B4B60: ('D3D8', 'D3DVolumeTexture_GetLevelDesc', 3)},
               # its European disc: DirectSoundUseFullHRTF (enter, the HRTF functions into the library's table 0x20C7C8,
               # leave; the US disc's 0x1C6B92 sets one pointer)
               'DOA3EU': {0x001F1D05: ('DSOUND', 'DirectSoundUseFullHRTF', 0)},
               # the voice library's XPP entry (docs/10 of the DOA port: its type compares and 7 arguments; the title
               # updates' by shift)
               'DOA2': {0x00345640: ('D3D8', 'D3DDevice_GetPalette2', 1),
                        0x003C123E: ('XAPILIB', 'XVoiceCreateMediaObjectEx', 7)},
               'DOA1': {0x00168610: ('D3D8', 'D3D_CreateSurface2', 4),
                        0x0022B867: ('XAPILIB', 'XVoiceCreateMediaObjectEx', 7)},
               'DOAX': {0x001E45A0: ('D3D8', 'D3DDevice_GetPalette2', 1),
                        0x001E39F0: ('D3D8', 'D3DDevice_GetScreenSpaceOffset', 2)}},
        # Dead or Alive 3 is of an older XDK (US: D3D8 3925; the European, Japanese and Asian discs': 4134)
        skip_more={x: NOT_OLD_XDK for x in ('DOA3', 'DOA3EU', 'DOA3JP', 'DOA3AS')},
        xdk_layers={'DOA3': [('oldxdk', OLDXDK_ROWS), ('', DSOUND_MASK_ROWS)], 'DOA3EU': [('oldxdk', OLDXDK_ROWS)],
                    'DOA3JP': [('oldxdk', OLDXDK_ROWS)], 'DOA3AS': [('oldxdk', OLDXDK_ROWS)],
                    'DOAX': [('x4928', X4928_ROWS)]},
        # D3D_SetPushBufferSize (two values into the library's data, read by its CreateDevice only), D3DResource_Register
        # (the resource header's Data + a base, to a physical address) and GetType (reads the header)
        # DOA2 also: GetViewport, GetVisibilityTestResult and GetTile (device fields the HLE keeps), SetIndices,
        # GetLevelCount, the contiguous memory functions, GetScreenSpaceOffset and GetPersistedSurface (the kernel's)
        native={'DOA2': [0x0034A450, 0x00347FA0, 0x00347F10, 0x00344360, 0x00344450, 0x003444F0, 0x00345700, 0x00348040,
                         0x003499F0, 0x00349A30, 0x00344600, 0x00344530,
                         # XPP: XMUPortFromDriveLetterA and XMUSlotFromDriveLetterA (arithmetic on the letter; asked for
                         # each save, U: too) and a read of a device type's state (the voice communicators': none)
                         0x003B986F, 0x003B988E, 0x003B98D2],
                # DOA1: the first three as above; GetDirect3D, GetDeviceCaps and GetCreationParameters (constants and a
                # device flag), SetIndices, GetLevelCount, the contiguous memory functions, SetVertexData4f and
                # SetVertexDataColor (methods at the put pointer), DirectSound's GetTime (the kernel's) and what it calls,
                # XPP's device state
                'DOA1': [0x00168C80, 0x00160A40, 0x00160900, 0x00162A90, 0x00162AA0, 0x00162AC0, 0x00164EB0, 0x001683C0,
                         0x0016AC30, 0x0016AC70, 0x00166900, 0x00166A40, 0x001AB135, 0x001A9453, 0x00223C51],
                # DOAX: GetType, Register, AllocContiguousMemory, SetPushBufferSize, GetPersistedSurface (the kernel's)
                'DOAX': [0x001E7E40, 0x001E7ED0, 0x001E8490, 0x001E90E0, 0x001E3920],
                # DOA3: GetDeviceCaps, GetType, Register, AllocContiguousMemory, SetPushBufferSize
                'DOA3': [0x001B0DE0, 0x001B47C0, 0x001B4A30, 0x001B4D80, 0x001B4EA0],
                # its European disc (XDK 4134): GetDeviceCaps, GetType, Register, SetPushBufferSize (the same code), and
                # XPP's stores of eax into its globals (called by _cinit, as doa1.xbe's)
                'DOA3EU': [0x001DCC80, 0x001E0FF0, 0x001E1240, 0x001E1EE0, 0x00212144],
                # Ultimate's update.xbe (the XDK 5849 online updater): as the 2004 one's, AllocContiguousMemory,
                # Register, GetType, SetIndices and CreateIndexBuffer2; FreeContiguousMemory (XFreeMemory), a D3D getter
                # writing 1, and the C runtime's vector constructor iterator in XPP
                'DOAUP': [0x00041510, 0x00041EE0, 0x00041E50, 0x0003EF70, 0x00041570, 0x00041550, 0x0003DEC0, 0x0008CE7B]},
        # Dead or Alive Ultimate's title update (TDATA\54430006\$u, from Xbox Live by update.xbe): the disc's programs built
        # again with the same libraries, every library section the same size and further on by one shift. Their special
        # functions are the disc's at that shift: checked one by one, the same instructions with their absolute addresses
        # moved by it too (2026-12-07). Dead or Alive 3's Japanese and Asian discs are the same: the European disc's
        # libraries 0x940 / 0x3D40 further back (every library section byte for byte the same but addresses).
        same_libraries={'DOA2TU': ('DOA2', 0x39E0), 'DOA1TU': ('DOA1', 0x300), 'DOA3JP': ('DOA3EU', -0x940),
                        'DOA3AS': ('DOA3EU', -0x3D40)},
        # doa1.xbe's: XPP's stores of eax into its globals at start-up (called through a pointer) are a function of
        # their own in its function table, part of the one before in the disc's
        native_more={'DOA1TU': [0x00224477]}),
    # Tenchu: Return from Darkness / Tenchu 3 Kaiki no Shou (K2 / From Software, 2004; project/docs/38). XDK 5849 qfe 1,
    # plain D3D8 / DSOUND as Dead or Alive Ultimate's. Its inputs are in this project's work dir (functions_<name>.csv,
    # symbols_<name>.json), the XBEs where project/tools/xiso_take.py put them. T3EU: the European disc's default.xbe,
    # which asks for the language and starts UK.xbe or France.xbe.
    Group(
        'Tenchu', os.path.join('games', 'tenchu'), '_tenchu', 'port', NOT_FOR_PLAIN_GAMES,
        programs=['T3JP', 'T3US', 'T3UK', 'T3FR', 'T3EU'],
        paths={'T3JP': os.path.join('tenchu3', 'jp', 'default.xbe'), 'T3US': os.path.join('tenchu3', 'us', 'default.xbe'),
               'T3UK': os.path.join('tenchu3', 'eu', 'UK.xbe'), 'T3FR': os.path.join('tenchu3', 'eu', 'France.xbe'),
               'T3EU': os.path.join('tenchu3', 'eu', 'default.xbe')},
        # the voice library's entry, the one function of DOA2's shape (7 arguments, ret 0x1C)
        named={'T3JP': {0x00400EF2: ('XAPILIB', 'XVoiceCreateMediaObjectEx', 7)}},
        # DOA2's of the same library that it links, matched by name with the same instructions (addresses masked) or,
        # unnamed, as the one function of that shape: GetType, GetVisibilityTestResult, SetIndices, GetLevelCount,
        # FreeContiguousMemory (0x342240) and XPP's device type state read (0x3F9586). The rest of DOA2's it does not link
        # (no function of their shape). 0x33CF10 (mov eax, [esp+4]; mov dword [eax], 1; ret 4: writes 1 through its one
        # argument), the first stop of its first run (D3DX calls it from 0x34F157 after a texture check, project/docs/40);
        # the same 13 bytes run natively in Doa1.xbe (0x162A90, D3DDevice_GetDirect3D there), Dead or Alive Ultimate's
        # update.xbe (0x3DEC0) and Ninja Gaiden 2004's (0x3E270). D3DDevice_GetDeviceCaps 0x33CF20 (its second stop):
        # copies 0x35 dwords from 0x4FC980, a table of .data initialised in the file that no code writes (the only
        # reference to it is this function's; four byte matches in DOLBY are the DSP's image, never run as x86), the same
        # 0xD4 bytes as Doa1.xbe's table, whose GetDeviceCaps (0x162AA0, the same instructions) runs natively.
        # XAudioCreatePcmFormat 0x36FE20 (its fourth stop, called by the WMA player at 0x30037F through the jmp at 0x36D3D6):
        # a WAVEFORMATEX from its four arguments into the caller's, no global, no call, ret 0x10; and that jmp.
        # D3DDevice_SetVertexShaderConstantNotInline 0x33F9B0 (its sixth stop, from 0x4B37F): copies the constants into the
        # library's own copy at 0x34B5E0 (unless bit 0x10 of 0x34C6A8), then calls NotInlineFast 0x33F8D0 (HLE) with the
        # same registers: ecx the register, edx the data, the count pushed; ret 4.
        native={'T3JP': [0x00341370, 0x0033D160, 0x0033E290, 0x0033FFF0, 0x00342240, 0x003F9586, 0x0033CF10,
                         0x0033CF20, 0x0036FE20, 0x0036D3D6, 0x0033F9B0]},
        # the American, English and French programs: the Japanese one's libraries 0x380 / 0x540 / 0x5C0 further back, every
        # function at that shift with the same instructions (project/tools/lib_pairs.py, project/docs/38); their data at
        # shifts of their own, from their own symbols
        same_libraries={'T3US': ('T3JP', -0x380), 'T3UK': ('T3JP', -0x540), 'T3FR': ('T3JP', -0x5C0)},
        # their disassemblies' wrong splits differ (project/docs/39)
        agreed=[('T3JP', 'T3US', 'T3UK', 'T3FR')]),
]


def layer_entries(g, x):
    """A program's xdk layer rows in ENTRY's form (kind, address, name, replacement, parameters, returns)"""
    return [('HN', '0x00000000', api, '%s.%s' % (prefix, impl) if prefix else impl, params, ret)
            for prefix, rows in g.xdk_layers.get(x, []) for api, impl, params, ret in rows]


ENTRY = re.compile(r'^\s*(H|HN)\((0x[0-9a-fA-F]+),\s*(?:"([^"]+)",\s*)?(\w+),\s*"([^"]*)",\s*(true|false)\)')


def base_name(n):
    n = re.sub(r'__LTCG.*$', '', n)
    n = re.sub(r'_\d+$', '', n)
    return n


def lookup(by_name, api):
    """The symbol for an entry's name: as written, or with the prefix XbSymbolDatabase gives it."""
    for cand in (api, 'D3DDevice_' + api, 'D3D_' + api, 'Direct3D_' + api, 'IDirectSound_' + api):
        s = by_name.get(cand) or by_name.get(base_name(cand))
        if s:
            return s
    return None


def sources(sym):
    if sym['cc'] == 'stdcall':  # plain stdcall: every parameter on the stack (XbSymbolDatabase may still say eax)
        return ' '.join('s s' if q['where'] == 'psh2' else 's' for q in sym['params'])
    out = []
    for q in sym['params']:
        w = q['where']
        out.append('s' if w == 'psh' else 's s' if w == 'psh2' else w)
    return ' '.join(out)


def jump_thunks(xbe_path, rows):
    """{thunk address: target} for functions that are a single `jmp rel32` (XAPI's `jmp XInitDevices` entry)."""
    d = open(xbe_path, 'rb').read()
    base = struct.unpack_from('<I', d, 0x104)[0]
    n = struct.unpack_from('<I', d, 0x11C)[0]
    sh = struct.unpack_from('<I', d, 0x120)[0] - base
    secs = [struct.unpack_from('<6I', d, sh + i * 0x38) for i in range(n)]
    out = {}
    for r in rows:
        a = int(r['address'], 16)
        for fl, va, vs, ra, rs, na in secs:
            if va <= a < va + rs and d[ra + a - va] == 0xE9:
                out[a] = (a + 5 + struct.unpack_from('<i', d, ra + a - va + 1)[0]) & 0xFFFFFFFF
    return out


def trivial_functions(xbe_path, rows):
    """Library functions that only set registers and return (e.g. `mov eax, 1; ret 4`): no memory, no hardware, so the
    original code runs as is (an Hle entry without an implementation)."""
    d = open(xbe_path, 'rb').read()
    base = struct.unpack_from('<I', d, 0x104)[0]
    n = struct.unpack_from('<I', d, 0x11C)[0]
    sh = struct.unpack_from('<I', d, 0x120)[0] - base
    secs = [struct.unpack_from('<6I', d, sh + i * 0x38) for i in range(n)]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    out = []
    for r in rows:
        a, size = int(r['address'], 16), int(r['size'])
        if size > 16:
            continue
        blob = None
        for fl, va, vs, ra, rs, na in secs:
            if va <= a < va + rs:
                blob = d[ra + a - va: ra + a - va + size]
        if not blob:
            continue
        ok = False
        for ins in md.disasm(blob, a):
            if '[' in ins.op_str:
                break
            if ins.mnemonic in ('ret', 'retn'):
                ok = True
                break
            if ins.mnemonic not in ('mov', 'xor', 'or', 'nop'):
                break
        if ok:
            out.append(r)
    return out


def check_native(x, a, rows, report):
    """A function left to run as it is must have no other function of the table starting inside it: the loader hooks every
    function start, and a start inside code that runs (a wrong split of the disassembler's, as Tenchu 3 Japan's six inside
    D3DTexture_GetSurfaceLevel2) would write a jump into it. One that is no start of the table is never hooked, so it
    runs as it is anyway (Dead or Alive 3 Japan's 0x211804, part of 0x2117EB in its disassembly): reported only."""
    size = {int(r['address'], 16): int(r['size']) for r in rows}
    if a not in size:
        report.append('  %s: 0x%08x runs natively and is no function start of its table, so it is never hooked' % (x, a))
        return
    inside = [b for b in size if a < b < a + size[a]]
    if inside:
        raise SystemExit('%s: 0x%08x runs natively but %s start inside it' % (x, a, ' '.join('0x%08x' % b for b in inside)))


def generate(g, work, src):
    """Group g's tables into src/g.out, its inputs from work"""
    xbes, suffix, skip = g.programs, g.suffix, g.skip
    out_dir = os.path.join(src, g.out)
    os.makedirs(out_dir, exist_ok=True)
    funcs, syms = {}, {}
    for x in xbes:
        funcs[x] = list(csv.DictReader(open(g.work_file(work, 'functions_%s.csv', x), encoding='utf-8')))
        syms[x] = json.load(open(g.work_file(work, 'symbols_%s.json', x), encoding='utf-8'))
        for a, (lib, name, n) in g.named.get(x, {}).items():
            syms[x].append({'addr': a, 'lib': lib, 'kind': 'FUN', 'cc': 'stdcall', 'name': name,
                            'params': [{'where': 'psh', 'name': 'p%d' % i} for i in range(n)]})
    agreement = []
    for members in g.agreed:
        agreement += agree_functions(g, funcs, members)

    with open(os.path.join(out_dir, 'functions.inc'), 'w', newline='\n') as f:
        f.write('// Generated by tools/gen_aux_tables.py from work/functions_<xbe>.csv. Do not edit.\n')
        f.write('// Functions in the D3D, DSOUND and XPP sections of each bundled XBE: address, size in bytes, name.\n')
        for x in xbes:
            rows = sorted((r for r in funcs[x] if r['section'] in g.sections_of(x)), key=lambda r: int(r['address'], 16))
            seen = set()
            f.write('static const LibFunc kAux%s[] = {\n' % x)
            for r in rows:
                a = int(r['address'], 16)
                if a in seen:
                    continue
                seen.add(a)
                f.write('    {0x%08xu, %su, "%s"},\n' % (a, r['size'], r['name']))
            f.write('};\n')
        f.write('static const AuxFuncs kAuxFuncs%s[] = {\n' % suffix.strip('_').capitalize())
        for x in xbes:
            f.write('    {"%s", kAux%s, sizeof kAux%s / sizeof kAux%s[0]},\n' % (x, x, x, x))
        f.write('};\n')

    code_maps, x21 = {}, None
    if g.from_x21:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # run with -I: the tools folder is not on the path
        import x21_map
        x21 = x21_map.x21_entries(src)
        for x in g.from_x21:
            code_maps[x] = x21_map.CodeMap(os.path.join(work, '..', 'game', 'x21', 'default.xbe'),
                                           os.path.join(work, 'functions_x21.csv'), g.xbe(work, x),
                                           os.path.join(work, 'functions_%s.csv' % x))
        x21_by_name = {}
        for q in json.load(open(os.path.join(work, 'symbols_x21.json'), encoding='utf-8')):
            if q['kind'] == 'FUN':
                x21_by_name.setdefault(q['name'], q)
                x21_by_name.setdefault(base_name(q['name']), q)
        ngb_layout = [int(v, 16) for v in re.search(r'kLayoutNgb = \{([^}]*)\}', open(
            os.path.join(src, 'games', 'ngb', 'hle_tables.cpp'), encoding='utf-8').read())[1].replace(' ', '').split(',')]

    with open(os.path.join(out_dir, 'layout.inc'), 'w', newline='\n') as f:
        f.write('// Generated by tools/gen_aux_tables.py from XbSymbolDatabase variables. Do not edit.\n')
        f.write('// {xbe, {g_pdevice, device_object, push_segment, render_state, texture_state, streams, dirty_flags, vs_constants}},\n')
        f.write('// 0 = not a fixed address in this build: the loader allocates it.\n')
        for x in xbes:
            v = {s['name']: s['addr'] for s in syms[x] if s['kind'] == 'VAR'}
            lay = [v.get('D3D_g_pDevice', 0), 0, 0, v.get('D3D_g_RenderState', 0), v.get('D3D_g_DeferredTextureState', 0),
                   v.get('D3D_g_Stream', 0), 0, 0]
            if x in code_maps:  # x2.1's fixed layout at the addresses its paired code uses here (unanimous votes only)
                lay = []
                for a in ngb_layout:
                    m = code_maps[x].data(a)
                    assert m and m[1] == m[2], (x, hex(a), m)
                    lay.append(m[0])
            f.write('{"%s", {%s}},\n' % (x, ', '.join('0x%08Xu' % a for a in lay)))

    report = agreement
    tus = list(TUS.items())
    if g.xdk_layers:
        tus.insert(0, ('xdk', ("the xdk layers (its group's xdk_layers in tools/gen_aux_tables.py)", 'hle_xdk_table_aux')))
    layer_done = {x: set() for x in xbes}  # the functions a layer replaces: no core file's entry for them
    for tu, (rel, selector) in tus:
        entries = [] if tu == 'xdk' else [m.groups() for r in rel.split() for m in map(ENTRY.match, open(os.path.join(src, r), encoding='utf-8').read().splitlines()) if m]
        name = tu.capitalize()
        with open(os.path.join(out_dir, tu + '_tables.inc'), 'w', newline='\n') as f:
            f.write('// Generated by tools/gen_aux_tables.py from the H() entries in %s and XbSymbolDatabase. Do not edit.\n' % rel)
            f.write('// {address, name, replacement, parameter sources, returns a value}\n')
            for x in xbes:
                by_name = {}
                for s in syms[x]:
                    if s['kind'] == 'FUN':
                        by_name.setdefault(s['name'], s)
                        by_name.setdefault(base_name(s['name']), s)
                done = set()
                out = []
                if x in code_maps:
                    for a21, api, impl, params, ret in x21[tu]:
                        a = code_maps[x].func(a21)
                        how = 'x2.1 0x%08x' % a21
                        if a is None:  # no unique code match: the same name, if XbSymbolDatabase's parameters agree with x2.1's
                            s, s21 = lookup(by_name, api), lookup(x21_by_name, api)
                            same_params = s and s21 and [q['name'] for q in s['params']] == [q['name'] for q in s21['params']]
                            if s and sources(s) == params:
                                a, how = s['addr'], 'by name; x2.1 0x%08x' % a21
                            elif same_params and sources(s21) == params:  # same parameters, other registers (LTCG)
                                a, how, params = s['addr'], 'by name, its registers; x2.1 0x%08x "%s"' % (a21, params), sources(s)
                            else:
                                report.append('  %s %s: %s (x2.1 0x%08x, "%s") has no match here%s' % (
                                    x, tu, api, a21, params, ': named %s "%s"' % (s['name'], sources(s)) if s else ''))
                                continue
                        if a in done:
                            continue
                        done.add(a)
                        out.append('    {0x%08xu, "%s", "%s", "%s", %s}, // %s' % (a, api, impl, params, ret, how))
                for kind, addr, api, impl, params, ret in ([] if x in code_maps else layer_entries(g, x) if tu == 'xdk' else entries):
                    api = api or impl
                    s = None
                    for cand in (api, 'D3DDevice_' + api, 'D3D_' + api, 'Direct3D_' + api, 'IDirectSound_' + api,
                                 api[4:] if api.startswith('D3D_') else api):  # XbSymbolDatabase: Get2DSurfaceDesc
                        s = by_name.get(cand) or by_name.get(base_name(cand))
                        if s:
                            break
                    if not s or s['addr'] in done or (tu != 'xdk' and s['addr'] in layer_done[x]):
                        continue
                    if (api in skip and api not in g.keep.get(x, ())) or api in g.skip_more.get(x, ()):
                        continue
                    p = params if api in FIXED_PARAMS else sources(s)
                    if len(p.split()) != len(params.split()):
                        report.append('  %s %s: %s at 0x%08x has %d parameters, the implementation takes %d' %
                                      (x, tu, s['name'], s['addr'], len(p.split()), len(params.split())))
                        continue
                    done.add(s['addr'])
                    if tu == 'xdk':
                        layer_done[x].add(s['addr'])
                    out.append('    {0x%08xu, "%s", "%s", "%s", %s},' % (s['addr'], s['name'], impl, p, ret))
                xbe_path = g.xbe(work, x)
                by_addr = {int(line.split(',')[0].strip().split('{')[1][2:-1], 16): line for line in out}
                for a, target in jump_thunks(xbe_path, [r for r in funcs[x] if r['section'] in g.sections_of(x)]).items():
                    if a not in done and target in by_addr:
                        done.add(a)
                        line = by_addr[target].replace('0x%08xu' % target, '0x%08xu' % a, 1)
                        out.append(line + ' // jmp thunk to 0x%08x' % target)
                if tu == 'device':  # trivial register-only functions run natively (listed once, in the device table)
                    rows = [r for r in funcs[x] if r['section'] in g.sections_of(x)]
                    for a in g.native.get(x, []):
                        if a not in done and a not in layer_done[x]:
                            check_native(x, a, rows, report)
                            done.add(a)
                            name_a = next((r['name'] for r in rows if int(r['address'], 16) == a), 'FUN_%08x' % a)
                            out.append('    {0x%08xu, "%s", nullptr, "", false}, // plain code: runs natively' % (a, name_a))
                    for r in trivial_functions(g.xbe(work, x), rows):
                        a = int(r['address'], 16)
                        if a not in done and a not in layer_done[x]:
                            check_native(x, a, rows, report)
                            done.add(a)
                            out.append('    {0x%08xu, "%s", nullptr, "", false}, // only sets registers and returns: runs natively' % (a, r['name']))
                f.write('static const HleEntry kAux%s%s[] = {\n%s\n    {0, nullptr, nullptr, "", false},\n};\n' % (name, x, '\n'.join(out)))
                report.append('%s %s: %d entries' % (x, tu, len(out)))
            f.write('static const HleEntry *%s%s(const char *xbe, size_t *count)\n{\n' % (selector, suffix))
            for x in xbes:
                f.write('    if (!strcmp(xbe, "%s")) {\n        *count = sizeof kAux%s%s / sizeof kAux%s%s[0] - 1;\n        return kAux%s%s;\n    }\n'
                        % (x, name, x, name, x, name, x))
            f.write('    *count = 0;\n    return nullptr;\n}\n')
    print('\n'.join(report))


def main():
    work = {'port': sys.argv[1], 'doa': sys.argv[3] if len(sys.argv) > 3 else None}
    for g in GROUPS:
        if work[g.work]:
            generate(g, work[g.work], sys.argv[2])


if __name__ == '__main__':
    main()
