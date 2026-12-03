// =============================================================================
//  json_parse.cpp - the glTF JSON reader, against the cases it used to eat.
//
//  The importer used to accept Infinity, "01", leftover tokens after a value,
//  and to decode a surrogate pair as two broken halves. Those all look like a
//  valid document until a mesh name or a 3 GB buffer view is the thing that
//  comes out wrong.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\json_parse.cpp
//        src\render\Json.cpp /Fobuild\tobj\ /Fe:build\json_parse.exe
// =============================================================================
#include "../src/render/Json.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what) {
    if (!ok) { std::printf("  FAIL  %s\n", what); ++g_fail; }
    else       std::printf("  ok    %s\n", what);
}

static Json mustParse(const char* text, const char* what) {
    Json j = Json::parse(text, std::strlen(text));
    check(!j.isNull() || std::strcmp(text, "null") == 0, what);
    return j;
}

int main() {
    std::printf("json parse\n");

    // ---------------------------------------------------------- everyday ----
    {
        Json j = mustParse("{\"n\": 42, \"ok\": true, \"s\": \"hi\"}", "object parses");
        check(j["n"].asInt(-1) == 42, "asInt reads 42");
        check(j["ok"].asBool() == true, "asBool reads true");
        check(j["s"].asString() == "hi", "asString reads hi");
        check(j["missing"].isNull(), "missing key is Null");
        check(j.size() == 3, "object size");
    }
    {
        Json j = mustParse("[1, 2, 3]", "array parses");
        check(j.size() == 3 && j[1].asInt() == 2, "array index");
        check(j[9].isNull(), "out of range is Null");
    }
    check(Json::parse("null", 4).isNull(), "bare null");
    check(Json::parse("true", 4).asBool() == true, "bare true");

    // ------------------------------------------------- leftover tokens ------
    check(Json::parse("{\"a\":1} extra", 13).isNull(), "trailing junk is rejected");
    check(!Json::parse("{\"a\":1}   \n", 11).isNull(), "trailing whitespace is fine");
    {
        const char padded[] = {'{', '}', '\0', '\0'};
        check(!Json::parse(padded, 4).isNull(), "NUL padding after a value is fine");
    }
    check(Json::parse("truefoo", 7).isNull(), "truefoo is not true");
    check(Json::parse("nullish", 7).isNull(), "nullish is not null");

    // ------------------------------------------------- number grammar -------
    check(Json::parse("01", 2).isNull(), "leading zero is rejected");
    check(Json::parse("+1", 2).isNull(), "leading plus is rejected");
    check(Json::parse("1.", 2).isNull(), "trailing dot is rejected");
    check(Json::parse(".5", 2).isNull(), "leading dot is rejected");
    check(Json::parse("1e", 2).isNull(), "bare exponent is rejected");
    check(Json::parse("Infinity", 8).isNull(), "Infinity is rejected");
    check(Json::parse("NaN", 3).isNull(), "NaN is rejected");
    {
        Json j = mustParse("-0.5e+2", "scientific number");
        check(j.asDouble() == -50.0, " -0.5e+2 is -50");
    }
    {
        Json j = mustParse("3000000000", "3e9 fits asSize");
        check(j.asInt() != 3000000000, "asInt wraps a 3 GB length");
        check(j.asInt64() == 3000000000LL, "asInt64 keeps 3e9");
        check(j.asSize() == (size_t)3000000000ULL, "asSize keeps 3e9");
    }
    check(Json::parse("-1", 2).asSize(99) == 99, "asSize rejects a negative");

    // ------------------------------------------------- unicode --------------
    {
        Json j = mustParse("\"\\u0041\"", "BMP escape");
        check(j.asString() == "A", "\\u0041 is A");
    }
    {
        // U+1F600 grinning face: UTF-16 D83D DE00, UTF-8 F0 9F 98 80
        Json j = mustParse("\"\\uD83D\\uDE00\"", "surrogate pair");
        const std::string s = j.asString();
        check(s.size() == 4 &&
              (unsigned char)s[0] == 0xF0 &&
              (unsigned char)s[1] == 0x9F &&
              (unsigned char)s[2] == 0x98 &&
              (unsigned char)s[3] == 0x80,
              "surrogate pair becomes one UTF-8 character");
    }
    check(Json::parse("\"\\uD800\"", 8).isNull(), "lone high surrogate is rejected");
    check(Json::parse("\"\\uDE00\"", 8).isNull(), "lone low surrogate is rejected");
    {
        Json j = mustParse("{\"name\":\"caf\\u00e9\"}", "latin-1 escape");
        check(j["name"].asString() == "caf\xC3\xA9", "\\u00e9 is UTF-8 e-acute");
    }

    // ------------------------------------------------- BOM ------------------
    {
        const char bom[] = "\xEF\xBB\xBF{\"ok\":true}";
        Json j = Json::parse(bom, sizeof(bom) - 1);
        check(j["ok"].asBool() == true, "UTF-8 BOM is skipped");
    }

    // ------------------------------------------------- depth ----------------
    {
        std::string deep;
        for (int i = 0; i < 70; ++i) deep.push_back('[');
        for (int i = 0; i < 70; ++i) deep.push_back(']');
        check(Json::parse(deep.c_str(), deep.size()).isNull(), "nesting past 64 is rejected");
    }

    // ------------------------------------------------- base64 ---------------
    {
        std::vector<unsigned char> decoded;
        check(base64Decode("SGVsbG8=", 8, decoded) &&
              decoded.size() == 5 && decoded[0] == 'H' && decoded[4] == 'o',
              "base64 still decodes");
        check(!base64Decode("!!!!", 4, decoded), "base64 still rejects junk");
    }

    std::printf("\n%s (%d failure%s)\n", g_fail ? "FAILED" : "PASSED",
                g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
