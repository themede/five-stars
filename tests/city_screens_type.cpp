// The letters: a specimen sheet of every face and script, and a few facts about setting text.
//   city_screens_type.exe <folder>      writes type.bmp there
#include "../src/render/CityScreensPaint.h"
#include <cstdio>
#include <string>
using namespace pm;
using namespace pm::cityscreen;

static void bmp(const Canvas& c, const std::string& file) {
    FILE* o = nullptr;
    if (fopen_s(&o, file.c_str(), "wb") || !o) return;
    const int W = c.wide(), H = c.high(), line = (W * 3 + 3) & ~3;
    const uint32_t bytes = (uint32_t)(line * H),
        head[13] = { 54 + bytes, 0, 54, 40, (uint32_t)W, (uint32_t)H, 1u | (24u << 16), 0, bytes, 0, 0, 0, 0 };
    std::fwrite("BM", 1, 2, o); std::fwrite(head, 4, 13, o);
    std::vector<uint8_t> r((size_t)line);
    for (int y = H - 1; y >= 0; --y) {
        for (int x = 0; x < W; ++x) for (int i = 0; i < 3; ++i) r[(size_t)(x * 3 + i)] = c.pixels()[((size_t)y * (size_t)W + (size_t)x) * 4
            + (size_t)(2 - i)];
        std::fwrite(r.data(), 1, r.size(), o);
    }
    std::fclose(o);
}

int main(int argc, char** argv) {
    int n = 0, bad = 0;
    auto check = [&](bool ok, const char* what, double got) { ++n; bad += !ok; std::printf("  %s  %s (%g)\n", ok ? "ok  " : "FAIL", what, got); };
    const signtype::Face& g = signtype::face(Look::Grotesk);
    const std::string where = argc > 1 ? argv[1] : ".";
    Canvas c(1200, 1500);
    c.fill(hex(0xF2EDE0));
    float y = .055f;
    const char* const words[(int)Look::Count] = { "Hamburgefonstiv 0123456789 & QRSWXYZ", "Hamburgefonstiv 0123456789 & QRSWXYZ",
        "Hamburgefonstiv 0123456789 & QRSWXYZ", "Hamburgefonstiv 0123456789 & QRSWXYZ, a longer one",
        "Hamburgefonstiv 0123456 & QR", "Hamburgefonstiv 0123456789 & QRSWXYZ", "Hamburgefonstiv 0123456789 & QRSWXYZ", "Hamburgefonstiv 0123456789 & QRSWXYZ", "HOTEL GRAMERCY BAKERY ESPRESSO 1928", "HOTEL GRAMERCY BAKERY ESPRESSO 1928",
        "Marguerite's Fine Chocolates & Pralines", "Quality Radio Service, Est. 1931" };
    for (int i = 0; i < (int)Look::Count; ++i, y += .056f) c.text(words[i], .02f, y, .036f, (Look)i, hex(0x1A1512), At::Left);
    const char* const lands[] = {
        u8"\u00C9picerie Beno\u00EEt \u00B7 Cr\u00E8me Br\u00FBl\u00E9e \u00B7 Pr\u00EAt-\u00E0-porter \u00B7 Gar\u00E7on \u00B7 B\u00E4ckerei M\u00FCller \u00B7 Stra\u00DFe", u8"Piekarnia Wr\u00F3bel \u00B7 Zak\u0142ad Szewski \u00B7 \u0141\u00F3d\u017A \u00B7 Mu\u017Cykanci \u00B7 \u015Awie\u017Ce p\u0105czki \u00B7 Cukr\u00E1\u0159 \u017Di\u017Eka",
        u8"Panader\u00EDa Ni\u00F1o \u00B7 \u00A1Abierto! \u00BFQu\u00E9 tal? \u00B7 P\u00E3o de A\u00E7\u00FAcar \u00B7 \u0130stanbul Kasab\u0131 \u00B7 \u015Eeker \u00B7 Gulasch\u00E9terem F\u0151 \u00FA", u8"\u0410\u0411\u0412\u0413\u0414\u0415\u0416\u0417\u0418\u0419\u041A\u041B\u041C\u041D\u041E\u041F\u0420\u0421\u0422\u0423\u0424\u0425\u0426\u0427\u0428\u0429\u042A\u042B\u042C\u042D\u042E\u042F \u0406\u0407\u0404",
        u8"\u0430\u0431\u0432\u0433\u0434\u0435\u0436\u0437\u0438\u0439\u043A\u043B\u043C\u043D\u043E\u043F\u0440\u0441\u0442\u0443\u0444\u0445\u0446\u0447\u0448\u0449\u044A\u044B\u044C\u044D\u044E\u044F \u0454\u0456\u0457 \u041A\u043D\u0438\u0433\u0438", u8"\u0391\u0392\u0393\u0394\u0395\u0396\u0397\u0398\u0399\u039A\u039B\u039C\u039D\u039E\u039F\u03A0\u03A1\u03A3\u03A4\u03A5\u03A6\u03A7\u03A8\u03A9",
        u8"\uAE40\uBC25 \uC2DD\uB2F9 \uCEE4\uD53C \uC11C\uC6B8 \uC57D\uAD6D \uBE75\uC9D1 \uAF43\uC9D1 \uB178\uB798\uBC29 \uB5A1\uBCF6\uC774 \uAD00\uAD11", u8"\u5927\u4E2D\u5C71\u65E5\u6708\u5929\u5E73\u5B89\u91D1\u7389\u738B\u6728\u672C\u6797\u6C34\u706B\u5C0F\u4E0A\u751F\u725B",
        u8"\u8089\u7C73\u8336\u82B1\u5E97\u5305\u9152\u6771\u897F\u5317\u9580\u5149\u660E\u7F8E\u65E9\u7530\u540C",
            "AVATAR TYPE WAVE LTD. PAY YOU TO, \"QUOTE\" $3.50 100% #7 (a) + = ? ! 24/7 *" };
    for (const char* s : lands) { c.text(s, .02f, y, .034f, Look::Grotesk, hex(0x203040), At::Left); y += .056f;
        check(signtype::knows(s), "every letter is drawn", signtype::letters(s)); }
    bmp(c, where + "/type.bmp");

    check(signtype::measure("AV", g, 1) < signtype::measure("AH", g, 1), "A and V stand closer than A and H", signtype::measure("AV", g, 1));
    check(std::fabs(signtype::measure("HOTEL", g, 2) - 2 * signtype::measure("HOTEL", g, 1)) < 1e-3f, "width grows with height",
        signtype::measure("HOTEL", g, 1));
    check(signtype::fit("SOMETHING LONG", g, 1.0f, 5) < .2f, "fits into a width", signtype::fit("SOMETHING LONG", g, 1.0f, 5));
    check(signtype::upper(u8"\u00E9\u0142\u0444\u017C") == u8"\u00C9\u0141\u0424\u017B", "capitals of four alphabets", 0);
    // Strokes stay inside the capital's height.
    float lo = 1, hi = 0;
    std::vector<signtype::Quad> q;
    signtype::outline(signtype::compose("HEOSTZ", g, 1), g, 1, q);
    for (const auto& k : q) for (const auto& p : k.p) { lo = std::min(lo, p.y); hi = std::max(hi, p.y); }
    check(lo > -.04f && hi < 1.04f, "capitals keep between their two lines", hi - lo);
    std::printf("%d checks, %d failed\n", n, bad);
    return bad ? 1 : 0;
}
