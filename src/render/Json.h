// =============================================================================
//  Json.h - a small JSON reader, enough for glTF and nothing more.
//
//  glTF 2.0 is JSON with a binary blob beside it, so a parser is unavoidable.
//  This one is deliberately minimal: it reads, it does not write, it keeps
//  numbers as double and it does not try to be fast. What it does do is fail
//  safely - every accessor returns a default rather than throwing, so a
//  malformed file produces an empty model instead of a crash.
//
//  Two things a naive reader silently mangles, and this one must not:
//    * \uXXXX\uYYYY surrogate pairs become one UTF-8 code point. Exporters put
//      them in mesh names; decoding each half on its own produces a name the
//      rest of the engine can never look up.
//    * Leftover tokens after the value fail the parse. strtod also accepts
//      Infinity / leading zeros, which JSON does not, so numbers are checked
//      against the grammar rather than handed to the C library first.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <map>

namespace pm {

class Json {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Json() = default;

    // Returns a Null value if the text does not parse.
    static Json parse(const char* text, size_t length);
    static Json parse(const std::string& text) { return parse(text.c_str(), text.size()); }

    Type type() const { return m_type; }
    bool isNull()   const { return m_type == Type::Null; }
    bool isArray()  const { return m_type == Type::Array; }
    bool isObject() const { return m_type == Type::Object; }

    // Object lookup. Missing keys give a Null value, so chains like
    // j["a"]["b"]["c"].asInt(0) are safe on any document.
    const Json& operator[](const char* key) const;
    // Array lookup, equally forgiving.
    const Json& operator[](size_t index) const;

    size_t size() const;                  // array or object entry count
    bool   has(const char* key) const;

    double      asDouble(double def = 0.0) const;
    float       asFloat(float def = 0.0f) const { return (float)asDouble(def); }
    int         asInt(int def = 0) const;
    // Buffer views and accessors are sizes, not 32-bit ints: a 3 GB BIN chunk
    // must not wrap through asInt before it is stored.
    int64_t     asInt64(int64_t def = 0) const;
    size_t      asSize(size_t def = 0) const;
    bool        asBool(bool def = false) const;
    std::string asString(const std::string& def = std::string()) const;

    const std::vector<Json>& items() const { return m_array; }

private:
    Type m_type = Type::Null;
    double m_number = 0.0;
    bool m_bool = false;
    std::string m_string;
    std::vector<Json> m_array;
    std::map<std::string, Json> m_object;

    friend struct JsonParser;
    static const Json s_null;
};

// Decodes a base64 payload, which is how a single file .gltf carries its
// buffers. Returns false on any character outside the alphabet.
bool base64Decode(const char* text, size_t length, std::vector<unsigned char>& out);

} // namespace pm
