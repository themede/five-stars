// =============================================================================
//  VehicleFile.cpp - see VehicleFile.h.
// =============================================================================
#include "VehicleFile.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace pm {

// ---------------------------------------------------------------- writing ---
namespace {

// The shortest decimal that is this float.
std::string num(float v) {
    char b[32];
    for (int digits = 1; digits <= 9; ++digits) {
        std::snprintf(b, sizeof b, "%.*g", digits, (double)v);
        if (std::strtof(b, nullptr) == v) break;
    }
    // 1e+04 is a number to a machine; a person writes 10000.
    if (std::string(b).find('e') != std::string::npos && std::fabs(v) >= 1.0f && std::fabs(v) < 1.0e9f) {
        char c[32];
        std::snprintf(c, sizeof c, "%.0f", (double)v);
        if (std::strtof(c, nullptr) == v) return c;
    }
    return b;
}
std::string num(const Vec3& v) { return num(v.x) + " " + num(v.y) + " " + num(v.z); }

struct Out {
    std::string s;
    void line(const char* word, const std::string& rest = {}) { s += word; if (!rest.empty()) { s += ' '; s += rest; } s += '\n'; }
    void sub(const char* word, const std::string& rest = {}) { s += "    "; line(word, rest); }
};

} // namespace

std::string writeVehicleDef(const VehicleDef& d) {
    Out o;
    o.line("vehicle", "1");
    o.line("name", d.name);
    o.line("class", vehicleClassName(d.cls));
    o.line("frame", frameKindName(d.frame));
    if (!d.hasPowertrain || (d.diesel.litres <= 0.0f && d.motor.litres <= 0.0f)) o.line("powertrain", d.hasPowertrain ? powertrainName(d.powertrain) : "none");
    o.line("mass", num(d.mass));
    o.line("cg", num(d.cg));
    o.line("size", num(d.length) + " " + num(d.width) + " " + num(d.height));
    o.line("clearance", num(d.clearance));
    o.line("front", num(d.zFront));
    if (d.cargo != 0.0f) o.line("cargo", num(d.cargo));
    if (d.steerLock != VehicleDef().steerLock) o.line("steer_lock", num(d.steerLock));
    if (d.brakeDelay != 0.0f) o.line("brake_delay", num(d.brakeDelay));
    if (d.hasPowertrain && d.diesel.litres > 0.0f) {
        const DieselDrive& e = d.diesel;
        o.s += '\n';
        o.line("diesel", num(e.litres));
        o.sub("torque", num(e.torque) + " " + num(e.torqueFrom) + " " + num(e.torqueTo));
        o.sub("power", num(e.powerKW) + " " + num(e.ratedRpm));
        if (e.engineBrakeKW != 0.0f) o.sub("engine_brake", num(e.engineBrakeKW));
        o.sub("gears", std::to_string(e.gears) + " " + num(e.firstGear) + " " + num(e.topGear));
        o.sub("final", num(e.finalDrive));
        if (e.converter) o.sub("converter");
    }
    if (d.hasPowertrain && d.motor.litres > 0.0f) {
        const MotorDrive& m = d.motor;
        o.s += '\n';
        o.line("motor", num(m.litres));
        o.sub("cylinders", std::to_string(m.cylinders) + " " + engineLayoutName(m.layout));
        o.sub("torque", num(m.torque) + " " + num(m.torqueRpm));
        o.sub("power_at", num(m.powerRpm));
        o.sub("limiter", num(m.limiterRpm));
        o.sub("gears", std::to_string(m.gears) + " " + num(m.firstGear) + " " + num(m.topGear));
        o.sub("final", num(m.finalDrive));
        if (m.variatorRpm != 0.0f) o.sub("variator", num(m.variatorRpm) + " " + num(m.variatorTop));
    }
    if (d.singleTrack()) {
        const RideDef& r = d.ride;
        o.s += '\n';
        o.line("ride");
        o.sub("head", num(r.rake) + " " + num(r.trail));
        o.sub("drag", num(r.dragArea));
        o.sub("lean", num(r.leanMax));
        o.sub("grip", num(r.mu[0]) + " " + num(r.mu[1]));
        o.sub("camber", num(r.camber[0]) + " " + num(r.camber[1]));
        o.sub("brakes", num(r.brakes));
        if (!r.abs) o.sub("no_abs");
        o.sub("springs", num(r.hz[0]) + " " + num(r.hz[1]));
        o.sub("travel", num(r.travel[0]) + " " + num(r.travel[1]));
        o.sub("rider", num(r.rider));
        o.sub("hip", num(r.hip));
        o.sub("hand", num(r.grip));
        o.sub("foot", num(r.peg));
        o.sub("knee", num(r.knee));
    }
    for (const AxleDef& a : d.axles) {
        o.s += '\n';
        o.line("axle", num(a.z));
        if (a.single) o.sub("single");
        else o.sub("track", num(a.track));
        o.sub("tyre", num(a.tyreRadius) + " " + num(a.tyreWidth));
        if (a.dual) o.sub("dual");
        if (a.steered) o.sub("steer", num(a.steerShare));
        if (a.driven) o.sub("drive");
        o.sub("brake", num(a.brakeShare));
        if (a.handbrake) o.sub("handbrake");
        o.sub("load", num(a.load));
        o.sub("rated", num(a.ratedLoad));
        o.sub("spring", suspensionKindName(a.suspension));
        o.sub("wheel", num(a.wheelMass));
    }
    const PartDef plain;
    for (const PartDef& p : d.parts) {
        const PartJoint& j = p.joint;
        o.s += '\n';
        o.line("part", p.name);
        o.sub("kind", partKindName(p.kind));
        if (p.parent >= 0 && p.parent < (int)d.parts.size()) o.sub("on", d.parts[(size_t)p.parent].name);
        o.sub("at", num(p.center));
        o.sub("half", num(p.half));
        if (p.rot.x != 0.0f || p.rot.y != 0.0f || p.rot.z != 0.0f || p.rot.w != 1.0f)
            o.sub("turn", num(p.rot.x) + " " + num(p.rot.y) + " " + num(p.rot.z) + " " + num(p.rot.w));
        o.sub("kg", num(p.mass));
        o.sub("of", partMaterialName(p.material));
        if (p.strength != plain.strength) o.sub("strong", num(p.strength));
        if (p.side) o.sub("side", p.side < 0 ? "left" : "right");
        if (j.kind != HoldKind::Welded || j.strength != 0.0f) o.sub("held", std::string(holdKindName(j.kind)) + " " + num(j.strength));
        for (const Vec3& v : j.at) o.sub("point", num(v));
        if (j.axis.x != plain.joint.axis.x || j.axis.y != plain.joint.axis.y || j.axis.z != plain.joint.axis.z || j.open != 0.0f) o.sub("axis", num(j.axis));
        if (j.open != 0.0f) o.sub("open", num(j.open));
        for (const Vec3& v : j.latch) o.sub("latch", num(v));
        if (j.latchStrength != 0.0f) o.sub("latched", num(j.latchStrength));
    }
    return o.s;
}

