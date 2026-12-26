// The calendar of the decorations: when a set goes up, how it comes down, what the trees
// look like, who stands for office. Pure functions of the day; no state, no geometry.
#include "NySeasons.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
uint32_t mixed(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return h;
}
float unitOf(uint32_t a, uint32_t b) { return (float)(mixed(a, b) >> 8) / 16777216.0f; }
// A curve through points of the year, straight between them, round over New Year.
struct Knot { int day; float v; };
template <size_t N> float through(const Knot (&k)[N], float day) {
    for (size_t i = 0; i < N; ++i) {
        const Knot& a = k[i], &b = k[(i + 1) % N];
        const float to = (float)b.day + (i + 1 == N ? 365.0f : 0.0f), at = day < (float)a.day && i + 1 == N ? day + 365.0f : day;
        if (at >= (float)a.day && at <= to) return lerpf(a.v, b.v, (at - (float)a.day) / std::max(to - (float)a.day, 1.0f));
    }
    return k[0].v;
}
}

const SeasonInfo& seasonInfo(SeasonSet s) {
    static const SeasonInfo all[kSeasonSets] = {
        { "The holidays",       "Lights across every other street, a tree as tall as a house and a rink under it.", 326,   4, 11, 8 },
        { "Snow",               "Heaped along the kerbs, dug through at the doors.",                                318,  92,  0, 0 },
        { "New Year's Eve",     "At midnight a ball of light comes down the mast over the square.",                 363,   0,  0, 1 },
        { "The lunar new year", "Red lanterns over the east side, and a dragon with twenty legs.",                   30,  48,  4, 5 },
        { "Blossom",            "Two weeks of pink over the pavements, then pink pavements.",                        88, 138, 16, 14 },
        { "The week of colours","Six colours on every lamp post, and a march with music.",                          163, 178,  4, 3 },
        { "The hot months",     "Hydrants, parasols, pools on the roofs.",                                          152, 250, 10, 12 },
        { "Founding Day",       "Bunting on the stoops and tables down the pavement.",                              178, 185,  4, 3 },
        { "The leaves",         "They turn, they fall, somebody rakes them.",                                       272, 334, 16, 12 },
        { "Pumpkin nights",     "Faces on the steps, webs on the railings, something large on a wall.",             286, 304,  7, 3 },
        { "Turkey week",        "Corn on the doors, a queue for pies.",                                             308, 330,  5, 2 },
        { "The election",       "Two faces on every fence. One of them wins.",                                      276, 309, 12, 6 },
        { "The pennant",        "The Lanterns have won it. Nobody has slept.",                                      298, 312,  1, 6 } };
    return all[(int)s];
}

int seasonYearDay(int day) { return ((day % 365) + 365) % 365; }
int seasonYear(int day) { return (day - seasonYearDay(day)) / 365; }
// They have won it in the first year, so that everybody sees it once; later it is luck.
bool seasonTitleYear(int year) { return year == 0 || unitOf(0x7E4Bu, (uint32_t)year) < .4f; }

namespace {
// How far a day is into the set: `in` days since it began, `after` days since its last.
void daysOf(const SeasonInfo& i, int y, int& in, int& after) {
    const int len = (i.last - i.first + 365) % 365;
    in = (y - i.first + 365) % 365;
    after = in - len;
    if (in > len + i.fall + 1) in = -1;
}
}

float seasonShare(SeasonSet s, int day) {
    const SeasonInfo& i = seasonInfo(s);
    if (s == SeasonSet::Title && !seasonTitleYear(seasonYear(day))) return 0.0f;
    int in, after;
    daysOf(i, seasonYearDay(day), in, after);
    if (in < 0) return 0.0f;
    if (after > 0) return i.fall ? saturate(1.0f - (float)after / (float)(i.fall + 1)) : 0.0f;
    return i.rise ? saturate((float)(in + 1) / (float)i.rise) : 1.0f;
}
bool seasonUp(SeasonSet s, uint32_t seed, int day) {
    // Whoever is early to put it up is not early to take it down.
    const int y = seasonYearDay(day);
    int in, after;
    daysOf(seasonInfo(s), y, in, after);
    const float share = seasonShare(s, day);
    return share > 0.0f && unitOf(seed, after > 0 ? 71u : 70u) < share;
}

