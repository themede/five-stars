// Advertising on the roofs: hoardings with a picture, and letters on open frames.
// Every firm here is invented. All of the lettering is geometry.
#include "NyRoofsItems.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyroof {
using namespace nymesh;

namespace {
enum class Art : int { Bottle = 0, Cup, Sun, Wing, Hat, Tyre, Loaf, Bolt };
struct Ad { const char* name; const char* line; Art art; Vec3 ground, ink, accent; };
const Ad kAds[] = {
    { "ORVELLO", "THE BIG COLD COLA", Art::Bottle, { .46f, .03f, .03f }, { .74f, .70f, .60f }, { .10f, .035f, .02f } },
    { "TARNBY AIR", "TWICE DAILY WEST", Art::Wing, { .05f, .20f, .42f }, { .74f, .74f, .72f }, { .72f, .30f, .04f } },
    { "MIRZEK GIN", "DRY AS THE AVENUE", Art::Bottle, { .03f, .16f, .10f }, { .72f, .62f, .34f }, { .52f, .62f, .56f } },
    { "DOLLOWAY", "HATS FOR ALL HEADS", Art::Hat, { .62f, .54f, .38f }, { .07f, .045f, .035f }, { .30f, .055f, .04f } },
    { "KUPPEL PAINTS", "COVERS EVERYTHING", Art::Sun, { .68f, .68f, .64f }, { .05f, .10f, .34f }, { .70f, .20f, .02f } },
    { "FENWORTH", "COFFEE WORTH WAKING", Art::Cup, { .16f, .07f, .03f }, { .74f, .62f, .40f }, { .66f, .62f, .54f } },
    { "OSTRADA", "THE HOUR IS YOURS", Art::Bolt, { .025f, .025f, .035f }, { .70f, .58f, .28f }, { .60f, .60f, .60f } },
    { "WELTRIN RADIO", "HEAR THE WHOLE TOWN", Art::Bolt, { .64f, .40f, .04f }, { .045f, .04f, .05f }, { .50f, .04f, .03f } },
    { "GRINDELL", "BREAD SINCE DAWN", Art::Loaf, { .10f, .22f, .38f }, { .74f, .68f, .50f }, { .60f, .34f, .12f } },
    { "HOBSCOTT", "OATS THAT STAY", Art::Sun, { .54f, .18f, .04f }, { .74f, .70f, .58f }, { .72f, .48f, .06f } },
    { "ZEFFRO", "TIRES THAT HOLD", Art::Tyre, { .70f, .54f, .05f }, { .04f, .04f, .045f }, { .06f, .06f, .065f } },
    { "BLUMEK SOAP", "WHITE MEANS WHITE", Art::Sun, { .04f, .32f, .36f }, { .76f, .76f, .74f }, { .70f, .70f, .68f } } };
constexpr int kAdCount = (int)(sizeof(kAds) / sizeof(kAds[0]));

// Flat shapes for the pictures, all given in units of `s` about a point of the panel.
struct Canvas {
    SimpleMeshData& m;
    const Frame& f;
    float x, y, z, s;
    // A convex outline, as pairs seen by the reader (x to the right).
    void fan(const std::vector<Vec3>& q, const Vec3& col, float lift) const {
        for (size_t i = 1; i + 1 < q.size(); ++i) {
            auto p = [&](const Vec3& v) { return f.at(x - v.x * s, y + v.y * s, z + lift); };
            tri(m, f.n, p(q[0]), p(q[i]), p(q[i + 1]), col);
        }
    }
    void bar(float x0, float y0, float x1, float y1, const Vec3& col, float lift) const {
        fan({ Vec3(x0, y0, 0), Vec3(x1, y0, 0), Vec3(x1, y1, 0), Vec3(x0, y1, 0) }, col, lift);
    }
    void oval(float cx, float cy, float rx, float ry, const Vec3& col, float lift, int n = 14, float from = 0.0f, float to = TWO_PI) const {
        std::vector<Vec3> q;
        const bool whole = to - from > TWO_PI - .01f;
        for (int i = 0; i < n + (whole ? 0 : 1); ++i) {
            const float a = from + (to - from) * (float)i / (float)n;
            q.push_back(Vec3(cx + std::cos(a) * rx, cy + std::sin(a) * ry, 0));
        }
        fan(q, col, lift);
    }
};

void paint(const Canvas& c, const Ad& ad) {
    const Vec3 &a = ad.accent, &k = ad.ink;
    switch (ad.art) {
    case Art::Bottle:
        c.oval(0, 0, .95f, .95f, k * .85f, .010f, 18);
        c.bar(-.27f, -.80f, .27f, .22f, a, .022f);
        c.fan({ Vec3(-.27f, .22f, 0), Vec3(.27f, .22f, 0), Vec3(.10f, .55f, 0), Vec3(-.10f, .55f, 0) }, a, .022f);
        c.bar(-.10f, .55f, .10f, .85f, a, .022f);
        c.bar(-.13f, .82f, .13f, .93f, ad.ground, .034f);
        c.bar(-.27f, -.50f, .27f, -.02f, ad.ground, .034f);
        c.bar(-.17f, -.72f, -.12f, .20f, k, .046f);
        break;
    case Art::Cup:
        c.oval(0, -.62f, .95f, .16f, a * .7f, .010f);
        c.oval(.52f, -.10f, .30f, .28f, a, .018f);
        c.oval(.52f, -.10f, .18f, .16f, ad.ground, .028f, 10);
        c.fan({ Vec3(-.40f, -.60f, 0), Vec3(.40f, -.60f, 0), Vec3(.58f, .22f, 0), Vec3(-.58f, .22f, 0) }, a, .038f);
        c.oval(0, .22f, .58f, .11f, k * .45f, .050f);
        for (int i = -1; i <= 1; ++i)
            c.fan({ Vec3(.26f * (float)i, .42f, 0), Vec3(.26f * (float)i + .07f, .42f, 0), Vec3(.26f * (float)i + .20f, .92f, 0), Vec3(.26f * (float)i + .15f, .92f, 0) }, k, .020f);
        break;
    case Art::Sun:
        for (int i = 0; i < 12; ++i) {
            const float t = TWO_PI * (float)i / 12.0f, w = .11f;
            c.fan({ Vec3(std::cos(t - w) * .58f, std::sin(t - w) * .58f, 0), Vec3(std::cos(t + w) * .58f, std::sin(t + w) * .58f, 0), Vec3(std::cos(t) * .98f, std::sin(t) * .98f, 0) }, a, .012f);
        }
        c.oval(0, 0, .50f, .50f, a, .012f);
        c.oval(0, 0, .36f, .36f, k, .024f, 12);
        break;
    case Art::Wing:
        c.oval(.05f, 0, .95f, .16f, k, .024f);
        c.fan({ Vec3(-.10f, .02f, 0), Vec3(.28f, .02f, 0), Vec3(-.38f, .72f, 0), Vec3(-.55f, .72f, 0) }, k * .85f, .012f);
        c.fan({ Vec3(-.10f, -.05f, 0), Vec3(.28f, -.05f, 0), Vec3(-.30f, -.62f, 0), Vec3(-.46f, -.62f, 0) }, k * .85f, .036f);
        c.fan({ Vec3(-.88f, .05f, 0), Vec3(-.58f, .08f, 0), Vec3(-.86f, .46f, 0), Vec3(-1.0f, .46f, 0) }, a, .036f);
        c.bar(-.95f, -.86f, .80f, -.78f, a, .012f);
        break;
    case Art::Hat:
        c.oval(0, -.30f, .98f, .22f, k, .012f);
        c.fan({ Vec3(-.52f, -.26f, 0), Vec3(.52f, -.26f, 0), Vec3(.42f, .52f, 0), Vec3(.12f, .42f, 0), Vec3(-.12f, .42f, 0), Vec3(-.42f, .52f, 0) }, k, .024f);
        c.bar(-.51f, -.22f, .51f, .02f, a, .036f);
        break;
    case Art::Tyre:
        c.oval(0, 0, .95f, .95f, a, .012f, 20);
        c.oval(0, 0, .56f, .56f, ad.ground * 1.05f, .024f, 16);
        c.oval(0, 0, .46f, .46f, Vec3(.40f, .41f, .42f), .036f, 14);
        for (int i = 0; i < 5; ++i) {
            const float t = TWO_PI * (float)i / 5.0f;
            c.oval(std::cos(t) * .28f, std::sin(t) * .28f, .09f, .09f, a, .048f, 6);
        }
        break;
    case Art::Loaf:
        c.oval(0, -.05f, .92f, .56f, a, .012f, 16);
        c.bar(-.92f, -.60f, .92f, -.10f, a, .020f);
        for (int i = -2; i <= 2; ++i)
            c.fan({ Vec3(.32f * (float)i - .12f, -.02f, 0), Vec3(.32f * (float)i - .04f, -.02f, 0), Vec3(.32f * (float)i + .13f, .34f, 0), Vec3(.32f * (float)i + .05f, .34f, 0) }, k, .034f);
        break;
    default:                                                    // a dial with hands, or a dial with a needle
        c.oval(0, 0, .95f, .95f, k, .012f, 20);
        c.oval(0, 0, .82f, .82f, ad.ground, .024f, 20);
        for (int i = 0; i < 12; ++i) {
            const float t = TWO_PI * (float)i / 12.0f, u = std::cos(t), v = std::sin(t), w = .035f;
            c.fan({ Vec3(u * .62f - v * w, v * .62f + u * w, 0), Vec3(u * .62f + v * w, v * .62f - u * w, 0), Vec3(u * .76f + v * w, v * .76f - u * w, 0), Vec3(u * .76f - v * w, v * .76f + u * w, 0) }, k, .036f);
        }
        c.fan({ Vec3(-.05f, -.10f, 0), Vec3(.05f, -.10f, 0), Vec3(.02f, .60f, 0), Vec3(-.02f, .60f, 0) }, a, .048f);
        c.fan({ Vec3(-.06f, .06f, 0), Vec3(.02f, -.08f, 0), Vec3(.42f, .22f, 0), Vec3(.40f, .26f, 0) }, a, .060f);
        break;
    }
}
} // namespace