// ---------------------------------------------------------------- reading ---
namespace {

struct Reader {
    std::vector<std::string> w;      // the line's words
    int line = 0;
    std::string err;

    bool fail(const std::string& what) { err = "line " + std::to_string(line) + ": " + what; return false; }
    bool words(size_t n, const char* what) {
        if (w.size() == n + 1) return true;
        return fail("\"" + w[0] + "\" takes " + what + ", " + std::to_string(w.size() - 1) + " given");
    }
    bool number(size_t i, float& v) {
        char* end = nullptr;
        v = std::strtof(w[i].c_str(), &end);
        if (end == w[i].c_str() || *end || !std::isfinite(v)) return fail("\"" + w[i] + "\" is not a number");
        return true;
    }
    bool one(float& v) { return words(1, "one number") && number(1, v); }
    bool three(Vec3& v) { return words(3, "three numbers") && number(1, v.x) && number(2, v.y) && number(3, v.z); }
    // A word out of an enum's names.
    template <class E> bool named(size_t i, const char* (*name)(E), E& out) {
        std::string all;
        for (int k = 0; k < (int)E::Count; ++k) {
            if (w[i] == name((E)k)) { out = (E)k; return true; }
            all += std::string(k ? " " : "") + name((E)k);
        }
        return fail("no \"" + w[i] + "\" here; one of: " + all);
    }
};

} // namespace

