// The table of what is forbidden, and the sums over a charge sheet. See CityPoliceLaw.h.
#include "CityPoliceLaw.h"
#include "CityPolice.h"
#include <algorithm>
#include <cmath>

namespace pm {

const PoliceActInfo& policeAct(PoliceAct a) {
    //  key          name                          said                                         grade weight fine hours bail heard call  wheels
    static const PoliceActInfo all[kPoliceActs] = {
        { "jaywalk",  "crossing against the light",   "somebody walking against the light",       1, .10f,   25,  0.0f,    0,  0.0f, .00f, false, "The little red man is there for you too." },
        { "litter",   "littering",                    "somebody throwing rubbish about",          1, .10f,   40,  0.0f,    0,  0.0f, .00f, false, "There's a bin on every corner. Use one." },
        { "fare",     "riding without a fare",        "a fare dodger",                            1, .20f,  100,  0.5f,    0,  0.0f, .10f, false, "Two dollars and change. That's what it costs to be honest." },
        { "nuisance", "disorderly conduct",           "somebody making a nuisance of himself",    1, .25f,   75,  0.5f,    0, 12.0f, .15f, false, "Keep it down and keep it civil." },
        { "trespass", "trespass",                     "somebody where he has no business",        1, .30f,  120,  1.0f,    0,  0.0f, .30f, false, "That door says staff. You're not staff." },
        { "red",      "running a red light",          "a car going through a red light",          1, .20f,  150,  0.0f,    0,  0.0f, .00f, true,  "Red means stop. It has meant that for a hundred years." },
        { "speeding", "speeding",                     "a car going much too fast",                1, .25f,  180,  0.0f,    0,  0.0f, .05f, true,  "You know how fast you were going? I do." },
        { "wrongway", "driving on the wrong side",    "a car on the wrong side of the road",      1, .30f,  200,  0.0f,    0,  0.0f, .15f, true,  "The arrows on the road aren't decoration." },
        { "pavement", "driving on the pavement",      "somebody driving on the pavement",         2, .50f,  350,  2.0f,    0,  0.0f, .45f, true,  "People walk there. People with children." },
        { "bump",     "careless driving",             "a car that hit another",                   1, .25f,  150,  0.0f,    0, 25.0f, .20f, true,  "Leave a car's length. A whole one." },
        { "hitrun",   "hit and run",                  "somebody run over, and the car gone",      3, 1.0f,  900, 10.0f, 1200, 22.0f, .85f, true,  "" },
        { "brandish", "carrying a weapon openly",     "a man with a weapon in his hand",          2, .45f,  300,  3.0f,  300,  0.0f, .60f, false, "Put that away before somebody gets the wrong idea. Slowly." },
        { "shot",     "discharging a firearm",        "shots fired",                              3, .75f,  500,  6.0f,  800, 85.0f, .70f, false, "" },
        { "assault",  "assault",                      "somebody being beaten",                    2, .60f,  400,  5.0f,  500, 10.0f, .60f, false, "" },
        { "robbery",  "robbery",                      "a robbery",                                3, .90f,  700, 10.0f, 1000, 10.0f, .90f, false, "" },
        { "cartheft", "taking a car",                 "a car taken from its driver",              2, .70f,  600,  8.0f,  700,  8.0f, .80f, true,  "" },
        { "damage",   "damage to property",           "somebody breaking things up",              2, .40f,  250,  2.0f,    0, 20.0f, .35f, false, "Somebody has to pay for that. Guess who." },
        { "blast",    "causing an explosion",         "an explosion",                             4, 1.4f, 2500, 24.0f, 3500,240.0f, .95f, false, "" },
        { "murder",   "murder",                       "somebody dead on the pavement",            4, 1.5f, 3000, 24.0f, 4500,  8.0f, .95f, false, "" },
        { "hitcop",   "striking an officer",          "an officer being attacked",                3, 1.2f,  900, 12.0f, 1500, 10.0f, .60f, false, "" },
        { "killcop",  "the murder of an officer",     "an officer down",                          5, 2.5f, 5000, 24.0f, 8000, 60.0f, .95f, false, "" },
        { "resist",   "resisting arrest",             "a suspect who got loose",                  2, .50f,  350,  3.0f,  300,  0.0f, .00f, false, "" },
        { "flight",   "running from an officer",      "a suspect who took off",                   2, .30f,  200,  1.5f,    0,  0.0f, .00f, false, "When I say stop I mean you." },
        { "bribe",    "trying to bribe an officer",   "a man who thinks we're for sale",          2, .50f,  500,  4.0f,  400,  0.0f, .00f, false, "" } };
    return all[(size_t)std::min((int)a, kPoliceActs - 1)];
}
PoliceAct policeActByKey(const std::string& key) {
    for (int i = 0; i < kPoliceActs; ++i) if (key == policeAct((PoliceAct)i).key) return (PoliceAct)i;
    return PoliceAct::Count;
}

void PoliceFile::add(PoliceAct a, float severity) {
    for (PoliceCharge& c : charges) if (c.act == a) { ++c.times; c.worst = std::max(c.worst, severity); return; }
    charges.push_back({ a, 1, severity });
}
int PoliceFile::grade() const {
    int most = 0;
    float sum = 0.0f;
    for (const PoliceCharge& c : charges) {
        const PoliceActInfo& i = policeAct(c.act);
        most = std::max(most, i.grade);
        // The tenth broken window is not worth ten first ones.
        sum += i.weight * c.worst * std::sqrt((float)c.times);
    }
    const int bySum = sum > 4.2f ? 5 : sum > 2.9f ? 4 : sum > 1.7f ? 3 : sum > .75f ? 2 : charges.empty() ? 0 : 1;
    return std::min(5, std::max(most, std::min(bySum, most + 2)));
}
int PoliceFile::fine() const {
    float sum = 0.0f;
    for (const PoliceCharge& c : charges) sum += (float)policeAct(c.act).fine * (.6f + .4f * c.worst) * (1.0f + .5f * (float)std::min(c.times - 1, 6));
    // Somebody they know pays more. To the nearest five dollars, as the form has it.
    sum *= 1.0f + .15f * (float)std::min(arrests, 4);
    return (int)std::lround(sum / 5.0f) * 5;
}
int PoliceFile::bail() const {
    int most = 0, sum = 0;
    for (const PoliceCharge& c : charges) { const int b = policeAct(c.act).bail; most = std::max(most, b); sum += b; }
    const float all = (float)most + .35f * (float)(sum - most);
    return (int)std::lround(all * (1.0f + .2f * (float)std::min(arrests, 5)) / 25.0f) * 25;
}
float PoliceFile::hours() const {
    float most = 0.0f, sum = 0.0f;
    for (const PoliceCharge& c : charges) { const float h = policeAct(c.act).hours; most = std::max(most, h); sum += h; }
    return clampf(most + .3f * (sum - most), charges.empty() ? 0.0f : 1.0f, 36.0f);
}
bool PoliceFile::worse(PoliceAct a) const {
    for (const PoliceCharge& c : charges) if (policeAct(c.act).grade >= policeAct(a).grade) return false;
    return true;
}
std::string PoliceFile::words(int most) const {
    std::vector<PoliceCharge> all = charges;
    std::stable_sort(all.begin(), all.end(), [](const PoliceCharge& a, const PoliceCharge& b) { return policeAct(a.act).weight > policeAct(b.act).weight; });
    if (all.empty()) return "nothing";
    const int n = std::min(most, (int)all.size());
    std::string s;
    for (int i = 0; i < n; ++i) {
        if (i) s += i + 1 == n && n == (int)all.size() ? " and " : ", ";
        s += policeAct(all[(size_t)i].act).name;
        if (all[(size_t)i].times > 2) s += " many times over"; else if (all[(size_t)i].times == 2) s += " twice";
    }
    if (n < (int)all.size()) s += " and more besides";
    return s;
}

void PoliceLook::learn(const PoliceLook& o) {
    if (!o.any()) return;
    // The newer word on a coat counts, unless it came from far off and this one did not.
    if (o.coat > -2 && (coat == -2 || o.sure + .25f > sure)) coat = o.coat;
    if (o.car) { car = true; paint = o.paint; if (o.plate) plate = o.plate; }
    face = face || o.face;
    sure = std::max(sure * .9f, o.sure);
}
std::string policeDescribe(const PoliceLook& l) {
    std::string s = l.coat > -2 && l.sure > .15f ? std::string("a man in ") + policeCoat(l.coat) : l.face ? "a man, seen from close by" : l.car ? "" : "a man, nothing more";
    if (l.car) s += (s.empty() ? "a " : ", in a ") + std::string(policePaint(l.paint)) + " car";
    return s;
}
const char* policePaint(int i) {
    static const char* const name[8] = { "white", "black", "silver", "red", "dark blue", "green", "yellow", "brown" };
    return name[(size_t)(i & 7)];
}
const char* policeCoat(int o) {
    // As Soldier::drawPedestrian tints them.
    static const char* const name[12] = { "a red jacket", "a blue jacket", "a mustard jacket", "a green jacket", "a dark violet jacket", "a sand-coloured jacket",
                                          "a maroon jacket", "a navy jacket", "a teal jacket", "an olive jacket", "an orange jacket", "a grey jacket" };
    return o < 0 || o > 11 ? "ordinary street clothes" : name[o];
}

} // namespace pm
