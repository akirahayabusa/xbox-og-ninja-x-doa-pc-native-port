// The soundtrack database (loader/src/audio/st_db.cpp) alone: built, then read back by the offsets XAPI reads (st_db.h),
// and by parse. Run by every build (loader CMakeLists.txt soundtrack_test; a failure fails it).
#include "audio/st_db.h"

#include <cstdio>

static int g_failed;

static void check(const char *what, long got, long want)
{
    if (got != want) g_failed++;
    printf("%s  %s: %ld%s\n", got == want ? "ok  " : "FAIL", what, got, got == want ? "" : " (wrong)");
}

static uint32_t rd(const std::vector<uint8_t> &d, size_t o) { return d[o] | d[o + 1] << 8 | d[o + 2] << 16 | (uint32_t)d[o + 3] << 24; }

int main()
{
    using namespace stdb;
    std::vector<Soundtrack> in(2);
    in[0].id = 0;
    in[0].name = u"CD one";
    for (uint32_t i = 0; i < 8; i++) in[0].songs.push_back({i, 1000 * (i + 1), u"song " + std::u16string(1, (char16_t)(u'a' + i))});
    in[1].id = 7;
    in[1].name = u"a name longer than the thirty-one units it can hold";
    in[1].songs.push_back({0x70000, 61000, u"天诛"});
    const std::vector<uint8_t> d = build(in);

    check("size: header, 100 soundtrack blocks, 3 groups", (long)d.size(), (0x65 + 3) * 0x200);
    check("count", rd(d, 4), 2);
    check("second id in the header", rd(d, 0xC + 4), 7);
    check("record magic", rd(d, 0x200), 0x21371);
    check("record songs", rd(d, 0x200 + 8), 8);
    check("record total ms", rd(d, 0x200 + 0x15C), 36000);
    check("first group of CD one", rd(d, 0x200 + 0xC), 0);
    check("second group of CD one", rd(d, 0x200 + 0x10), 1);
    check("group of the second soundtrack", rd(d, 0x400 + 0xC), 2);
    check("group 1 magic", rd(d, 0x66 * 0x200), 0x31073);
    check("group 1 soundtrack", rd(d, 0x66 * 0x200 + 4), 0);
    check("group 1 place", rd(d, 0x66 * 0x200 + 8), 1);
    check("song 7's id (group 1, second)", rd(d, 0x66 * 0x200 + 0x14), 7);
    check("song 7's ms", rd(d, 0x66 * 0x200 + 0x2C), 8000);
    check("song 7's name", d[0x66 * 0x200 + 0x80], 's');
    check("group 2 soundtrack", rd(d, 0x67 * 0x200 + 4), 7);

    std::vector<Soundtrack> out;
    check("parse", parse(d, out), 1);
    check("soundtracks read", (long)out.size(), 2);
    if (out.size() == 2) {
        check("songs read", (long)out[0].songs.size(), 8);
        check("song 7 id", out[0].songs.size() == 8 ? out[0].songs[7].id : 0, 7);
        check("song 7 name", out[0].songs.size() == 8 && out[0].songs[7].name == u"song h", 1);
        check("long name cut to 31", (long)out[1].name.size(), 31);
        check("Chinese name", out[1].songs.size() == 1 && out[1].songs[0].name == u"天诛", 1);
        check("its id", out[1].songs.size() == 1 ? out[1].songs[0].id : 0, 0x70000);
    }
    check("a pair not cut in half", (long)fit_name(std::u16string(30, u'x') + u"\xD83C\xDFB5").size(), 30);
    std::vector<uint8_t> bad = d;
    bad[0x200] = 0;
    check("a record without its magic: none from there", parse(bad, out) && out.empty(), 1);
    printf("%s\n", g_failed ? "soundtrack test FAILED" : "soundtrack test passed");
    return g_failed ? 1 : 0;
}
