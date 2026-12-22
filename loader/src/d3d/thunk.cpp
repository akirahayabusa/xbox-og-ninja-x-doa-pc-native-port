// Moved from d3d/dispatch.cpp as it was (d3d/thunk.h).
#include "d3d/thunk.h"

#include "common.h"
#include "game_load.h"

#include <windows.h>

#include <cstring>
#include <string>
#include <vector>

namespace xd3d {

namespace {

// Executable memory for the generated thunks. A full block is left in place (its thunks are in use) and a new one
// taken; the first version wrote past its single 512 KB block once that was used up.
constexpr size_t kCodeBlock = 0x80000;
uint8_t *g_code;
size_t g_code_used, g_code_size;

// Around a D3D library call in its thunk (game_load.cpp): the registers the thunk still needs are kept.
__declspec(naked) void span_enter_saved()
{
    __asm {
        push eax
        push ecx
        push edx
        call game_load_span_enter
        pop edx
        pop ecx
        pop eax
        ret
    }
}

__declspec(naked) void span_leave_saved()
{
    __asm {
        push eax
        push ecx
        push edx
        call game_load_span_leave
        pop edx
        pop ecx
        pop eax
        ret
    }
}

const volatile uint8_t *g_exit_due;
void *const *g_exit_call;

void *const g_span_enter = (void *)&span_enter_saved, *const g_span_leave = (void *)&span_leave_saved;

// call dword ptr [p]
int emit_call_ptr(uint8_t *buf, void *const *p)
{
    buf[0] = 0xFF;
    buf[1] = 0x15;
    uint32_t a = (uint32_t)(uintptr_t)p;
    memcpy(buf + 2, &a, 4);
    return 6;
}

int reg_code(const std::string &r)
{
    static const char *names[] = {"eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi"};
    for (int i = 0; i < 8; i++)
        if (r == names[i]) return i;
    return -1;
}

} // namespace

uint8_t *code_alloc(size_t n)
{
    n = (n + 15) & ~(size_t)15;
    if (!g_code || g_code_used + n > g_code_size) {
        size_t size = n > kCodeBlock ? n : kCodeBlock;
        uint8_t *block = (uint8_t *)VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!block) {
            logf("hooks: no executable memory for %zu bytes of thunks", n);
            ExitProcess(3);
        }
        if (g_code) logf("hooks: thunk block full (%zu bytes used), a new %zu-byte block", g_code_used, size);
        g_code = block;
        g_code_used = 0;
        g_code_size = size;
    }
    uint8_t *p = g_code + g_code_used;
    g_code_used += n;
    return p;
}

void write_jmp(uint8_t *from, const void *to)
{
    from[0] = 0xE9;
    int32_t rel = (int32_t)((uintptr_t)to - (uintptr_t)(from + 5));
    memcpy(from + 1, &rel, 4);
}

// The gate in front of a replacement only checked against the library's disassembly (dispatch.h HleImpl::static_only).
// It takes the place of the replacement's address in the thunk's `mov eax, impl; call eax`, so the thunk's whole path
// (registers and XMM0-7 kept, parameters arranged, the load meter) is the same on every call, the first included; the
// gate is `jmp [slot]`, and slot starts at a stub that logs the first call, sets slot to the replacement and jumps
// through slot, then every call goes from the gate straight to the replacement. The stub runs where the replacement
// would: after the thunk saved XMM0-7, with the replacement's parameters and the thunk's return address on the stack,
// which it leaves as they are (pushad / pushfd and their pops around a stdcall). Two threads at once: both log through
// one InterlockedExchange (one line) and both store the same slot; neither waits.
struct FirstCall {
    void *volatile slot;
    void *fn;
    const char *name, *where;
    volatile LONG told;
};

void __stdcall first_call_note(FirstCall *g)
{
    if (!InterlockedExchange(&g->told, 1))
        logf("hle: first call of %s (statically checked only, %s)", g->name, g->where);
    InterlockedExchangePointer((void *volatile *)&g->slot, g->fn);
}

void *first_call_gate(const Hle &h)
{
    auto *g = new FirstCall{nullptr, h.impl, h.name, h.static_only, 0};
    const uint32_t slot = (uint32_t)(uintptr_t)&g->slot;
    uint8_t *note = code_alloc(32);
    int n = 0;
    note[n++] = 0x60; // pushad
    note[n++] = 0x9C; // pushfd
    note[n++] = 0x68; // push g
    uint32_t a = (uint32_t)(uintptr_t)g;
    memcpy(note + n, &a, 4), n += 4;
    note[n++] = 0xB8; // mov eax, first_call_note
    a = (uint32_t)(uintptr_t)&first_call_note;
    memcpy(note + n, &a, 4), n += 4;
    note[n++] = 0xFF, note[n++] = 0xD0; // call eax (stdcall: pops g)
    note[n++] = 0x9D; // popfd
    note[n++] = 0x61; // popad
    note[n++] = 0xFF, note[n++] = 0x25; // jmp dword ptr [slot]: the replacement now
    memcpy(note + n, &slot, 4);
    g->slot = note;
    uint8_t *gate = code_alloc(6);
    gate[0] = 0xFF, gate[1] = 0x25; // jmp dword ptr [slot]
    memcpy(gate + 2, &slot, 4);
    return gate;
}