const char* brand(int ad) { return kAds[ad % kAdCount].name; }
const char* brandLine(int ad) { return kAds[ad % kAdCount].line; }
int brandCount() { return kAdCount; }

// The legs, the braces behind them and the beams under the panel: both kinds.
static void frameLegs(Pen& p, const Frame& f, float w, float legs, float high) {
    SimpleMeshData& m = p.metal();
    const int n = std::max(2, (int)std::lround(2.0f * w / 4.0f) + 1);
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(-w + .25f, w - .25f, (float)i / (float)(n - 1));
        crate(m, f, x, .5f * (legs + high), -.16f, .07f, .5f * (legs + high), .07f, kIron, Cheeks | Back);
        beam(m, f.at(x, .03f, -1.55f), f.at(x, legs + high * .75f, -.22f), .045f, kIron);
        crate(m, f, x, .04f, -.86f, .09f, .04f, .82f, kIron, Top | Left | Right);
    }
    for (int i = 0; i + 1 < n; i += 2) {                       // a cross in every other bay
        const float a = lerpf(-w + .25f, w - .25f, (float)i / (float)(n - 1)), b = lerpf(-w + .25f, w - .25f, (float)(i + 1) / (float)(n - 1));
        cloth(m, f.at(a, .1f, -.16f), f.at(b, legs, -.16f), Vec3(0, .07f, 0), kIron);
        cloth(m, f.at(b, .1f, -.17f), f.at(a, legs, -.17f), Vec3(0, .07f, 0), kIron);
    }
}

