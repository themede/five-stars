#include "Json.h"
#include <cstdlib>
#include <cstring>

namespace pm {

const Json Json::s_null;

const Json& Json::operator[](const char* key) const {
    if (m_type != Type::Object) return s_null;
    auto it = m_object.find(key);
    return (it == m_object.end()) ? s_null : it->second;
}

const Json& Json::operator[](size_t index) const {
    if (m_type != Type::Array || index >= m_array.size()) return s_null;
    return m_array[index];
}

size_t Json::size() const {
    if (m_type == Type::Array)  return m_array.size();
    if (m_type == Type::Object) return m_object.size();
    return 0;
}

bool Json::has(const char* key) const {
    return m_type == Type::Object && m_object.find(key) != m_object.end();
}

double Json::asDouble(double def) const { return m_type == Type::Number ? m_number : def; }
int    Json::asInt(int def) const { return m_type == Type::Number ? (int)m_number : def; }
int64_t Json::asInt64(int64_t def) const {
    if (m_type != Type::Number) return def;
    if (m_number >= (double)INT64_MAX) return INT64_MAX;
    if (m_number <= (double)INT64_MIN) return INT64_MIN;
    return (int64_t)m_number;
}
size_t Json::asSize(size_t def) const {
    if (m_type != Type::Number || m_number < 0.0) return def;
    if (m_number >= (double)SIZE_MAX) return SIZE_MAX;
    return (size_t)m_number;
}
bool   Json::asBool(bool def) const { return m_type == Type::Bool ? m_bool : def; }

std::string Json::asString(const std::string& def) const {
    return m_type == Type::String ? m_string : def;
}

// ---------------------------------------------------------------------------
struct JsonParser {
    const char* p;
    const char* end;
    bool ok = true;

