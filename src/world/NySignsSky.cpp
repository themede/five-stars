// NySignsSky.cpp - letters on a roof's edge, banners on lamp posts.
#include "NySignsHang.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using S = NySkin;

const char* roofName(Dice& g, bool works) {
    static const char* const rooms[18] = { "HOTEL ASTERIA", "HOTEL MARLOW", "THE GRANVILLE", "HOTEL CASPIAN", "THE BELVOIR", "HOTEL SEVEN PINES", "THE ADAIR", "HOTEL MONTSERRAT", "THE WHITCOMB", "RADIO HOUSE", "HOTEL OSPREY", "THE KENSETT", "THE TILLMAN ARMS", "HOTEL PALOMA", "CITY LIFE & TRUST", "THE EXAMINER", "HOTEL LUCERNE", "ORVELLO" };
    static const char* const trade[16] = { "KESTREL PIANOS", "DOLLOWAY SOAP", "GRINDELL COFFEE", "VOLT & SONS", "HOBSCOTT PAINT", "PELICAN STORAGE", "LINDQVIST ELEVATORS", "ACORN BISCUITS", "KUPPEL BEARINGS", "NORTH STAR ICE", "FARRAGUT ROPE", "MOTHER BELL FLOUR", "IRONBOUND MOVERS", "BLUMEK MATTRESS", "GOTTLIEB BUTTONS", "TERMINAL WAREHOUSE" };
    return works ? trade[g.n(16)] : rooms[g.n(18)];
}

void roofLetters(const Inks& k, const Wall& w, const std::string& s, float half, float high, float legs, Look look, const Vec3& col) {
    Letters l;
    l.look = look; l.high = high; l.room = 2 * half - .3f; l.deep = .16f;
    SimpleMeshData& iron = skin(k.big, S::Metal);
    const float run = std::min(l.room, widthOf(s, look, high)), hx = .5f * run + .15f, z = -.55f, top = legs + high;
    text(k.big->glow, w, s, 0, legs, z + .06f, l, col);
    // The frame: rails behind the letters, posts, and stays back to the roof.
    for (float y : { legs + .05f, legs + .5f * high, top - .05f }) box(iron, w, 0, y, z, hx, .045f, .045f, hue::iron, Free);
    const int n = std::max(2, (int)(run / 2.2f) + 1);
    for (int i = 0; i < n; ++i) {
        const float x = -hx + .1f + (2 * hx - .2f) * (float)i / (float)(n - 1);
        box(iron, w, x, .5f * top, z, .05f, .5f * top, .05f, hue::iron, Standing);
        nymesh::beam(iron, w.at(x, top - .3f, z), w.at(x, .02f, z - .55f * top), .035f, hue::iron);
        nymesh::beam(iron, w.at(x, .5f * top, z), w.at(x, .5f * top, z - .28f * top), .025f, hue::iron);
        if (i + 1 < n) { const float x2 = x + (2 * hx - .2f) / (float)(n - 1);
            nymesh::beam(iron, w.at(x, .06f, z - .02f), w.at(x2, legs, z - .02f), .022f, hue::iron); }
    }
}

const Hood& hoodAt(float x, float z) {
    static const Hood all[12] = {
        { "LANTERN SQUARE", "EVERYBODY PASSES THROUGH", hue::navy, hue::gold, Tube::Star },
            { "THE TANNERIES", "EST. 1802", hue::brick, hue::cream, Tube::Boot },
        { "ST. ANNE'S", "OUR STREETS, OUR STOOPS", hue::green, hue::cream, Tube::Flower },
            { "PEARL MARKET", "OPEN EVERY DAY", hue::teal, hue::white, Tube::Fish },
        { "LITTLE AMALFI", "BENVENUTI", hue::green, hue::white, Tube::Pizza },                  { "MAPLE ROW", "MUSIC ALL SUMMER", hue::violet, hue::yellow, Tube::Sax },
        { "BRIDGE FLATS", "MADE HERE", hue::iron, hue::orange, Tube::Key },
            { "THE NEEDLES", "FASHION DISTRICT", hue::pink, hue::black, Tube::Scissors },
        { "COOPER'S LANDING", "MIND THE FERRY", hue::blue, hue::white, Tube::Umbrella },
            { "EAST ORCHARD", "WALK. EAT. REPEAT.", hue::orange, hue::navy, Tube::Noodles },
        { "QUARRY HILL", "TALLER THAN IT LOOKS", hue::wine, hue::gold, Tube::Horse },
            { "GASLIGHT ROW", "THE THEATRES", hue::black, hue::gold, Tube::Crown } };
    if (std::fabs(x + 60) < 150 && std::fabs(z - 40) < 170) return all[std::fabs(z - 40) < 90 ? 0 : 11];
    // Two avenues and five streets to a neighbourhood; the rest of the list, spread so that none touches itself.
    const int a = (int)std::floor((x + 1400) / 300), b = (int)std::floor((z + 1400) / 400);
    return all[1 + ((a * 3 + b * 4) % 10 + 10) % 10];
}

void postBanner(const Inks& k, const Wall& w, const Hood& h) {
    // Two arms and a cloth between them, a hand clear of the post.
    const float x0 = .16f, hx = .33f, hy = .80f, xm = x0 + hx;
    SimpleMeshData& paint = skin(k.mid, S::Plaster);
    for (float y : { -hy - .02f, hy + .02f }) box(skin(k.mid, S::Ironwork), w, .5f * (x0 + 2 * hx), y, 0, .5f * (x0 + 2 * hx), .016f, .016f, hue::iron,
        Free);
    for (float e : { 1.0f, -1.0f }) {
        const Wall f = e > 0 ? w.to(xm, 0, 0) : w.to(xm, 0, 0).back();
        sheet(paint, f, 0, 0, .006f, hx, hy, h.cloth);
        sheet(paint, f, 0, -hy + .15f, .010f, hx, .012f, h.ink); sheet(paint, f, 0, hy - .06f, .010f, hx, .03f, h.ink);
        paintedPicture(paint, f, h.mark, 0, .36f, .012f, .46f, .020f, h.ink);
        Letters l;
        l.look = Look::Narrow; l.room = 1.8f * hx; l.high = .125f; l.fine = 4;
        const std::vector<std::string> two = signtype::wrap(h.name, signtype::face(l.look), l.high, 1.2f * l.room);
        for (size_t i = 0; i < two.size() && i < 3; ++i) text(paint, f, two[i], 0, -.10f - .17f * (float)i, .012f, l, h.ink);
        l.high = .040f; l.look = Look::Grotesk; text(paint, f, h.line, 0, -hy + .06f, .012f, l, h.ink);
    }
}

} // namespace nysign
} // namespace pm
