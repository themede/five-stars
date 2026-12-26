#include "Save.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>

namespace pm {
namespace {

bool isKey(const char* line, const char* key) {
    const size_t n = std::strlen(key);
    return std::strncmp(line, key, n) == 0 && (line[n] == ' ' || line[n] == '\t' || line[n] == '\0');
}

const char* afterKey(const char* line, const char* key) {
    const char* p = line + std::strlen(key);
    while (*p == ' ' || *p == '\t') ++p;
    return p;
}

bool parseFloats(const char* p, float* out, int n) {
    for (int i = 0; i < n; ++i) {
        char* end = nullptr;
        out[i] = std::strtof(p, &end);
        if (end == p) return false;
        p = end;
    }
    return true;
}

bool parseInts(const char* p, int* out, int n) {
    for (int i = 0; i < n; ++i) {
        char* end = nullptr;
        const long v = std::strtol(p, &end, 10);
        if (end == p) return false;
        out[i] = (int)v;
        p = end;
    }
    return true;
}

} // namespace

const char* defaultSaveName() { return "person.sav"; }

bool saveWorld(const char* path, const WorldSave& s, std::string& error) {
    error.clear();
    if (!path || !path[0]) { error = "no path"; return false; }
    FILE* f = nullptr;
    if (fopen_s(&f, path, "wb") != 0 || !f) {
        error = std::string("cannot write ") + path;
        return false;
    }
    bool wrote =
        std::fprintf(f, "person-save %d\n", WorldSave::kVersion) >= 0 &&
        std::fprintf(f, "feet %.6f %.6f %.6f\n", s.feet.x, s.feet.y, s.feet.z) >= 0 &&
        std::fprintf(f, "yaw %.6f\n", s.yaw) >= 0 &&
        std::fprintf(f, "clock %.6f\n", s.clockHours) >= 0 &&
        std::fprintf(f, "weather %d\n", s.weather) >= 0 &&
        std::fprintf(f, "wind %.6f\n", s.windDirDeg) >= 0 &&
        std::fprintf(f, "car %d %.6f %.6f %.6f %.6f\n",
                     s.carKind, s.carPos.x, s.carPos.y, s.carPos.z, s.carYaw) >= 0 &&
        std::fprintf(f, "driving %d\n", s.driving ? 1 : 0) >= 0 &&
        std::fprintf(f, "gun %d %d %d\n", s.weapon, s.mag, s.reserve) >= 0 &&
        std::fprintf(f, "health %.3f\n", s.health) >= 0 &&
        std::fprintf(f, "woman %d\n", s.woman ? 1 : 0) >= 0 &&
        std::fprintf(f, "times %d\n", s.timesSquare ? 1 : 0) >= 0 &&
        std::fprintf(f, "newyork %d\n", s.newYork ? 1 : 0) >= 0;
    for (int i = 0; i < 2; ++i)
        if (s.tan[i][0] >= 0.0f)
            wrote = wrote && std::fprintf(f, "tan %d %.4f %.4f %.4f %.4f %.4f\n", i, s.tan[i][0], s.tan[i][1], s.tan[i][2], s.tan[i][3], s.tan[i][4]) >= 0;
    for (int i = 0; i < 2; ++i) if (!s.body[i].empty()) wrote = wrote && std::fprintf(f, "body%d %s\n", i, s.body[i].c_str()) >= 0;
    for (const std::string& p : s.parts) wrote = wrote && std::fprintf(f, "parts %s\n", p.c_str()) >= 0;
    for (const std::string& w : s.wear) wrote = wrote && std::fprintf(f, "wear %s\n", w.c_str()) >= 0;
    wrote = wrote && std::fflush(f) == 0 && std::ferror(f) == 0;
    const int closed = std::fclose(f);
    if (!wrote || closed != 0) {
        std::remove(path);
        error = std::string("cannot write ") + path;
        return false;
    }
    return true;
}

bool loadWorld(const char* path, WorldSave& out, std::string& error) {
    error.clear();
    if (!path || !path[0]) { error = "no path"; return false; }
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) {
        error = std::string("cannot read ") + path;
        return false;
    }