void billboard(Pen& p, const Frame& f, float w, float legs, float high, int which) {
    const Ad& ad = kAds[which % kAdCount];
    SimpleMeshData& m = p.metal();
    frameLegs(p, f, w, legs, high);
    const float yc = legs + .5f * high;
    crate(m, f, 0, yc, -.05f, w, .5f * high, .04f, Vec3(.12f, .12f, .12f), All);
    const float t = .10f;                                       // the moulding round it
    for (float s : { -1.0f, 1.0f }) {
        crate(m, f, 0, yc + s * (.5f * high - t), .04f, w, t, .06f, kPale * .6f, Front | Top | Bottom);
        crate(m, f, s * (w - t), yc, .04f, t, .5f * high - 2 * t, .055f, kPale * .6f, Front | Left | Right);
    }
    const float iw = w - 2 * t, ih = .5f * high - 2 * t;
    sheet(m, f, 0, yc, .0f, iw, ih, ad.ground);
    // Picture at one end, the name over the line beside it.
    const float s = std::min(ih * .92f, iw * .36f), side = (which & 1) ? 1.0f : -1.0f;
    paint(Canvas{ m, f, side * (iw - s * 1.12f), yc, .008f, s }, ad);
    const float room = 2.0f * iw - s * 2.35f, cx = -side * (iw - .5f * room - .04f);
    const float hName = lettersFit(ad.name, room * .94f, ih * 1.05f), hLine = lettersFit(ad.line, room * .92f, ih * .42f);
    const float gap = ih * .22f, all = hName + gap + hLine;
    letters(m, f, cx, yc + .5f * all - hName, .02f, hName, ad.name, ad.ink, Letters::Flat, .17f);
    letters(m, f, cx, yc - .5f * all, .02f, hLine, ad.line, ad.ink * .92f, Letters::Flat, .15f);
    sheet(m, f, cx, yc - .5f * all + hLine + .5f * gap, .018f, .45f * room, std::max(.02f, ih * .018f), lerp(ad.accent, ad.ink, .4f));
    // The bill posters' walk, and lamps on arms that light the panel from below.
    crate(m, f, 0, legs - .12f, .52f, w, .025f, .36f, kIron, All);
    cloth(m, f.at(-w, legs + .75f, .86f), f.at(w, legs + .75f, .86f), Vec3(0, -.04f, 0), kIron);
    const int posts = std::max(3, (int)(w / 1.8f));
    for (int i = 0; i < posts; ++i) {
        const float x = lerpf(-w + .04f, w - .04f, (float)i / (float)(posts - 1));
        cloth(m, f.at(x - .02f, legs + .75f, .86f), f.at(x + .02f, legs + .75f, .86f), Vec3(0, -.86f, 0), kIron);
        cloth(m, f.at(x, legs - .14f, .80f), f.at(x, legs - .14f, -.1f), Vec3(0, -.05f, 0), kIron);
    }
    const int lamps = std::max(2, (int)(w / 2.2f));
    for (int i = 0; i < lamps; ++i) {
        const float x = lerpf(-w, w, ((float)i + .5f) / (float)lamps);
        cloth(m, f.at(x, legs - .08f, .80f), f.at(x, legs + .10f, 1.25f), Vec3(0, .04f, 0), kIron);
        crate(m, f, x, legs + .12f, 1.22f, .24f, .05f, .12f, kIron, Hung);
        facing(p.p.glow, kUp - f.n * .5f, f.at(x - .20f, legs + .185f, 1.32f), f.at(x + .20f, legs + .185f, 1.32f), f.at(x + .20f, legs + .185f, 1.10f), f.at(x - .20f, legs + .185f, 1.10f), Vec3(1.0f, .90f, .72f));
    }
    ladder(m, f.at(w - .7f, 0, -.32f), f.at(w - .7f, legs + .1f, -.32f), -f.n, kIron);
    p.solid(f, 0, legs + .5f * high, -.05f, w, .5f * high, .10f);
}

