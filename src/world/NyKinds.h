// NyKinds.h - what a part is really made of, told by its colour, its shape and by where it stands.
//
// The parts of the city were painted by many hands with eight words: metal, plaster, wood... A bin, a
// fire escape and an ice-cream van all said "metal", and a table leg was laid with the boards of a floor.
// Nobody goes through three thousand lines again; the paint and the shape say enough. A clear colour on
// metal is enamel, black is old ironwork, a brown one is rust; plaster inside a room is a painted wall;
// a post, a rail or a table top is one piece of wood with its grain along it, not a wall of boards; a
// column, a sill or a step is one dressed stone, not blockwork cut across. Done once, when a part goes to
// the card (NewYorkRender, TowerStore), and in tests/ny_surfaces.cpp.
#pragma once
#include "NyDetail.h"
#include <algorithm>
#include <cmath>

namespace pm {

// One triangle as the rules see it. A sheet is two of them with the same box, so both go the same way.
struct NyTri {
    Vec3  col, face;                                                      // paint; which way it looks, by its corners
    float tall, len, wide, low;                                           // height; the longer and the shorter side of the sheet; its lowest point
};

// The kind of metal a paint of this colour is. Metal itself: grey, under one plain coat.
inline NySkin nyMetalOf(const Vec3& c) {
    const float hi = std::max(c.x, std::max(c.y, c.z)), lo = std::min(c.x, std::min(c.y, c.z));
    if (hi > 1.5f || hi <= 0.0f) return NySkin::Metal;                    // not a colour: a mark for the shader
    const float clear = (hi - lo) / hi;
    if (c.x == hi && c.x < .42f && c.y < .60f * c.x && c.y > .30f * c.x && c.z < .45f * c.x) return NySkin::Rust;
    if (c.x > .40f && c.y > .42f * c.x && c.y < .52f * c.x && c.z > .15f * c.x && c.z < .27f * c.x) return NySkin::BrightCopper;
    if (clear > .34f || lo > .52f) return NySkin::Enamel;
    return hi < .085f ? NySkin::Ironwork : NySkin::Metal;
}

// Polished stone and burnt clay in a room, by colour; `same` where it is neither.
inline NySkin nyStoneOf(const Vec3& c, NySkin same) {
    const float hi = std::max(c.x, std::max(c.y, c.z)), lo = std::min(c.x, std::min(c.y, c.z));
    if (hi <= 0.0f || hi > 1.5f) return same;
    if (hi < .125f && hi - lo < .30f * hi) return NySkin::BlackMarble;
    if (c.y == hi && hi < .34f && c.x < .72f * hi && c.z < .93f * hi) return NySkin::GreenMarble;
    if (c.x == hi && hi > .16f && hi < .56f && c.y < .52f * hi && c.z < .42f * hi) return NySkin::QuarryTile;
    if (c.x == hi && hi > .34f && c.y > .60f * hi && c.y < .82f * hi && c.z < .46f * hi) return NySkin::SienaMarble;
    if (c.x == hi && hi > .30f && c.y > .50f * hi && c.y < .82f * hi && c.z > .46f * hi && c.z < .86f * hi && c.z > .78f * c.y) return NySkin::RoseMarble;
    return same;
}

// Wood: the tile Wood is a deck of boards, right for a floor and for the side of a shed.
inline NySkin nyWoodOf(const NyTri& t, bool inside) {
    const bool bare = t.col.x >= t.col.y && t.col.y >= t.col.z && t.col.x > 1.22f * t.col.z;      // the colour of wood, not of a paint
    if (!inside) return t.wide > .45f ? NySkin::Wood : bare ? NySkin::Softwood : NySkin::BrushPaint;
    if (t.face.y > .9f && t.wide > 1.6f) return bare ? NySkin::FloorStrip : NySkin::Wood;
    if (bare) return NySkin::Varnished;
    const bool wall = std::fabs(t.face.y) < .3f && t.tall > .5f && t.tall < 1.7f && t.len > 1.2f && t.len > t.tall;
    return wall ? NySkin::Wainscot : NySkin::BrushPaint;
}

// Cloth on a table: green and level.
inline bool nyBaize(const NyTri& t) {
    return t.face.y > .9f && t.wide > .4f && t.wide < 1.8f && t.col.y < .5f && t.col.x < .40f * t.col.y && t.col.z < .75f * t.col.y;
}
// A sheet of plywood among the pine: wider than any board, and of its colour.
inline bool nyPly(const NyTri& t) { return t.wide > .45f && t.col.y > .66f * t.col.x && t.col.y < .78f * t.col.x && t.col.z > .34f * t.col.x && t.col.z < .46f * t.col.x; }

// Stone in one piece: turned, moulded, or no wider than a mason lifts.
inline bool nyDressed(const NyTri& t) {
    return t.wide < .45f || std::max(std::fabs(t.face.x), std::max(std::fabs(t.face.y), std::fabs(t.face.z))) < .985f;
}

// Moves the triangles of `from` for which `kind` gives something else to the mesh of that kind.
template<class Kind> void nyMoveTo(NyPart& p, NySkin from, Kind&& kind) {
    SimpleMeshData& m = p.skin[(int)from];
    const size_t tris = m.idx.size() / 3;
    if (!tris) return;
    std::vector<uint32_t> at(m.verts.size(), ~0u), stay;
    std::vector<uint8_t> went(m.verts.size(), 0);                         // the kind a vertex was copied to
    stay.reserve(m.idx.size());
    // Things that can be knocked out of the mesh remember their triangles: those move along.
    bool known = false;
    for (const NyPart::Own& o : p.owned) known = known || o.sheet == (int)from;
    std::vector<std::pair<int, uint32_t>> put(known ? tris : 0);          // of every triangle: its sheet and its place there
    for (size_t t = 0; t < tris; ++t) {
        const uint32_t* i = &m.idx[3 * t];
        const Vec3 &a = m.verts[i[0]].pos, &b = m.verts[i[1]].pos, &c = m.verts[i[2]].pos;
        float e[3] = { std::max(a.x, std::max(b.x, c.x)) - std::min(a.x, std::min(b.x, c.x)), std::max(a.y, std::max(b.y, c.y)) - std::min(a.y, std::min(b.y, c.y)),
                       std::max(a.z, std::max(b.z, c.z)) - std::min(a.z, std::min(b.z, c.z)) };
        NyTri q{ m.verts[i[0]].col, normalizeSafe(cross(b - a, c - a), Vec3(0, 1, 0)), e[1], 0, 0, 0 };
        std::sort(e, e + 3);
        q.len = e[2]; q.wide = e[1];
        if (std::max(std::fabs(q.face.x), std::max(std::fabs(q.face.y), std::fabs(q.face.z))) < .985f || e[1] > .45f) {      // it leans, or lies across: its own two sides, not the box
            float s[3] = { length(b - a), length(c - b), length(a - c) };
            std::sort(s, s + 3);
            q.len = std::min(q.len, s[1]); q.wide = std::min(q.wide, s[0]);
        }
        q.low = std::min(a.y, std::min(b.y, c.y));
        const NySkin k = kind(q);
        if (known) put[t] = { (int)k, (uint32_t)(k == from ? stay.size() : p.skin[(int)k].idx.size()) };
        if (k == from) { stay.insert(stay.end(), i, i + 3); continue; }
        SimpleMeshData& to = p.skin[(int)k];
        for (int j = 0; j < 3; ++j) {
            const uint32_t v = i[j];
            if (at[v] == ~0u || went[v] != (uint8_t)k) { at[v] = (uint32_t)to.verts.size(); went[v] = (uint8_t)k; to.verts.push_back(m.verts[v]); }
            to.idx.push_back(at[v]);
        }
    }
    if (stay.size() == m.idx.size()) return;
    if (known) {
        std::vector<NyPart::Own> now;
        for (const NyPart::Own& o : p.owned) {
            if (o.sheet != (int)from) { now.push_back(o); continue; }
            const size_t mine = now.size();
            for (uint32_t t = o.first / 3; t < (o.first + o.count) / 3; ++t) {
                size_t r = mine;
                while (r < now.size() && !(now[r].sheet == put[t].first && now[r].first + now[r].count == put[t].second)) ++r;
                if (r == now.size()) now.push_back({ o.foot, put[t].first, put[t].second, 0 });
                now[r].count += 3;
            }
        }
        p.owned.swap(now);
    }
    // What is left keeps its order and loses the points nobody uses.
    SimpleMeshData left;
    std::fill(at.begin(), at.end(), ~0u);
    left.idx.reserve(stay.size());
    for (uint32_t v : stay) {
        if (at[v] == ~0u) { at[v] = (uint32_t)left.verts.size(); left.verts.push_back(m.verts[v]); }
        left.idx.push_back(at[v]);
    }
    m = std::move(left);
}

// Turns the tile where it lies across the piece: the grain runs along u, and a leg stands.
inline void nyGrain(SimpleMeshData& m) {
    std::vector<uint8_t> done(m.verts.size(), 0);
    for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
        const uint32_t* i = &m.idx[t];
        const Vec3 &a = m.verts[i[0]].pos, &b = m.verts[i[1]].pos, &c = m.verts[i[2]].pos;
        const Vec3 sides[3] = { b - a, c - b, a - c };
        // The longest side of a sheet's triangle is its diagonal; the grain follows the longer of the other two.
        int far_ = 0;
        for (int k = 1; k < 3; ++k) if (dot(sides[k], sides[k]) > dot(sides[far_], sides[far_])) far_ = k;
        const Vec3 &p = sides[(far_ + 1) % 3], &q = sides[(far_ + 2) % 3], along = dot(p, p) > dot(q, q) ? p : q;
        const float len = std::sqrt(dot(along, along));
        if (len < 1e-4f) continue;
        for (int k = 0; k < 3; ++k) {
            SimpleVertex& v = m.verts[i[k]];
            if (done[i[k]]) continue;
            done[i[k]] = 1;
            const Vec3 tan((float)v.tan[0] / 127.0f, (float)v.tan[1] / 127.0f, (float)v.tan[2] / 127.0f), across = cross(v.nrm, tan) * (v.tan[3] < 0 ? -1.0f : 1.0f);
            if (std::fabs(dot(tan, along)) >= .70f * len || dot(across, across) < .5f) continue;
            const float u = v.uv[0];
            v.uv[0] = v.uv[1]; v.uv[1] = -u;
            v.tan[0] = (int8_t)std::lround(clampf(across.x, -1, 1) * 127); v.tan[1] = (int8_t)std::lround(clampf(across.y, -1, 1) * 127); v.tan[2] = (int8_t)std::lround(clampf(across.z, -1, 1) * 127);
        }
    }
}

