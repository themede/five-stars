// param.cpp - see param.h.
#include "param.h"

static std::vector<Param> g_params;
static std::vector<std::pair<std::string, float>> g_set;

static Param& declare(const char* key, float def, float lo, float hi, const char* label, bool integer) {
    for (Param& p : g_params) if (p.key == key) return p;
    Param p; p.key = key; p.label = label ? label : key; p.def = def; p.lo = lo; p.hi = hi; p.integer = integer; p.value = def;
    for (auto& s : g_set) if (s.first == key) { p.value = clampf(s.second, lo, hi); p.set = true; }
    if (integer) p.value = std::floor(p.value + .5f);
    g_params.push_back(p); return g_params.back();
}
float param(const char* key, float def, float lo, float hi, const char* label) { return declare(key, def, lo, hi, label, false).value; }
int iparam(const char* key, int def, int lo, int hi, const char* label) { return (int)declare(key, (float)def, (float)lo, (float)hi, label, true).value; }

std::vector<std::string> setParams(const std::string& a) {
    std::vector<std::string> bad; size_t p = 0;
    while ((p = a.find("-set ", p)) != std::string::npos) {
        if (p > 0 && a[p-1] != ' ') { p += 5; continue; }
        p += 5; size_t e = a.find(' ', p); std::string kv = a.substr(p, e == std::string::npos ? std::string::npos : e - p);
        size_t eq = kv.find('='); char* end = nullptr;
        if (eq == std::string::npos || eq == 0) { bad.push_back(kv); continue; }
        std::string v = kv.substr(eq + 1); float f = strtof(v.c_str(), &end);
        if (v.empty() || !end || *end) { bad.push_back(kv); continue; }
        std::string k = kv.substr(0, eq); bool found = false;
        for (auto& s : g_set) if (s.first == k) { s.second = f; found = true; }
        if (!found) g_set.push_back({k, f});
    }
    return bad;
}
std::vector<std::string> unusedParams() {
    std::vector<std::string> out;
    for (auto& s : g_set) { bool used = false; for (Param& p : g_params) if (p.key == s.first) used = true; if (!used) out.push_back(s.first); }
    return out;
}
const std::vector<Param>& params() { return g_params; }
void resetParams() { g_params.clear(); g_set.clear(); }
