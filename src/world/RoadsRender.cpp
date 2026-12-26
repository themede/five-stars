// =============================================================================
//  RoadsRender.cpp - what the road network looks like.
//
//  Separate from Roads.cpp for the same reason WaterRender.cpp is separate from
//  Water.cpp: the graph, the lane geometry and the light cycle can then be built
//  and driven on with nothing but Math.h, and the traffic can be tested headless.
//
//  There is no road mesh authored anywhere. The surface, the centre lines, the
//  lane dashes and the stop lines are all generated from the same numbers the
//  drivers read - so a road widened by giving it another lane is wider on screen,
//  its dashes move over, and its stop line grows, without a second edit.
// =============================================================================
#include "Roads.h"
#include "NyRelief.h"
#include "LandHeight.h"
#include "../render/MeshBuilder.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// Asphalt sits a couple of centimetres over the ground plane and the paint a
// centimetre over the asphalt. Both are far below anything the player can see as
// a step, and far above the depth precision at a hundred metres.
constexpr float kRoadY = 0.020f;
constexpr float kPaintY = 0.034f;

const Vec3 kAsphalt(0.085f, 0.088f, 0.095f);
const Vec3 kPaintWhite(0.78f, 0.77f, 0.72f);
const Vec3 kPaintYellow(0.72f, 0.60f, 0.22f);

// The road's own colour comes from its texture, so the vertex colour is free to
// say where on the road a point is: metres from the centre line, lane width,
// and 100 to mark it. Paint is its colour plus 200. Five more in the third where the
// road runs along x rather than along z. See roadWear in pbr.hlsli.
float turned(const RoadLink& L) { return std::fabs(L.dir.x) > std::fabs(L.dir.z) ? 5.0f : 0.0f; }
Vec3 roadData(float across, float lane, float turn) { return Vec3(across, lane, 100.0f + turn); }

// A flat quad, wound the way the ground mesh is wound: the ring runs along the
// surface right vector first, then along its forward.
void addQuad(SimpleMeshData& out, const Vec3& p0, const Vec3& p1,
             const Vec3& p2, const Vec3& p3, const Vec3& col) {
    const uint32_t base = (uint32_t)out.verts.size();
    const Vec3 ring[4] = { p0, p1, p2, p3 };
    for (int i = 0; i < 4; ++i) {
        SimpleVertex v;
        v.pos = ring[i];
        v.nrm = Vec3(0, 1, 0);
        v.col = col;
        v.uv[0] = ring[i].x;                 // metres, so the detail map tiles
        v.uv[1] = ring[i].z;
        v.tan[0] = 127; v.tan[1] = 0; v.tan[2] = 0; v.tan[3] = -127;
        out.verts.push_back(v);
    }
    out.idx.push_back(base + 0); out.idx.push_back(base + 3); out.idx.push_back(base + 1);
    out.idx.push_back(base + 1); out.idx.push_back(base + 3); out.idx.push_back(base + 2);
}

// A stripe of paint down the road: from `a` to `b`, `halfWide` either side of it.
void addStripe(SimpleMeshData& out, const Vec3& a, const Vec3& b, float halfWide,
               const Vec3& col, float y) {
    const Vec3 dir = normalizeSafe(Vec3(b.x - a.x, 0.0f, b.z - a.z), Vec3(0, 0, 1));
    const Vec3 side = cross(Vec3(0, 1, 0), dir) * halfWide;
    const Vec3 a0(a.x, y, a.z), b0(b.x, y, b.z);
    addQuad(out, a0 - side, a0 + side, b0 + side, b0 - side, col);
}

// ... and the same thing in dashes, which is what a lane divider is.
void addDashes(SimpleMeshData& out, const Vec3& a, const Vec3& b, float halfWide,
               const Vec3& col, float y, float dash, float gap) {
    const float len = lengthXZ(b - a);
    if (len < 0.5f) return;
    const Vec3 dir = normalizeSafe(Vec3(b.x - a.x, 0.0f, b.z - a.z), Vec3(0, 0, 1));
    for (float s = dash * 0.5f; s + dash < len; s += dash + gap)
        addStripe(out, a + dir * s, a + dir * (s + dash), halfWide, col, y);
}