void thunk_exit_check(const volatile uint8_t *due, void *const *call)
{
    g_exit_due = due;
    g_exit_call = call;
}

// Generate the thunk described in dispatch.h. Returns nullptr on a bad spec. `span`: a D3D library call, timed for the
// engine's load meter (game_load.cpp).
void *make_thunk(const Hle &h, bool span)
{
    std::vector<std::string> params;
    {
        std::string p = h.params, tok;
        for (char c : p + " ") {
            if (c == ' ' || c == ',') {
                if (!tok.empty()) params.push_back(tok);
                tok.clear();
            } else {
                tok += c;
            }
        }
    }
    std::vector<int> stack_index(params.size(), -1);
    int stack_args = 0;
    for (size_t i = 0; i < params.size(); i++) {
        if (params[i] == "s") stack_index[i] = stack_args++;
        else if (reg_code(params[i]) < 0) return nullptr;
    }
    uint8_t buf[384];
    int n = 0;
    int saved = 0;
    // XMM0-7 kept across the call: the game is built with the D3D library's link-time code generation, which knows
    // the library's own functions leave the SSE registers alone, so it keeps values in them across those calls; this
    // C++ does not (a 16-byte memcpy alone is a movups through xmm0). Ninja Gaiden Black's FUN_0019e150 builds a
    // vertex constant from xmm0/xmm2 after three SetVertexShaderConstant1 calls: clobbered, the cloth's light floor
    // c40 came out (2,1,2,2) and the streamers on the chapter-1 fences drew white instead of dark grey (the user,
    // 2026-11-09; run/play: [c40probe], watch on 0x3D8EF8).
    buf[n++] = 0x81; buf[n++] = 0xEC; // sub esp, 128
    { uint32_t k = 128; memcpy(buf + n, &k, 4); n += 4; }
    for (int x = 0; x < 8; x++) { // movups [esp + 16x], xmmX
        buf[n++] = 0x0F; buf[n++] = 0x11; buf[n++] = (uint8_t)(0x44 | (x << 3)); buf[n++] = 0x24; buf[n++] = (uint8_t)(16 * x);
    }
    const int xmm_area = 128;
    if (span) n += emit_call_ptr(buf + n, &g_span_enter);
    buf[n++] = 0x51; // push ecx
    buf[n++] = 0x52; // push edx
    saved = 2;
    if (!h.returns) {
        buf[n++] = 0x50; // push eax
        saved = 3;
    }
    int pushed = 0;
    for (int i = (int)params.size() - 1; i >= 0; i--) {
        if (stack_index[i] >= 0) {
            int off = 4 + 4 * stack_index[i] + 4 * (saved + pushed) + xmm_area;
            if (off < 128) {
                buf[n++] = 0xFF; buf[n++] = 0x74; buf[n++] = 0x24; buf[n++] = (uint8_t)off; // push [esp+off8]
            } else {
                buf[n++] = 0xFF; buf[n++] = 0xB4; buf[n++] = 0x24;
                memcpy(buf + n, &off, 4);
                n += 4;
            }
        } else {
            buf[n++] = (uint8_t)(0x50 + reg_code(params[i])); // push reg
        }
        pushed++;
    }
    buf[n++] = 0xB8; // mov eax, impl (or its first-call gate)
    uint32_t impl = (uint32_t)(uintptr_t)(h.static_only ? first_call_gate(h) : h.impl);
    memcpy(buf + n, &impl, 4);
    n += 4;
    buf[n++] = 0xFF; buf[n++] = 0xD0; // call eax (impl is __stdcall: pops its parameters)
    if (span) n += emit_call_ptr(buf + n, &g_span_leave);
    if (!h.returns) buf[n++] = 0x58; // pop eax
    buf[n++] = 0x5A; // pop edx
    buf[n++] = 0x59; // pop ecx
    for (int x = 0; x < 8; x++) { // movups xmmX, [esp + 16x]
        buf[n++] = 0x0F; buf[n++] = 0x10; buf[n++] = (uint8_t)(0x44 | (x << 3)); buf[n++] = 0x24; buf[n++] = (uint8_t)(16 * x);
    }
    buf[n++] = 0x81; buf[n++] = 0xC4; // add esp, 128
    { uint32_t k = 128; memcpy(buf + n, &k, 4); n += 4; }
    if (g_exit_due) {
        buf[n++] = 0x80, buf[n++] = 0x3D; // cmp byte ptr [due], 0
        const uint32_t due = (uint32_t)(uintptr_t)g_exit_due;
        memcpy(buf + n, &due, 4), n += 4;
        buf[n++] = 0x00;
        buf[n++] = 0x74, buf[n++] = 6; // je: over the call
        n += emit_call_ptr(buf + n, g_exit_call);
    }
    if (stack_args) {
        buf[n++] = 0xC2; // ret imm16
        uint16_t r = (uint16_t)(stack_args * 4);
        memcpy(buf + n, &r, 2);
        n += 2;
    } else {
        buf[n++] = 0xC3;
    }
    uint8_t *p = code_alloc(n);
    memcpy(p, buf, n);
    return p;
}

} // namespace xd3d