    WorldSave s;
    bool sawMagic = false, sawFeet = false, sawYaw = false;
    char line[256];
    while (std::fgets(line, (int)sizeof(line), f)) {
        // Strip CR/LF so a Windows file and a Unix file parse the same.
        char* end = line + std::strlen(line);
        while (end > line && (end[-1] == '\n' || end[-1] == '\r')) *--end = 0;
        if (line[0] == 0 || line[0] == '#') continue;

        if (isKey(line, "person-save")) {
            int ver = 0;
            if (!parseInts(afterKey(line, "person-save"), &ver, 1)) {
                error = "bad magic line";
                std::fclose(f);
                return false;
            }
            if (ver > WorldSave::kVersion) {
                error = "save is newer than this build";
                std::fclose(f);
                return false;
            }
            if (ver < 1) {
                error = "save version is garbage";
                std::fclose(f);
                return false;
            }
            sawMagic = true;
            continue;
        }
        if (isKey(line, "feet")) {
            float v[3];
            if (!parseFloats(afterKey(line, "feet"), v, 3)) {
                error = "bad feet";
                std::fclose(f);
                return false;
            }
            s.feet = Vec3(v[0], v[1], v[2]);
            sawFeet = true;
            continue;
        }
        if (isKey(line, "yaw")) {
            if (!parseFloats(afterKey(line, "yaw"), &s.yaw, 1)) {
                error = "bad yaw";
                std::fclose(f);
                return false;
            }
            sawYaw = true;
            continue;
        }
        if (isKey(line, "clock")) {
            parseFloats(afterKey(line, "clock"), &s.clockHours, 1);
            continue;
        }
        if (isKey(line, "weather")) {
            parseInts(afterKey(line, "weather"), &s.weather, 1);
            continue;
        }
        if (isKey(line, "wind")) {
            parseFloats(afterKey(line, "wind"), &s.windDirDeg, 1);
            continue;
        }
        if (isKey(line, "car")) {
            const char* p = afterKey(line, "car");
            if (parseInts(p, &s.carKind, 1)) {
                while (*p && *p != ' ' && *p != '\t') ++p;
                float v[4];
                if (parseFloats(p, v, 4)) {
                    s.carPos = Vec3(v[0], v[1], v[2]);
                    s.carYaw = v[3];
                }
            }
            continue;
        }
        if (isKey(line, "driving")) {
            int d = 0;
            parseInts(afterKey(line, "driving"), &d, 1);
            s.driving = d != 0;
            continue;
        }
        if (isKey(line, "gun")) {
            int g[3] = { s.weapon, s.mag, s.reserve };
            parseInts(afterKey(line, "gun"), g, 3);
            s.weapon = g[0]; s.mag = g[1]; s.reserve = g[2];
            continue;
        }
        if (isKey(line, "health")) {
            parseFloats(afterKey(line, "health"), &s.health, 1);
            continue;
        }
        if (isKey(line, "woman")) {
            int w = 0;
            s.woman = parseInts(afterKey(line, "woman"), &w, 1) && w == 1;
            continue;
        }
        if (isKey(line, "times")) {
            int t = 0;
            s.timesSquare = parseInts(afterKey(line, "times"), &t, 1) && t == 1;
            continue;
        }
        if (isKey(line, "newyork")) {
            int t = 0;
            s.newYork = parseInts(afterKey(line, "newyork"), &t, 1) && t == 1;
            continue;
        }
        if (isKey(line, "tan")) {
            float v[6];
            if (parseFloats(afterKey(line, "tan"), v, 6) && (v[0] == 0.0f || v[0] == 1.0f))
                for (int i = 0; i < 5; ++i) s.tan[(int)v[0]][i] = v[i + 1] >= 0.0f && v[i + 1] <= 1.0f ? v[i + 1] : -1.0f;
            continue;
        }
        if (isKey(line, "body0")) { s.body[0] = afterKey(line, "body0"); continue; }
        if (isKey(line, "body1")) { s.body[1] = afterKey(line, "body1"); continue; }
        if (isKey(line, "parts")) {
            if (s.parts.size() < 256) s.parts.push_back(afterKey(line, "parts"));
            continue;
        }
        if (isKey(line, "wear")) {
            if (s.wear.size() < 64) s.wear.push_back(afterKey(line, "wear"));
            continue;
        }
        // Unknown key: ignore. That is how a v2 file still loads in v1.
    }
    const bool readFailed = std::ferror(f) != 0;
    std::fclose(f);
    if (readFailed) {
        error = std::string("cannot read ") + path;
        return false;
    }

    if (!sawMagic) { error = "not a person save"; return false; }
    if (!sawFeet)  { error = "save has no feet"; return false; }
    if (!sawYaw)   { error = "save has no yaw"; return false; }
    if (!std::isfinite(s.feet.x) || !std::isfinite(s.feet.y) || !std::isfinite(s.feet.z) ||
        !std::isfinite(s.yaw) || !std::isfinite(s.clockHours) || !std::isfinite(s.health)) {
        error = "save has a non-number";
        return false;
    }
    s.clockHours = s.clockHours - 24.0f * std::floor(s.clockHours / 24.0f);
    s.health = clampf(s.health, 0.0f, 200.0f);
    s.weapon = (s.weapon < 0) ? 0 : (s.weapon > 6 ? 6 : s.weapon);
    s.mag = s.mag < 0 ? 0 : s.mag;
    s.reserve = s.reserve < 0 ? 0 : s.reserve;
    out = s;
    return true;
}

} // namespace pm