// Each approach shares the same housing and a separate round active lens.
// Local +Z points back along the incoming lane.
void signalBox(SimpleMeshData& dst, Vec3 center, Vec3 half, Vec3 color) {
    SimpleMeshData box;
    MeshBuilder::buildBox(half,color,box);
    const uint32_t base=uint32_t(dst.verts.size());
    for (auto v:box.verts) {
        v.pos+=center;
        dst.verts.push_back(v);
    }
    for (uint32_t index:box.idx) dst.idx.push_back(index+base);
}

void signalDisc(SimpleMeshData& dst, Vec3 center, float radius, Vec3 color) {
    const uint32_t first=uint32_t(dst.verts.size());
    for (int j=0;j<16;++j) {
        const float angle=TWO_PI*j/16;
        SimpleVertex v{};
        v.pos=center+Vec3(std::cos(angle),std::sin(angle),0)*radius;
        v.nrm=Vec3(0,0,1); v.col=color;
        v.uv[0]=v.pos.x; v.uv[1]=v.pos.y;
        v.tan[0]=v.tan[3]=127;
        dst.verts.push_back(v);
        if (j>1) dst.idx.insert(dst.idx.end(),{first,first+j-1,first+j});
    }
}

} // namespace

// ================================ meshes =====================================
bool RoadNet::createMeshes(Renderer& r) {
    releaseMeshes();

    SimpleMeshData road, paint, sidewalk;

    // ---- the surface --------------------------------------------------------
    for (const RoadLink& L : m_links) {
        if (L.fast()) continue;                  // HighwayRender builds those
        const Vec3 a = m_nodes[L.a].pos, b = m_nodes[L.b].pos;
        const Vec3 side = L.right * L.halfWidth();
        const Vec3 a0(a.x, kRoadY, a.z), b0(b.x, kRoadY, b.z);
        addQuad(road, a0 - side, a0 + side, b0 + side, b0 - side, kAsphalt);
        const size_t v0 = road.verts.size() - 4;
        const float w = L.halfWidth();
        road.verts[v0 + 0].col = road.verts[v0 + 3].col = roadData(-w, L.laneWidth, turned(L));
        road.verts[v0 + 1].col = road.verts[v0 + 2].col = roadData( w, L.laneWidth, turned(L));
        // Two strips with world UVs. Keep them below the asphalt so the
        // adjoining street naturally cuts through them at intersections.
        for (float sign : {-1.f, 1.f}) {
            Vec3 inner = side * sign - Vec3(0,.010f,0);
            Vec3 outer = inner + L.right * (sign * 2.8f);
            if (sign < 0) std::swap(inner, outer);
            addQuad(sidewalk, a0+inner, a0+outer, b0+outer, b0+inner, Vec3(.25f,.245f,.222f));
        }
    }
    // A patch over every junction, so the corners of a crossing are filled in and
    // a bend does not show the grass through the inside of it.
    for (const RoadNode& N : m_nodes) {
        if (N.freeFlow) continue;
        float half = N.radius;
        for (int i = 0; i < N.legs; ++i) half = std::max(half, m_links[N.leg[i]].halfWidth());
        const Vec3 c(N.pos.x, kRoadY, N.pos.z);
        addQuad(road, c + Vec3(-half, 0, -half), c + Vec3(half, 0, -half),
                      c + Vec3(half, 0, half),   c + Vec3(-half, 0, half), roadData(0.0f, 0.0f, 0.0f));
    }

    // ---- the paint ----------------------------------------------------------
    for (int li = 0; li < (int)m_links.size(); ++li) {
        const RoadLink& L = m_links[li];
        if (L.fast()) continue;
        const size_t first = paint.verts.size();
        const Vec3 from = m_nodes[L.a].pos + L.dir * L.trim[0];
        const Vec3 to   = m_nodes[L.b].pos - L.dir * L.trim[1];

        // WalkNet puts a crossing at each trim point. Break the stop line
        // away from the bars so that the two markings never fight for depth.
        const float reach = std::min(1.30f,lengthXZ(to-from)*.19f);
        const int bars=std::max(3,int(L.halfWidth()*2/.85f));
        const float pitch=(L.halfWidth()*2-.40f)/bars;
        for (const Vec3 middle : {from,to}) {
            for (int i=0;i<bars;++i) {
                const Vec3 p=middle+L.right*((i-(bars-1)*.5f)*pitch);
                addStripe(paint,p-L.dir*reach,p+L.dir*reach,pitch*.278f,
                          kPaintWhite*(.78f+.036f*((i*3+li)%5)),kPaintY+.005f);
            }
        }

        // A double line down the middle, where traffic meets oncoming traffic.
        if (L.lanes[0] > 0 && L.lanes[1] > 0) {
            addStripe(paint, from + L.right * 0.09f, to + L.right * 0.09f, 0.055f,
                      kPaintYellow, kPaintY);
            addStripe(paint, from - L.right * 0.09f, to - L.right * 0.09f, 0.055f,
                      kPaintYellow, kPaintY);
        }

        for (int dir = 0; dir < 2; ++dir) {
            const int lanes = L.lanes[dir];
            if (lanes <= 0) continue;
            const LaneRef lane0{ li, dir, 0 };
            const Vec3 side = laneRight(lane0);

            // Dashes between the lanes of one direction.
            for (int i = 0; i + 1 < lanes; ++i) {
                const float off = L.laneOffset(dir, i) + 0.5f * L.laneWidth;
                addDashes(paint, from + side * off, to + side * off, 0.06f,
                          kPaintWhite, kPaintY, 3.0f, 4.5f);
            }

            // The stop line, where there is something to stop for. It spans this
            // direction's lanes only - the other half of the road is oncoming.
            const LaneRef kerb{ li, dir, lanes - 1 };
            const int ahead = nodeAhead(kerb);
            if (m_nodes[ahead].legs < 3) continue;
            const float width = (float)lanes * L.laneWidth;
            const Vec3 at = Land::plan(lanePoint(kerb, laneLength(kerb))) - laneDir(kerb) * (reach+.45f) + side * (0.5f * L.parking);
            const Vec3 inner = at - side * (width - 0.5f * L.laneWidth);
            addStripe(paint, at + side * (L.laneWidth * 0.5f), inner, 0.18f,
                      kPaintWhite, kPaintY);
        }
        for (size_t i = first; i < paint.verts.size(); ++i) paint.verts[i].col += Vec3(200.0f, 200.0f, 200.0f + turned(L));
    }

    // The strips lie under the pavements of New York: on a slope a finger lower, so that two
    // sheets cut in different places never cross.
    if (NyRelief::on()) for (SimpleVertex& v : sidewalk.verts) v.pos.y -= 0.03f;
    NyRelief::lift(road, true);
    NyRelief::lift(sidewalk, true);
    NyRelief::lift(paint, true);
    m_asphalt = r.createSimpleMesh(road.verts, road.idx);
    m_sidewalk = r.createSimpleMesh(sidewalk.verts, sidewalk.idx);
    m_markings = r.createSimpleMesh(paint.verts, paint.idx);

    SimpleMeshData box,lens;
    const Vec3 black(.033f,.043f,.05f), ochre(.85f,.34f,.014f);
    signalBox(box,{0,1.70f,0},{.054f,1.70f,.054f},black);
    signalBox(box,{0,.27f,0},{.117f,.27f,.117f},black);
    signalBox(box,{0,3.55f,0},{.229f,.61f,.148f},ochre);
    signalBox(box,{0,3.55f,.15f},{.187f,.57f,.022f},black);
    for (int i=-1;i<=1;++i) {
        const float y=3.55f+i*.37f;
        signalDisc(box,{0,y,.175f},.151f,Vec3(.009f));
        signalBox(box,{0,y+.16f,.237f},{.159f,.014f,.079f},ochre);
        for (int s : {-1,1})
            signalBox(box,{s*.15f,y+.085f,.23f},{.009f,.063f,.065f},black);
    }
    // The post first, then what sits on it: the two come apart (game/StreetHit.h).
    std::vector<uint32_t> order;
    for (int part : { 0, 1 }) {
        for (size_t i = 0; i + 2 < box.idx.size(); i += 3) {
            float low = 1e9f;
            for (int k = 0; k < 3; ++k) low = std::min(low, box.verts[box.idx[i + (size_t)k]].pos.y);
            if ((low > 2.9f) == (part == 1)) order.insert(order.end(), box.idx.begin() + (std::ptrdiff_t)i, box.idx.begin() + (std::ptrdiff_t)i + 3);
        }
        if (!part) m_poleSplit = (uint32_t)order.size();
    }
    m_poleMesh = r.createSimpleMesh(box.verts, order);
    signalDisc(lens,{0,0,.181f},.132f,Vec3(1));
    m_headMesh = r.createSimpleMesh(lens.verts, lens.idx);

    return m_asphalt.indexCount > 0;
}

