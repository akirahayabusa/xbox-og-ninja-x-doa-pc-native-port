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
    buf[n++] = 0xB8; // mov eax, impl
    uint32_t impl = (uint32_t)(uintptr_t)h.impl;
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
