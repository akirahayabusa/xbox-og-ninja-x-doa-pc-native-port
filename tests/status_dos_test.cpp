// The Xbox kernel's RtlNtStatusToDosError (loader/src/kernel/status_dos.cpp) alone: run by every build (loader
// CMakeLists.txt status_dos_test; a failure fails it). The cases: each rule of the kernel's function, and codes read
// in its disassembly that the host's table gives otherwise (Windows 11), with the ones Wine / ReactOS and the kernel
// agree on.
#include "kernel/status_dos.h"

#include <cstdio>

static int g_failed;

static void check(const char *what, uint32_t status, uint32_t want)
{
    uint32_t got = xk::status_to_dos_error(status);
    if (got != want) g_failed++;
    printf("%s  %s: 0x%08X -> %u%s\n", got == want ? "ok  " : "FAIL", what, status, got, got == want ? "" : " (wrong)");
}

int main()
{
    // the table
    check("STATUS_SUCCESS", 0x00000000u, 0);
    check("STATUS_PENDING: ERROR_IO_PENDING", 0x00000103u, 997);
    check("STATUS_BUFFER_OVERFLOW: ERROR_MORE_DATA", 0x80000005u, 234);
    check("STATUS_ACCESS_DENIED", 0xC0000022u, 5);
    check("STATUS_OBJECT_NAME_NOT_FOUND: ERROR_FILE_NOT_FOUND", 0xC0000034u, 2);
    check("STATUS_OBJECT_NAME_COLLISION: ERROR_ALREADY_EXISTS", 0xC0000035u, 183);
    // the kernel's, where Windows 11 gives otherwise (433, 5010, 5010, 1236)
    check("STATUS_NO_SUCH_DEVICE: ERROR_FILE_NOT_FOUND", 0xC000000Eu, 2);
    check("0xC000022A gives itself", 0xC000022Au, 0xC000022Au);
    check("0xC000022B gives itself", 0xC000022Bu, 0xC000022Bu);
    check("STATUS_LPC_REPLY_LOST: ERROR_INTERNAL_ERROR", 0xC0000253u, 1359);
    // the rules around the table
    check("customer bit: the status", 0x20001234u, 0x20001234u);
    check("customer bit in 0xE...: the status", 0xE0000001u, 0xE0000001u);
    check("0x8007xxxx: its low word", 0x80070005u, 5);
    check("0xD... is 0xC...", 0xD0000034u, 2);
    check("0xC001xxxx not in the table: its low word", 0xC0010057u, 0x57);
    check("none: ERROR_MR_MID_NOT_FOUND", 0xC0FFFFFFu, 317);
    check("none below the table's codes: ERROR_MR_MID_NOT_FOUND", 0x00000001u, 317);

    const uint32_t (*pairs)[2];
    size_t n = xk::status_dos_pairs(&pairs);
    bool sorted = true;
    for (size_t i = 1; i < n; i++)
        if (pairs[i - 1][0] >= pairs[i][0]) sorted = false;
    if (!sorted || n != 611) g_failed++;
    printf("%s  the kernel's codes: %zu (611), sorted without repeats: %s\n", sorted && n == 611 ? "ok  " : "FAIL", n,
           sorted ? "yes" : "no");
    for (size_t i = 0; i < n; i++)
        if (xk::status_to_dos_error(pairs[i][0]) != pairs[i][1]) {
            g_failed++;
            printf("FAIL  0x%08X does not give its code %u\n", pairs[i][0], pairs[i][1]);
        }

    printf("status_dos_test: %s\n", g_failed ? "FAILED" : "all passed");
    return g_failed ? 1 : 0;
}