void RoadNet::releaseMeshes() {
    m_asphalt.release();
    m_sidewalk.release();
    m_markings.release();
    m_headMesh.release();
    m_poleMesh.release();
}

// ================================ drawing ====================================
void RoadNet::draw(Renderer& r, bool shadowPass) const {
    if (m_asphalt.indexCount == 0) return;

    if (m_sidewalk.indexCount > 0) {
        if (!shadowPass) {
            r.setMaterial(Materials::concrete());
            r.setSurface(m_sidewalkSurf);
        }
        r.drawStatic(m_sidewalk, Mat4(), Vec3(1, 1, 1), shadowPass);
    }

    if (!shadowPass) {
        Material m;
        m.roughness = 0.80f;
        m.reflectance = 0.45f;          // wet asphalt is the weather's business
        m.detail = Detail::Concrete;
        m.detailStrength = 0.55f;
        r.setMaterial(m);
        r.setSurface(m_asphaltSurf);
    }
    r.drawStatic(m_asphalt, Mat4(), Vec3(1, 1, 1), shadowPass);

    if (!shadowPass) {
        Material m;
        m.roughness = 0.62f;            // fresh paint is smoother than the road
        m.detail = Detail::Concrete;
        m.detailStrength = 0.15f;
        r.setMaterial(m);
        // The paint is a skin on the asphalt: where it has worn off, the road
        // shows, so it needs the road's own texture underneath.
        r.setSurface(m_asphaltSurf);
    }
    r.drawStatic(m_markings, Mat4(), Vec3(1, 1, 1), shadowPass);
}

