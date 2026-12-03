// =============================================================================
//  RoadsRender.cpp - what the road network looks like.
//
//  Separate from Roads.cpp for the same reason WaterRender.cpp is separate from
//  Water.cpp: the graph, the lane geometry and the light cycle can then be built
//  and driven on with nothing but Math.h, and the traffic can be tested headless.
//
//  There is no road mesh authored anywhere. Everything is generated from the same
//  numbers the drivers read - so a road widened by giving it another lane is wider
//  on screen, its dashes move over, and its stop line grows, without a second edit.
//
//  The street itself is RoadsLayout (what is where) and RoadsVisual (how it is
//  drawn). What is built in this file is the plain version - flat asphalt, flat
//  paint, a box for a light - used when the painted sets are not on disk.
// =============================================================================
#include "Roads.h"
#include "RoadsVisual.h"
#include "../render/MeshBuilder.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>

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
        v.tan[0] = 127; v.tan[1] = 0; v.tan[2] = 0; v.tan[3] = 127;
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

} // namespace

// ================================ meshes =====================================
bool RoadNet::createMeshes(Renderer& r) {
    releaseMeshes();

    {
        std::vector<std::string> roots;
        if (!m_assetRoot.empty()) roots.push_back(m_assetRoot);
        std::string dir;
        for (wchar_t c : r.shaderDir()) dir += (char)c;          // ascii paths only, like every asset path here
        roots.push_back(dir + "../assets");
        roots.push_back(dir + "../../assets");
        roots.push_back("assets");
        std::unique_ptr<RoadsVisual> v(new RoadsVisual());
        std::string error;
        for (const std::string& root : roots) {
            std::error_code ec;
            if (!std::filesystem::is_directory(root + "/city/roads", ec)) continue;
            if (v->init(r, *this, m_paving, root, error)) { m_visual = v.release(); return true; }
            OutputDebugStringA(error.c_str());
            break;
        }
        m_lastVisualError = error;
    }

    SimpleMeshData road, paint;

    // ---- the surface --------------------------------------------------------
    for (const RoadLink& L : m_links) {
        const Vec3 a = m_nodes[L.a].pos, b = m_nodes[L.b].pos;
        const Vec3 side = L.right * L.halfWidth();
        const Vec3 a0(a.x, kRoadY, a.z), b0(b.x, kRoadY, b.z);
        addQuad(road, a0 - side, a0 + side, b0 + side, b0 - side, kAsphalt);
    }
    // A patch over every junction, so the corners of a crossing are filled in and
    // a bend does not show the grass through the inside of it.
    for (const RoadNode& N : m_nodes) {
        float half = N.radius;
        for (int i = 0; i < N.legs; ++i) half = std::max(half, m_links[N.leg[i]].halfWidth());
        const Vec3 c(N.pos.x, kRoadY, N.pos.z);
        addQuad(road, c + Vec3(-half, 0, -half), c + Vec3(half, 0, -half),
                      c + Vec3(half, 0, half),   c + Vec3(-half, 0, half), kAsphalt);
    }

    // ---- the paint ----------------------------------------------------------
    for (int li = 0; li < (int)m_links.size(); ++li) {
        const RoadLink& L = m_links[li];
        const Vec3 from = m_nodes[L.a].pos + L.dir * L.trim[0];
        const Vec3 to   = m_nodes[L.b].pos - L.dir * L.trim[1];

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
                const float off = (float)(i + 1) * L.laneWidth;
                addDashes(paint, from + side * off, to + side * off, 0.06f,
                          kPaintWhite, kPaintY, 3.0f, 4.5f);
            }

            // The stop line, where there is something to stop for. It spans this
            // direction's lanes only - the other half of the road is oncoming.
            const LaneRef kerb{ li, dir, lanes - 1 };
            const int ahead = nodeAhead(kerb);
            if (m_nodes[ahead].legs < 3) continue;
            const float width = (float)lanes * L.laneWidth;
            const Vec3 at = lanePoint(kerb, laneLength(kerb)) + laneDir(kerb) * 0.25f;
            const Vec3 inner = at - side * (width - 0.5f * L.laneWidth);
            addStripe(paint, at + side * (L.laneWidth * 0.5f), inner, 0.18f,
                      kPaintWhite, kPaintY);
        }
    }

    m_asphalt = r.createSimpleMesh(road.verts, road.idx);
    m_markings = r.createSimpleMesh(paint.verts, paint.idx);

    // The light itself: a housing on a pole, one per approach.
    SimpleMeshData box;
    MeshBuilder::buildBox(Vec3(0.055f, 1.70f, 0.055f), Vec3(1, 1, 1), box);
    m_poleMesh = r.createSimpleMesh(box.verts, box.idx);
    MeshBuilder::buildBox(Vec3(0.16f, 0.40f, 0.14f), Vec3(1, 1, 1), box);
    m_headMesh = r.createSimpleMesh(box.verts, box.idx);

    return m_asphalt.indexCount > 0;
}

bool RoadNet::reloadShaders(Renderer& r) {
    if (!m_visual) return false;
    std::string error;
    const bool ok = m_visual->reloadShaders(r, error);
    m_lastVisualError = error;
    if (!ok) OutputDebugStringA(error.c_str());
    return ok;
}

void RoadNet::releaseMeshes() {
    if (m_visual) {
        m_visual->release();
        delete m_visual;
        m_visual = nullptr;
    }
    m_asphalt.release();
    m_markings.release();
    m_headMesh.release();
    m_poleMesh.release();
}

// ================================ drawing ====================================
void RoadNet::draw(Renderer& r, bool shadowPass) const {
    if (m_visual) { m_visual->drawSurface(r, shadowPass); return; }
    if (m_asphalt.indexCount == 0) return;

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
        r.setSurface(nullptr);
    }
    r.drawStatic(m_markings, Mat4(), Vec3(1, 1, 1), shadowPass);
}

void RoadNet::drawSignals(Renderer& r, bool shadowPass) const {
    if (m_visual) { m_visual->drawSignals(r, *this, shadowPass); return; }
    if (m_headMesh.indexCount == 0) return;

    for (const SignalHead& h : m_heads) {
        if (!shadowPass) {
            Material m;
            m.roughness = 0.55f;
            m.metallic = 0.7f;
            r.setMaterial(m);
        }
        r.drawStatic(m_poleMesh, matTranslate(Vec3(h.pos.x, 1.70f, h.pos.z)),
                     Vec3(0.13f, 0.13f, 0.14f), shadowPass);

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
            m.emissive = 22.0f;
            r.setMaterial(m);
        }
        r.drawStatic(m_headMesh, matTranslate(Vec3(h.pos.x, 3.55f, h.pos.z)),
                     colour, shadowPass);
    }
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