bool readVehicleDef(const std::string& text, VehicleDef& d, std::string& err) {
    d = VehicleDef();
    d.axles.clear();
    Reader r;
    std::istringstream in(text);
    std::string row;
    enum { Head, Diesel, Motor, Ride, Axle, Part } where = Head;
    bool begun = false;
    auto done = [&](bool ok) { err = r.err; return ok; };
    while (std::getline(in, row)) {
        ++r.line;
        const size_t hash = row.find('#');
        if (hash != std::string::npos) row.resize(hash);
        r.w.clear();
        std::istringstream ws(row);
        for (std::string t; ws >> t;) r.w.push_back(t);
        if (r.w.empty()) continue;
        const std::string& k = r.w[0];
        if (!begun) {
            if (k != "vehicle") return done(r.fail("a vehicle file starts with \"vehicle 1\""));
            if (r.w.size() != 2 || r.w[1] != "1") return done(r.fail("this reads version 1"));
            begun = true;
            continue;
        }
        bool ok = true;
        if (k == "diesel") {
            ok = r.one(d.diesel.litres);
            if (ok && d.diesel.litres <= 0.0f) ok = r.fail("a diesel of no litres");
            where = Diesel;
        } else if (k == "motor") {
            ok = r.one(d.motor.litres);
            if (ok && d.motor.litres <= 0.0f) ok = r.fail("an engine of no litres");
            where = Motor;
        } else if (k == "ride") {
            ok = r.words(0, "nothing");
            where = Ride;
        } else if (k == "axle") {
            AxleDef a;
            ok = r.one(a.z);
            d.axles.push_back(a);
            where = Axle;
        } else if (k == "part") {
            ok = r.words(1, "a name");
            if (ok && d.part(r.w[1].c_str()) >= 0) ok = r.fail("a second part called " + r.w[1]);
            if (ok) { PartDef p; p.name = r.w[1]; d.parts.push_back(p); }
            where = Part;
        } else if (where == Head) {
            if (k == "name") { ok = r.words(1, "one word"); if (ok) d.name = r.w[1]; }
            else if (k == "class") ok = r.words(1, "one word") && r.named(1, vehicleClassName, d.cls);
            else if (k == "frame") ok = r.words(1, "one word") && r.named(1, frameKindName, d.frame);
            else if (k == "powertrain") {
                ok = r.words(1, "one word");
                d.hasPowertrain = ok && r.w[1] != "none";
                if (d.hasPowertrain) ok = r.named(1, powertrainName, d.powertrain);
            }
            else if (k == "mass") ok = r.one(d.mass);
            else if (k == "cg") ok = r.three(d.cg);
            else if (k == "size") { Vec3 s; ok = r.three(s); d.length = s.x; d.width = s.y; d.height = s.z; }
            else if (k == "clearance") ok = r.one(d.clearance);
            else if (k == "front") ok = r.one(d.zFront);
            else if (k == "cargo") ok = r.one(d.cargo);
            else if (k == "steer_lock") ok = r.one(d.steerLock);
            else if (k == "brake_delay") ok = r.one(d.brakeDelay);
            else ok = r.fail("\"" + k + "\" says nothing about a vehicle");
        } else if (where == Diesel) {
            DieselDrive& e = d.diesel;
            if (k == "torque") { Vec3 v; ok = r.three(v); e.torque = v.x; e.torqueFrom = v.y; e.torqueTo = v.z; }
            else if (k == "power") ok = r.words(2, "kW and rpm") && r.number(1, e.powerKW) && r.number(2, e.ratedRpm);
            else if (k == "engine_brake") ok = r.one(e.engineBrakeKW);
            else if (k == "gears") {
                Vec3 v;
                ok = r.three(v);
                if (ok && (v.x < 1.0f || v.x > (float)kMaxGears || v.x != std::floor(v.x))) ok = r.fail("\"" + r.w[1] + "\" is not a number of gears, 1 to " + std::to_string(kMaxGears));
                if (ok) { e.gears = (int)v.x; e.firstGear = v.y; e.topGear = v.z; }
            }
            else if (k == "final") ok = r.one(e.finalDrive);
            else if (k == "converter") { ok = r.words(0, "nothing"); e.converter = true; }
            else ok = r.fail("\"" + k + "\" says nothing about a diesel");
        } else if (where == Motor) {
            MotorDrive& m = d.motor;
            if (k == "cylinders") {
                float n = 0.0f;
                ok = r.words(2, "how many and how they stand") && r.number(1, n) && r.named(2, engineLayoutName, m.layout);
                if (ok && (n < 1.0f || n > (float)kMaxCylinders || n != std::floor(n))) ok = r.fail("\"" + r.w[1] + "\" is not a number of cylinders");
                if (ok) m.cylinders = (int)n;
            }
            else if (k == "torque") ok = r.words(2, "Nm and rpm") && r.number(1, m.torque) && r.number(2, m.torqueRpm);
            else if (k == "power_at") ok = r.one(m.powerRpm);
            else if (k == "limiter") ok = r.one(m.limiterRpm);
            else if (k == "gears") {
                Vec3 v;
                ok = r.three(v);
                if (ok && (v.x < 1.0f || v.x > (float)kMaxGears || v.x != std::floor(v.x))) ok = r.fail("\"" + r.w[1] + "\" is not a number of gears, 1 to " + std::to_string(kMaxGears));
                if (ok) { m.gears = (int)v.x; m.firstGear = v.y; m.topGear = v.z; }
            }
            else if (k == "final") ok = r.one(m.finalDrive);
            else if (k == "variator") ok = r.words(2, "rpm and the lowest ratio") && r.number(1, m.variatorRpm) && r.number(2, m.variatorTop);
            else ok = r.fail("\"" + k + "\" says nothing about a motorcycle's engine");
        } else if (where == Ride) {
            RideDef& e = d.ride;
            auto both = [&](float& a, float& b) { return r.words(2, "the front's and the rear's") && r.number(1, a) && r.number(2, b); };
            if (k == "head") ok = r.words(2, "rake and trail") && r.number(1, e.rake) && r.number(2, e.trail);
            else if (k == "drag") ok = r.one(e.dragArea);
            else if (k == "lean") ok = r.one(e.leanMax);
            else if (k == "grip") ok = both(e.mu[0], e.mu[1]);
            else if (k == "camber") ok = both(e.camber[0], e.camber[1]);
            else if (k == "brakes") ok = r.one(e.brakes);
            else if (k == "no_abs") { ok = r.words(0, "nothing"); e.abs = false; }
            else if (k == "springs") ok = both(e.hz[0], e.hz[1]);
            else if (k == "travel") ok = both(e.travel[0], e.travel[1]);
            else if (k == "rider") ok = r.one(e.rider);
            else if (k == "hip") ok = r.three(e.hip);
            else if (k == "hand") ok = r.three(e.grip);
            else if (k == "foot") ok = r.three(e.peg);
            else if (k == "knee") ok = r.three(e.knee);
            else ok = r.fail("\"" + k + "\" says nothing about how it is ridden");
        } else if (where == Axle) {
            AxleDef& a = d.axles.back();
            if (k == "track") ok = r.one(a.track);
            else if (k == "tyre") ok = r.words(2, "a radius and a width") && r.number(1, a.tyreRadius) && r.number(2, a.tyreWidth);
            else if (k == "single") { ok = r.words(0, "nothing"); a.single = true; }
            else if (k == "dual") { ok = r.words(0, "nothing"); a.dual = true; }
            else if (k == "steer") { ok = r.one(a.steerShare); a.steered = true; }
            else if (k == "drive") { ok = r.words(0, "nothing"); a.driven = true; }
            else if (k == "brake") ok = r.one(a.brakeShare);
            else if (k == "handbrake") { ok = r.words(0, "nothing"); a.handbrake = true; }
            else if (k == "load") ok = r.one(a.load);
            else if (k == "rated") ok = r.one(a.ratedLoad);
            else if (k == "spring") ok = r.words(1, "one word") && r.named(1, suspensionKindName, a.suspension);
            else if (k == "wheel") ok = r.one(a.wheelMass);
            else ok = r.fail("\"" + k + "\" says nothing about an axle");
        } else {
            PartDef& p = d.parts.back();
            PartJoint& j = p.joint;
            if (k == "kind") ok = r.words(1, "one word") && r.named(1, partKindName, p.kind);
            else if (k == "on") {
                ok = r.words(1, "a part's name");
                if (ok) {
                    p.parent = d.part(r.w[1].c_str());
                    if (p.parent < 0) ok = r.fail("no part called " + r.w[1] + " above " + p.name);
                    else if (p.parent == (int)d.parts.size() - 1) ok = r.fail(p.name + " cannot be on itself");
                }
            }
            else if (k == "at") ok = r.three(p.center);
            else if (k == "half") ok = r.three(p.half);
            else if (k == "turn") ok = r.words(4, "four numbers") && r.number(1, p.rot.x) && r.number(2, p.rot.y) && r.number(3, p.rot.z) && r.number(4, p.rot.w);
            else if (k == "lean") { float a = 0.0f; ok = r.one(a); p.rot = Quat::rotX(a); }
            else if (k == "kg") ok = r.one(p.mass);
            else if (k == "of") ok = r.words(1, "one word") && r.named(1, partMaterialName, p.material);
            else if (k == "strong") ok = r.one(p.strength);
            else if (k == "side") {
                ok = r.words(1, "left or right");
                if (ok && r.w[1] != "left" && r.w[1] != "right") ok = r.fail("a side is left or right");
                p.side = r.w.size() > 1 && r.w[1] == "left" ? -1 : 1;
            }
            else if (k == "held") ok = r.words(2, "how and how many N") && r.named(1, holdKindName, j.kind) && r.number(2, j.strength);
            else if (k == "point") { Vec3 v; ok = r.three(v); j.at.push_back(v); }
            else if (k == "axis") ok = r.three(j.axis);
            else if (k == "open") ok = r.one(j.open);
            else if (k == "latch") { Vec3 v; ok = r.three(v); j.latch.push_back(v); }
            else if (k == "latched") ok = r.one(j.latchStrength);
            else ok = r.fail("\"" + k + "\" says nothing about a part");
        }
        if (!ok) return done(false);
    }
    if (!begun) { r.line = 1; return done(r.fail("a vehicle file starts with \"vehicle 1\"")); }
    return done(true);
}