void RoadNet::drawSignals(Renderer& r, bool shadowPass) const {
    if (m_headMesh.indexCount == 0) return;
    if (!shadowPass) r.setSurface(nullptr);

    for (const SignalHead& h : m_heads) {
        if (h.down || (m_viewR > 0.0f && lengthXZ(h.pos - m_viewP) > m_viewR)) continue;
        if (!shadowPass) {
            Material m;
            m.roughness = 0.55f;
            m.metallic = 0.7f;
            r.setMaterial(m);
        }
        const Quat rotation=Quat::rotY(headYaw((int)(&h - m_heads.data())));
        r.drawStatic(m_poleMesh,matFromQuatPos(rotation,h.pos),Vec3(1),shadowPass);

        const Light l = light(h.node, h.link);
        const Vec3 colour = (l == Light::Green)  ? Vec3(0.20f, 1.00f, 0.35f)
                          : (l == Light::Yellow) ? Vec3(1.00f, 0.70f, 0.10f)
                                                 : Vec3(1.00f, 0.13f, 0.10f);
        if (!shadowPass) {
            Material m;
            m.roughness = 0.20f;
            m.reflectance = 0.6f;
            // Well above white: the lens is what the bloom is supposed to bleed
            // from, and at night it is the only thing telling a driver anything.
            m.emissive = 8.0f;
            r.setMaterial(m);
        }
        const float y=l==Light::Green ? 3.18f : l==Light::Yellow ? 3.55f : 3.92f;
        r.drawStatic(m_headMesh,matFromQuatPos(rotation,h.pos+Vec3(0,y,0)),colour,shadowPass);
        // The left arrow, below the others: lit while those who turn have the junction to themselves.
        if (m_plan && l == Light::Red && lightFor(h.node, h.link, -1) == Light::Green && !shadowPass) {
            const Vec3 left = rotate(rotation, Vec3(1, 0, 0));
            const Vec3 at = h.pos + Vec3(0, 2.81f, 0);
            for (int k = 0; k < 3; ++k)
                r.drawStatic(m_headMesh, matScale(k ? Vec3(0.42f, 0.42f, 1) : Vec3(1.1f, 0.30f, 1)) * matFromQuatPos(rotation, k ? at + left * 0.05f + Vec3(0, k == 1 ? 0.055f : -0.055f, 0) : at), Vec3(0.20f, 1.00f, 0.35f), false);
        }
    }
}