void letterSign(Pen& p, const Frame& f, float w, float legs, Dice& g, int which) {
    const Ad& ad = kAds[which % kAdCount];
    SimpleMeshData& m = p.metal();
    const float h = lettersFit(ad.name, 2.0f * w - .3f, 2.6f);
    frameLegs(p, f, w, legs, h);
    for (float y : { .10f, .5f, .9f }) crate(m, f, 0, legs + h * y, -.06f, w, .035f, .035f, kIron, Front | Back | Top | Bottom);
    // Tin letters by day; the tubes on their faces do the work at night.
    static const Vec3 day[4] = { { .50f, .05f, .04f }, { .66f, .64f, .58f }, { .62f, .40f, .05f }, { .10f, .26f, .20f } };
    static const Vec3 night[4] = { { 1.0f, .12f, .06f }, { .75f, .85f, 1.0f }, { 1.0f, .55f, .10f }, { .20f, 1.0f, .55f } };
    const int c = g.n(4);
    letters(m, f, 0, legs, .02f, h, ad.name, day[c], Letters::Both, .19f);
    letters(p.p.glow, f, 0, legs, .05f, h, ad.name, night[c], Letters::Flat, .055f);
    p.solid(f, 0, legs + .5f * h, -.08f, w, .5f * h, .10f);
}

} // namespace nyroof
} // namespace pm