bool saveVehicleFile(const std::string& path, const VehicleDef& d) {
    std::ofstream f(path, std::ios::binary);
    f << writeVehicleDef(d);
    return (bool)f;
}

bool loadVehicleFile(const std::string& path, VehicleDef& d, std::string& err) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { err = "no file " + path; return false; }
    std::ostringstream s;
    s << f.rdbuf();
    if (!readVehicleDef(s.str(), d, err)) { err = path + ", " + err; return false; }
    for (const std::string& b : checkVehicleDef(d)) err += (err.empty() ? "" : "\n") + b;
    return err.empty();
}

VehicleDef vehicleNamed(const std::string& name, std::string& err, const std::string& root) {
    err.clear();
    VehicleDef d, none;
    none.name = name;
    const std::string path = root + "/" + name + ".txt";
    std::error_code ec;
    if (std::filesystem::is_regular_file(path, ec)) {
        if (!loadVehicleFile(path, d, err)) return none;
        // Its folder of models and its save go by this name.
        if (d.name != name) { err = path + ": \"name " + d.name + "\" has to be the file's own, " + name; return none; }
        return d;
    }
    d = vehicleDef(name);
    if (d.axles.empty()) err = "no vehicle \"" + name + "\": no " + path + ", and the catalogue has none";
    return d;
}

std::vector<std::string> allVehicleNames(const std::string& root) {
    std::vector<std::string> n = vehicleNames(), files;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        if (it->path().extension() != ".txt") continue;
        const std::string s = it->path().stem().string();
        if (std::find(n.begin(), n.end(), s) == n.end()) files.push_back(s);
    }
    std::sort(files.begin(), files.end());
    n.insert(n.end(), files.begin(), files.end());
    return n;
}

} // namespace pm