void RoadNet::drawLooseSignal(Renderer& r, int part, const Mat4& at, bool shadowPass) const {
    if (!shadowPass) {
        Material m;
        m.roughness = 0.55f;
        m.metallic = 0.7f;
        r.setMaterial(m);
        r.setSurface(nullptr);
    }
    r.drawStatic(part ? m_poleMesh.part(m_poleSplit, m_poleMesh.indexCount - m_poleSplit) : m_poleMesh.part(0, m_poleSplit), at, Vec3(1), shadowPass);
}

void RoadNet::debugDraw(Renderer& r) const {
    // Every lane down its centre, with the junction curves that leave it. This is
    // the graph as the drivers see it, which is the only way to tell a road that
    // looks right from one that is wired right.
    for (int li = 0; li < (int)m_links.size(); ++li) {
        for (int dir = 0; dir < 2; ++dir) {
            const int lanes = m_links[li].lanes[dir];
            for (int i = 0; i < lanes; ++i) {
                const LaneRef lane{ li, dir, i };
                const float len = laneLength(lane);
                const Vec3 a = lanePoint(lane, 0.0f) + Vec3(0, 0.06f, 0);
                const Vec3 b = lanePoint(lane, len) + Vec3(0, 0.06f, 0);
                const Vec3 col = (i == 0) ? Vec3(0.2f, 0.9f, 1.0f) : Vec3(0.2f, 0.5f, 0.7f);
                r.line(a, b, col, 0.8f);
                // An arrow head, so the direction of travel is visible.
                const Vec3 back = b - laneDir(lane) * 1.6f;
                r.line(b, back + laneRight(lane) * 0.5f, col, 0.8f);
                r.line(b, back - laneRight(lane) * 0.5f, col, 0.8f);
            }
        }
    }
    for (const SignalHead& h : m_heads) {
        const Light l = light(h.node, h.link);
        const Vec3 col = (l == Light::Green)  ? Vec3(0.2f, 1.0f, 0.3f)
                       : (l == Light::Yellow) ? Vec3(1.0f, 0.7f, 0.1f)
                                              : Vec3(1.0f, 0.1f, 0.1f);
        r.lineCross(Vec3(h.pos.x, 4.1f, h.pos.z), 0.5f, col);
    }
}

} // namespace pm