// `inside`: the part is mostly in a room.
inline void nySettle(NyPart& p, bool inside) {
    nyMoveTo(p, NySkin::Metal, [](const NyTri& t) { return nyMetalOf(t.col); });
    nyMoveTo(p, NySkin::Moulded, [](const NyTri& t) { return std::max(t.col.x, std::max(t.col.y, t.col.z)) < .036f ? NySkin::BlackRubber : NySkin::Moulded; });     // tyres
    nyMoveTo(p, NySkin::Wood, [inside](const NyTri& t) { return nyWoodOf(t, inside); });
    nyMoveTo(p, NySkin::Softwood, [](const NyTri& t) { return nyPly(t) ? NySkin::PlySheet : NySkin::Softwood; });
    if (inside) {
        for (NySkin s : { NySkin::Stone, NySkin::Terrazzo, NySkin::Marble }) nyMoveTo(p, s, [s](const NyTri& t) {
            const NySkin k = nyStoneOf(t.col, s);
            return k == NySkin::BlackMarble && t.face.y > .9f && t.wide > 3.0f ? s : k; });                                  // a whole floor of it is a platform under the ground, not a palace
        nyMoveTo(p, NySkin::Lino, [](const NyTri& t) { return nyStoneOf(t.col, NySkin::Lino) == NySkin::QuarryTile ? NySkin::QuarryTile : NySkin::Lino; });
        nyMoveTo(p, NySkin::Pavement, [](const NyTri&) { return NySkin::Screed; });                 // concrete in a room is ground smooth
        nyMoveTo(p, NySkin::Plaster, [](const NyTri& t) { return nyBaize(t) ? NySkin::Baize : NySkin::WallPaint; });
    } else {
        // A wide dark deck high up is a tarred roof, whatever the wall below it is made of; a painted wall is rendered.
        for (NySkin s : { NySkin::Stone, NySkin::Brick, NySkin::Plaster })
            nyMoveTo(p, s, [s](const NyTri& t) { return t.face.y > .97f && t.wide > 4.0f && t.low > 6.0f && std::max(t.col.x, std::max(t.col.y, t.col.z)) < .30f ? NySkin::Roofing : s; });
        nyMoveTo(p, NySkin::Plaster, [](const NyTri& t) {
            const float hi = std::max(t.col.x, std::max(t.col.y, t.col.z)), lo = std::min(t.col.x, std::min(t.col.y, t.col.z));
            return std::max(std::fabs(t.face.x), std::fabs(t.face.z)) > .985f && t.tall > 2.2f && t.wide > 2.2f && lo > .16f && hi < 1.0f && hi - lo < .45f * hi ? NySkin::Stucco : NySkin::Plaster; });
    }
    nyMoveTo(p, NySkin::Stone, [](const NyTri& t) { return nyDressed(t) ? NySkin::DressedStone : NySkin::Stone; });
    for (NySkin s : { NySkin::Varnished, NySkin::Softwood, NySkin::BrushPaint, NySkin::FloorStrip }) nyGrain(p.skin[(int)s]);
}

} // namespace pm