int seasonPaint(uint32_t tree) { return (int)(mixed(tree, 6) % 5u); }
SeasonCrown seasonCrown(int day, uint32_t tree) {
    // Every tree keeps its own time by a week either way.
    float y = (float)seasonYearDay(day) + 9.0f * (unitOf(tree, 5) - .5f);
    y = y < 0 ? y + 365.0f : y >= 365.0f ? y - 365.0f : y;
    static const Knot leaf[] = { { 0, 0 }, { 98, 0 }, { 112, .45f }, { 128, 1 }, { 292, 1 }, { 312, .75f }, { 326, .25f }, { 334, 0 } };
    static const Knot turned[] = { { 0, 0 }, { 262, 0 }, { 292, 1 }, { 340, 1 } };
    // Leaf by leaf it takes longer: half are gold when the first come down, the last are paper.
    static const Knot leafwise[] = { { 0, 0 }, { 258, 0 }, { 276, .16f }, { 292, .40f }, { 312, .66f }, { 334, .98f }, { 345, .98f }, { 364, 0 } };
    static const Knot young[] = { { 0, 1 }, { 112, 1 }, { 150, 0 } };
    SeasonCrown c;
    c.full = saturate(through(leaf, y));
    const float gold = saturate(through(turned, y)), fresh = y < 150.0f ? saturate(through(young, y)) : 0.0f;
    static const Vec3 paint[5] = { { 2.1f, 1.05f, .22f }, { 2.3f, .62f, .16f }, { 1.9f, .34f, .16f }, { 1.6f, 1.15f, .35f }, { 1.35f, .62f, .30f } };
    c.green = lerp(Vec3(1, 1, 1), Vec3(1.25f, 1.30f, .80f), fresh);
    c.tint = lerp(c.green, paint[seasonPaint(tree)], gold);
    c.turned = saturate(through(leafwise, y));
    return c;
}

float seasonChill(int day) {
    static const Knot k[] = { { 15, -20.5f }, { 45, -19.0f }, { 75, -14.0f }, { 105, -8.0f }, { 135, -2.5f },  { 166, 3.5f },
                              { 200, 7.0f },  { 228, 6.0f },  { 258, 1.5f },  { 288, -5.0f }, { 319, -11.5f }, { 349, -18.0f } };
    // A few warm and a few cold days in every week, the same ones each time.
    const float w = unitOf((uint32_t)(day + 100000) / 3u, 21) - .5f;
    return through(k, (float)seasonYearDay(day)) + 7.0f * w;
}
float seasonSnowWish(int day) {
    static const Knot k[] = { { 0, .30f }, { 25, .42f }, { 50, .36f }, { 74, .14f }, { 92, 0 }, { 318, 0 }, { 335, .12f }, { 355, .28f } };
    return saturate(through(k, (float)seasonYearDay(day)));
}

const SeasonCandidate& seasonCandidate(int year, int which) {
    static const SeasonCandidate all[6] = {
        { "ODALYS FENN",      "FENN",     "TRAINS AT NIGHT",     { .05f, .17f, .40f }, { .70f, .66f, .52f } },
        { "BARNABY KESSEL",   "KESSEL",   "A BENCH FOR ALL",     { .50f, .07f, .05f }, { .70f, .69f, .64f } },
        { "RUTH OKONJO-LANE", "LANE",     "FIX THE PIPES",       { .04f, .28f, .20f }, { .72f, .62f, .16f } },
        { "TAVISH MORROW",    "MORROW",   "MORROW IS SOONER",    { .55f, .25f, .03f }, { .08f, .08f, .12f } },
        { "INES CALLOWHILL",  "CALLOWHILL", "LOWER THE KERBS",   { .30f, .10f, .34f }, { .70f, .66f, .60f } },
        { "GUS PELTIER",      "PELTIER",  "GUS LISTENS",         { .05f, .30f, .38f }, { .70f, .55f, .10f } } };
    return all[(size_t)(((year % 3) + 3) % 3 * 2 + (which & 1))];
}

} // namespace pm
