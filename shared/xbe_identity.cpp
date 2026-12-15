// An XBE's identity: its SHA-256 with extract-xiso's media patch put back (xbe_identity.h).
#include "xbe_identity.h"

#include "sha256.h"

#include <windows.h>

#include <cstring>

namespace {

// extract-xiso's XISO_MEDIA_ENABLE as it leaves it: call the media check, test eax,eax, jmp (EB) where the XDK has jge (7D)
const uint8_t kPatched[] = {0xE8, 0xCA, 0xFD, 0xFF, 0xFF, 0x85, 0xC0, 0xEB};
const size_t kByte = 7;
const uint8_t kOriginal = 0x7D;

size_t find_patched(const std::vector<uint8_t> &b, size_t from)
{
    if (b.size() < sizeof kPatched) return b.size();
    for (size_t i = from; i + sizeof kPatched <= b.size(); i++) {
        if (b[i] == kPatched[0] && !memcmp(&b[i], kPatched, sizeof kPatched)) return i;
    }
    return b.size();
}

} // namespace

size_t undo_xiso_media_patch(std::vector<uint8_t> &xbe)
{
    size_t n = 0;
    for (size_t i = find_patched(xbe, 0); i < xbe.size(); i = find_patched(xbe, i + sizeof kPatched)) {
        xbe[i + kByte] = kOriginal;
        n++;
    }
    return n;
}

std::string xbe_sha256(const std::vector<uint8_t> &xbe, size_t *put_back)
{
    if (put_back) *put_back = 0;
    if (find_patched(xbe, 0) == xbe.size()) return sha256_hex(xbe); // the usual case: no copy
    std::vector<uint8_t> b = xbe;
    const size_t n = undo_xiso_media_patch(b);
    if (put_back) *put_back = n;
    return sha256_hex(b);
}

std::string xbe_sha256_file(const std::wstring &path)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) return "";
    LARGE_INTEGER size = {};
    bool ok = GetFileSizeEx(f, &size) && size.QuadPart < (1ll << 30); // programs are a few MB
    std::vector<uint8_t> b(ok ? (size_t)size.QuadPart : 0);
    DWORD got = 0;
    ok = ok && ReadFile(f, b.data(), (DWORD)b.size(), &got, nullptr) && got == b.size();
    CloseHandle(f);
    return ok ? xbe_sha256(b) : "";
}
