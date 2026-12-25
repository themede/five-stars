// =============================================================================
//  QueensEatKit.h - five buildings of Meridian Avenue with their doors open.
//
//  nyciv::Works raises walls, floors and holes; what stands in a room is drawn with
//  the Pens of QueensAveKit.h. Rooms are written in the lot's own coordinates: u to
//  the right as one looks at the front, v into the block, y up.
// =============================================================================
#pragma once
#include "QueensAveKit.h"
#include "NyCivicThings.h"

namespace pm { namespace queenspart { namespace eat {
using namespace shopkit;
namespace civ = nyciv;
using civ::Works;
using nya::Plan;

// What the lot of a named house is as a Plan.
inline Plan planOf(queens::Site which) {
    const queens::Lot l = queens::site(which);
    Plan p{ NyBlock(), Plan::West };
    const bool north = l.out.z > 0;
    p.o = north ? Vec3(l.at.x1, 0, l.at.z1) : Vec3(l.at.x0, 0, l.at.z0);
    p.r = Vec3(north ? -1.0f : 1.0f, 0, 0);
    p.in = Vec3(0, 0, north ? -1.0f : 1.0f);
    p.w = l.at.x1 - l.at.x0;
    p.deep = l.at.z1 - l.at.z0;
    return p;
}
// Standing in a room, looking `turn`: nya::kToFront at the street (x is then -u), kToBack (x = u), kToRight along u (x = -v), kToLeft (x = v).
inline Pen in(Works& w, float u, float v, float turn, float y = civ::kFoot) { return w.pen(w.stand(u, y, v, turn)); }
// Outside: on the front wall at u, x to the left of who reads it.
inline Pen street(Works& w, float u, float v = 0) { const Vec3 at = w.s.plan.at(u, 0, v); return Pen(w.s.fine.at(at), w.s.out,
    nyshop::Frame::facing(at, -w.s.plan.in)); }
// The roof over `u`, `v`, to be read from the street and from behind.
inline void lampIn(Works& w, float u, float y, float v, const Vec3& col, float power, float range) { roomLamp(w.s.out, w.s.plan.at(u, y, v), col,
    power, range); }
inline void tubeIn(Works& w, float u, float y, float v, float len, bool alongU, float power) {
    civ::tubes(w, u, y, v, len, alongU);
    lampIn(w, u, y - .35f, v, ink::cool, power, 11);
}
inline void dropIn(Works& w, float u, float y, float v, float drop, const Vec3& shade, const Vec3& light, int look, float power) {
    nyshop::pendant(in(w, u, v, nya::kToFront, 0), 0, y, 0, drop, shade, light, look);
    if (power > 0) lampIn(w, u, y - drop - .25f, v, light, power, 9);
}
// Glass that was left clear: bars, and something thin that stops a hand and a bullet.
inline void glaze(Works& w, float u0, float u1, float y0, float y1, int cols, const Vec3& frame, float v = .10f) {
    Pen p = street(w, .5f * (u0 + u1), v);
    const float h = .5f * (u1 - u0);
    for (int i = 0; i <= cols; ++i) { const float x = lerpf(-h + .03f, h - .03f, (float)i / (float)cols); p.slab(S::Metal, x - .03f, x + .03f, y0,
        y1, -.04f, .04f, frame, Whole); }
    for (float y : { y0, y1 - .06f }) p.slab(S::Metal, -h + .06f, h - .06f, y, y + .06f, -.035f, .035f, frame, Whole);
    p.solid(-h, h, y0, y1, -.04f, .04f, Surface::Glass);
}

// A shop in a row: a room to the street, one behind it, floors above that are somebody else's.
struct Trade {
    const char *name, *under, *room, *rear;
    NySkin skin; Vec3 wall;
    float high, split, ceil, door;                     // the wall's top; where the partition is; the ceiling; the middle of the way in
    civ::Finish front, back;
    Vec3 frame, board, letters;
    float sill, through;                               // the windows' foot; the middle of the way behind
    bool neonName;
};
struct Shell { int volume, room, rear; };

inline Shell raise(Works& w, const Trade& t) {
    const float W = w.s.plan.w, D = w.s.plan.deep, head = 2.80f;
    Shell s;
    s.volume = w.volume({ .02f, W - .02f, 0, t.high, 0, D }, t.skin, t.wall, .8f);
    s.room = w.space({ .32f, W - .32f, civ::kFoot, t.ceil, .32f, t.split }, t.front, t.room, .30f, .5f);
    s.rear = w.space({ .32f, W - .32f, civ::kFoot, 3.0f, t.split + .2f, D - .32f }, t.back, t.rear, .24f, .6f);
    w.door(s.room, 0, t.door - .70f, t.door + .70f, 2.45f, t.frame, .09f);
    w.door(s.room, 2, t.through - .55f, t.through + .55f, 2.2f, t.frame, .09f);
    float open[2][2] = { { .70f, t.door - 1.0f }, { t.door + 1.0f, W - .70f } };
    for (auto& o : open) if (o[1] - o[0] > .8f) w.hatch(s.room, 0, o[0], o[1], t.sill, head, t.frame, .06f);
    const int floors = (int)((t.high - 4.2f) / 2.9f), n = (int)(W / 2.6f);
    for (int k = 0; k < floors; ++k) for (int wall : { 0, 2 }) w.windows(s.volume, wall, .5f, W - .5f, n, 1.15f, 5.0f + 2.9f * (float)k,
        6.6f + 2.9f * (float)k, 2, 2, ink::white * .8f);
    w.raise();
    for (auto& o : open) if (o[1] - o[0] > .8f) glaze(w, o[0], o[1], t.sill, head, std::max(1, (int)std::lround((o[1] - o[0]) / 1.35f)), t.frame);

    // The front: a riser, the name in a long box, a lamp over the door, a course and a cornice.
    Pen p = street(w, .5f * W);
    const float h = .5f * W;
    p.slab(S::Wood, -h + .1f, h - .1f, 2.95f, 3.78f, 0, .16f, t.board, Whole);
    p.slab(S::Metal, -h + .1f, h - .1f, 3.78f, 3.86f, 0, .24f, t.frame, Whole);
    if (t.neonName) neon(p, t.name, 0, 3.44f, .168f, .44f, W - 1.4f, kNeon[0]); else line(p, p.of(S::Plaster), t.name, 0, 3.46f, .170f, .42f,
        W - 1.4f, t.letters);
    line(p, p.of(S::Plaster), t.under, 0, 3.09f, .170f, .15f, W - 2.0f, t.letters * .9f);
    for (float x : { -h + 1.4f, 0.0f, h - 1.4f }) { p.pipe(S::Metal, Vec3(x, 3.95f, .02f), Vec3(x, 4.10f, .52f), .014f, ink::black, 4);
        p.turnedOn(S::Metal, x, 3.96f, .55f, { { .15f, 0 }, { .05f, .12f }, { 0, .14f } }, ink::black * 1.6f, 8);
        nymesh::ball(p.glow(), p.f.at(x, 3.98f, .55f), Vec3(.06f, .05f, .06f), ink::warm, 2, 5); }
    p.slab(S::Stone, -h + .02f, h - .02f, 4.30f, 4.46f, 0, .12f, ink::stone, Whole);
    p.slab(S::Stone, -h + .02f, h - .02f, t.high - .10f, t.high + .22f, 0, .34f, ink::stone * .9f, Whole);
    for (int i = 0; i < (int)(W / .7f); ++i) { const float x = -h + .45f + .7f * (float)i; p.slab(S::Stone, x - .08f, x + .08f, t.high - .36f,
        t.high - .10f, 0, .24f, ink::stone * .85f, Whole); }
    // The door itself stands open against the wall of the room.
    { Pen q = in(w, t.door + .72f, .36f, nya::kToRight); q.slab(S::Wood, -1.22f, 0, .02f, 2.36f, .0f, .05f, t.frame, Whole);
        for (int s2 : { 0, 1 }) q.face(q.of(S::Metal), -1.08f, -.14f, .75f, 2.2f, s2 ? .056f : -.006f, ink::pane, s2 ? 1.0f : -1.0f); }
    w.s.out.lamps.push_back({ w.s.plan.at(t.door, 2.75f, -.9f), ink::warm, 120, 8, 76, 24 });
    return s;
}

void diner(NyDetail& out);
void bakery(NyDetail& out);
void laundry(NyDetail& out);
void spices(NyDetail& out);
void dumplings(NyDetail& out);
} } } // namespace pm::queenspart::eat