    void skip() {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p;
    }
    bool eat(char c) { skip(); if (p < end && *p == c) { ++p; return true; } return false; }
    static bool identChar(char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9') || c == '_';
    }
    bool literal(const char* s) {
        size_t n = strlen(s);
        if ((size_t)(end - p) < n || strncmp(p, s, n) != 0) return false;
        if (p + n < end && identChar(p[n])) return false;
        p += n;
        return true;
    }
    static bool hexNibble(char h, unsigned& code) {
        code <<= 4;
        if (h >= '0' && h <= '9') { code |= (unsigned)(h - '0'); return true; }
        if (h >= 'a' && h <= 'f') { code |= (unsigned)(h - 'a' + 10); return true; }
        if (h >= 'A' && h <= 'F') { code |= (unsigned)(h - 'A' + 10); return true; }
        return false;
    }
    bool parseHex4(unsigned& code) {
        if ((size_t)(end - p) < 4) return false;
        code = 0;
        for (int i = 0; i < 4; ++i) if (!hexNibble(p[i], code)) return false;
        p += 4;
        return true;
    }
    static void appendUtf8(std::string& out, unsigned code) {
        if (code < 0x80) out.push_back((char)code);
        else if (code < 0x800) {
            out.push_back((char)(0xC0 | (code >> 6)));
            out.push_back((char)(0x80 | (code & 0x3F)));
        } else if (code < 0x10000) {
            out.push_back((char)(0xE0 | (code >> 12)));
            out.push_back((char)(0x80 | ((code >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (code & 0x3F)));
        } else {
            out.push_back((char)(0xF0 | (code >> 18)));
            out.push_back((char)(0x80 | ((code >> 12) & 0x3F)));
            out.push_back((char)(0x80 | ((code >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (code & 0x3F)));
        }
    }

    // JSON strings carry the usual escapes. \u is decoded to UTF-8 because a
    // glTF written by an exporter can put any name in there, and mangling it
    // would only show up much later as a mesh that cannot be found by name.
    std::string parseString() {
        std::string out;
        if (!eat('"')) { ok = false; return out; }
        while (p < end) {
            char c = *p++;
            if (c == '"') return out;
            if (c != '\\') { out.push_back(c); continue; }
            if (p >= end) break;
            char e = *p++;
            switch (e) {
                case 'n': out.push_back('\n'); break;
                case 't': out.push_back('\t'); break;
                case 'r': out.push_back('\r'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case '/': out.push_back('/');  break;
                case '"': out.push_back('"');  break;
                case '\\': out.push_back('\\'); break;
                case 'u': {
                    unsigned code = 0;
                    if (!parseHex4(code)) { ok = false; return out; }
                    // A high surrogate must be followed by a low one: that pair
                    // is one character, and writing either half as UTF-8 would
                    // produce a name no later lookup can match.
                    if (code >= 0xD800 && code <= 0xDBFF) {
                        if (p + 2 <= end && p[0] == '\\' && p[1] == 'u') {
                            p += 2;
                            unsigned low = 0;
                            if (!parseHex4(low) || low < 0xDC00 || low > 0xDFFF) {
                                ok = false; return out;
                            }
                            code = 0x10000u + ((code - 0xD800u) << 10) + (low - 0xDC00u);
                        } else {
                            ok = false; return out;
                        }
                    } else if (code >= 0xDC00 && code <= 0xDFFF) {
                        ok = false; return out;
                    }
                    appendUtf8(out, code);
                    break;
                }
                default: ok = false; return out;
            }
        }
        ok = false;
        return out;
    }

    Json parseValue(int depth) {
        Json v;
        // A guard against a file that nests forever: the parser recurses, and a
        // hostile or broken document should not take the stack with it.
        if (depth > 64) { ok = false; return v; }
        skip();
        if (p >= end) { ok = false; return v; }

        if (*p == '{') {
            ++p;
            v.m_type = Json::Type::Object;
            skip();
            if (eat('}')) return v;
            while (ok) {
                skip();
                std::string key = parseString();
                if (!ok) break;
                if (!eat(':')) { ok = false; break; }
                v.m_object[key] = parseValue(depth + 1);
                if (eat(',')) continue;
                if (eat('}')) return v;
                ok = false;
            }
            return v;
        }
        if (*p == '[') {
            ++p;
            v.m_type = Json::Type::Array;
            skip();
            if (eat(']')) return v;
            while (ok) {
                v.m_array.push_back(parseValue(depth + 1));
                if (eat(',')) continue;
                if (eat(']')) return v;
                ok = false;
            }
            return v;
        }
        if (*p == '"') {
            v.m_type = Json::Type::String;
            v.m_string = parseString();
            return v;
        }
        if (literal("true"))  { v.m_type = Json::Type::Bool; v.m_bool = true;  return v; }
        if (literal("false")) { v.m_type = Json::Type::Bool; v.m_bool = false; return v; }
        if (literal("null"))  { v.m_type = Json::Type::Null; return v; }

        return parseNumber();
    }

    // JSON numbers, not C numbers. strtod would accept 01, +1, Infinity and
    // leave a trailing 'e' on "1e" - all of which have to be a failed parse
    // rather than a silently wrong accessor count.
    Json parseNumber() {
        Json v;
        const char* start = p;
        if (p < end && *p == '-') ++p;
        if (p >= end || *p < '0' || *p > '9') { ok = false; return v; }
        if (*p == '0') {
            ++p;
            if (p < end && *p >= '0' && *p <= '9') { ok = false; return v; }
        } else {
            while (p < end && *p >= '0' && *p <= '9') ++p;
        }
        if (p < end && *p == '.') {
            ++p;
            if (p >= end || *p < '0' || *p > '9') { ok = false; return v; }
            while (p < end && *p >= '0' && *p <= '9') ++p;
        }
        if (p < end && (*p == 'e' || *p == 'E')) {
            ++p;
            if (p < end && (*p == '+' || *p == '-')) ++p;
            if (p >= end || *p < '0' || *p > '9') { ok = false; return v; }
            while (p < end && *p >= '0' && *p <= '9') ++p;
        }
        char* stop = nullptr;
        const double d = strtod(start, &stop);
        if (stop != p) { ok = false; return v; }
        v.m_type = Json::Type::Number;
        v.m_number = d;
        return v;
    }
};

Json Json::parse(const char* text, size_t length) {
    if (!text) return Json();
    // Some exporters write a UTF-8 BOM. It is not JSON, but refusing the file
    // for three bytes the author never typed is worse than skipping them.
    if (length >= 3 &&
        (unsigned char)text[0] == 0xEF &&
        (unsigned char)text[1] == 0xBB &&
        (unsigned char)text[2] == 0xBF) {
        text += 3;
        length -= 3;
    }
    JsonParser ps{ text, text + length };
    Json v = ps.parseValue(0);
    if (!ps.ok) return Json();
    ps.skip();
    // .glb JSON chunks are padded with spaces (and a few writers use NULs).
    // Those are not leftover tokens. Anything else is.
    while (ps.p < ps.end && *ps.p == '\0') ++ps.p;
    if (ps.p != ps.end) return Json();
    return v;
}

// ---------------------------------------------------------------------------
bool base64Decode(const char* text, size_t length, std::vector<unsigned char>& out) {
    auto value = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };

    out.clear();
    out.reserve(length * 3 / 4 + 3);

    int bits = 0, acc = 0;
    for (size_t i = 0; i < length; ++i) {
        const char c = text[i];
        if (c == '=' ) break;
        if (c == '\n' || c == '\r' || c == ' ' || c == '\t') continue;
        const int v = value(c);
        if (v < 0) { out.clear(); return false; }
        acc = (acc << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back((unsigned char)((acc >> bits) & 0xFF));
        }
    }
    return true;
}

} // namespace pm
