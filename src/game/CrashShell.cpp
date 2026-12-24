// =============================================================================
//  CrashShell.cpp - see CrashShell.h.
// =============================================================================
#include "CrashShell.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace pm {

namespace {
constexpr size_t kMostCrumbs = 700;

// The same crumbs from the same pane every time.
float chance(uint32_t& s) { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.0f; }
}

void CrashShell::build(const CarHybrid& car, const CarParts& parts, const Vec3& paint) {
    release();
    m_car = &car;
    m_parts = &parts;
    shell.build(car.def, paint);
    shell.bind(car.asBuilt(), car.lat, car.factory());
    m_poses = 0;
    restored();
}

void CrashShell::restored() {
    m_fresh = true;
    m_crumbs.clear();
    m_oldest = 0;
    m_crumbsMoved = true;
    m_off.clear();
    shell.polish();
}

float CrashShell::lift(int part) const {
    const SoftBody* b = m_parts ? m_parts->piece(part) : nullptr;
    for (const Off& o : m_off) if (b && o.body == b) return o.lift;
    return 0.0f;
}

void CrashShell::follow(float dt) {
    if (!m_car) return;
    const auto t0 = std::chrono::high_resolution_clock::now();
    const CarHybrid& h = *m_car;
    const Vec3 c = h.car.position();
    const Quat q = h.car.rotation(), back = conjugate(q);
    m_toWorld = matFromQuatPos(q, c);

    // Beams only tear and glass only breaks, unless the car has been mended.
    const int torn = h.body.brokenBeams();
    int left = m_parts->pieceCount();
    for (int k = 0; k < h.lat.wheels; ++k) left += m_parts->wheelBody(k) >= 0;
    if (torn < m_torn || left < m_left) restored();
    for (size_t p = 0; p < m_glass.size(); ++p) if (m_parts->glass((int)p) < m_glass[p]) restored();
    const bool fresh = m_fresh;
    m_fresh = false;

    const int n = h.body.nodeCount();
    m_x.resize((size_t)n);
    for (int i = 0; i < n; ++i) m_x[(size_t)i] = rotate(back, m_parts->nodePos(i) - c);
    if (fresh) {
        shell.mended(h.asBuilt());
        m_glass.assign(h.def.parts.size(), GlassState::Whole);
        for (size_t p = 0; p < h.def.parts.size(); ++p) { shell.show((int)p, true); shell.crack((int)p, nullptr); }
    }
    if (fresh || torn != m_torn || left != m_left) {
        std::vector<int> ofGroup(h.lat.groups.size(), 0);
        for (size_t p = 0; p < h.def.parts.size() && p < h.lat.groupOfPart.size(); ++p) {
            const SoftBody* b = m_parts->piece((int)p);
            const int g = h.lat.groupOfPart[p];
            if (!b || g < 0) continue;
            size_t k = 0;
            while (k < m_off.size() && m_off[k].body != b) ++k;
            if (k == m_off.size()) m_off.push_back({ b, 0.0f });
            ofGroup[(size_t)g] = 1 + (int)k;
        }
        for (int k = 0; k < h.lat.wheels; ++k) if (m_parts->wheelBody(k) >= 0 && h.lat.wheelGroup[k] >= 0) ofGroup[(size_t)h.lat.wheelGroup[k]] = -1 - k;
        m_home.resize((size_t)n);
        for (int i = 0; i < n; ++i) m_home[(size_t)i] = ofGroup[(size_t)h.body.ngroup[(size_t)i]];
        shell.torn(h.body, &m_home);
        m_torn = torn;
        m_left = left;
        m_settle = 2;
    }

    const Vec3 up = rotate(back, Vec3(0, 1, 0));
    if (!m_off.empty()) for (int i = 0; i < n; ++i) if (m_home[(size_t)i] > 0) m_x[(size_t)i] += up * m_off[(size_t)m_home[(size_t)i] - 1].lift;

    for (int k = 0; k < h.lat.wheels; ++k) {
        const int b = m_parts->wheelBody(k);
        if (b < 0) {
            const WheelState& w = h.car.wheel(k);
            shell.wheel(k, back * w.rot, rotate(back, w.pos - c));
            continue;
        }
        const RigidBody& r = h.world()->rigids().body(b);
        // The disc's middle is where its outer hub node was.
        const Vec3 middle = h.def.toBody(shell.slots()[h.def.parts.size() + (size_t)k].origin) - h.factory()[(size_t)h.lat.hubOut[k]];
        shell.wheel(k, back * r.q, rotate(back, r.toWorld(middle) - c));
    }

    // Half a millimetre is not seen, and a car standing still is never quite
    // still in a float a kilometre from the middle of the map. While it rocks
    // on its bent springs three will do: where it ends is drawn exactly.
    const float seen = !fresh && h.latticeAwake() ? 0.003f : 0.0005f;
    float moved = fresh ? 1.0f : 0.0f;
    for (size_t i = 0; i < m_posed.size() && moved < seen; ++i) moved = std::max(moved, length(m_x[i] - m_posed[i]));
    if (moved >= seen || m_posed.size() != m_x.size()) m_settle = 2;
    if (m_settle > 0) {
        --m_settle;
        shell.pose(m_x, !fresh);
        // Not lived through, a part may lie any way round: from as built its
        // nodes take a few goes to find how they are turned.
        if (fresh) for (int k = 0; k < 6; ++k) shell.pose(m_x);
        m_unrested = true;
        m_still = 0;
        m_posed = m_x;
        ++m_poses;
        for (Off& o : m_off) layOut(o);
    }
    // It is over when the lattice sleeps, or if it will not, when nothing has
    // stirred for a tenth of a second: not at every pause in a crash.
    if (m_unrested && m_settle == 0 && (!h.latticeAwake() || fresh || ++m_still > 6)) { shell.rest(); m_unrested = false; }
    look(!fresh);
    // Emptied since, and perhaps filled again: all of it is new.
    if (m_heard > h.events.size() || (m_heard && (h.events[m_heard - 1].value != m_last.value || length(h.events[m_heard - 1].point - m_last.point) > 0.0f))) m_heard = 0;
    for (; m_heard < h.events.size(); ++m_heard) tell(m_last = h.events[m_heard]);
    shell.layScratches(2);
    fall(dt);
    m_ms = std::chrono::duration<float, std::milli>(std::chrono::high_resolution_clock::now() - t0).count();
}

// Joules over metres are the newtons it was rubbed with. Three thousand, a
// quarter of a car's weight on one place, go down to the metal.
void CrashShell::tell(const CrashEvent& e) {
    const float slid = length(e.dir);
    if (!m_car || e.type != CrashEventType::Scrape || slid < 0.005f) return;
    const Quat back = conjugate(m_car->car.rotation());
    const float press = saturate(std::sqrt(e.value / slid / 3000.0f));
    Vec3 at = rotate(back, e.point - m_car->car.position());
    if (e.index >= 0 && e.index < (int)m_home.size() && m_home[(size_t)e.index] > 0) at += rotate(back, Vec3(0, 1, 0)) * m_off[(size_t)m_home[(size_t)e.index] - 1].lift;
    shell.scratch(at, rotate(back, e.dir), 0.04f + 0.22f * press, press, e.index);
}

void CrashShell::look(bool lived) {
    const std::vector<PartDef>& parts = m_car->def.parts;
    for (size_t p = 0; p < parts.size(); ++p) {
        const PartKind k = parts[p].kind;
        if (k == PartKind::HeadLamp || k == PartKind::TailLamp || k == PartKind::Indicator) {
            // Broken, the lens is mostly gone and what is left is the dark behind it.
            if (m_parts->lampBroken((int)p)) { shell.light((int)p, 0.0f, 0.12f); continue; }
            // Off the car it is off its wires.
            const bool wired = m_parts->state((int)p) != PartState::Off;
            const float glow = !wired || k == PartKind::Indicator ? 0.0f : k == PartKind::HeadLamp ? (m_on ? 6.0f : 0.0f) : m_brake ? 5.0f : m_on ? 1.5f : 0.0f;
            shell.light((int)p, glow);
            continue;
        }
        const GlassState g = m_parts->glass((int)p);
        if (g == m_glass[p]) continue;
        m_glass[p] = g;
        if (g == GlassState::Burst) {
            if (lived) spill((int)p);
            shell.show((int)p, false);
        } else if (g == GlassState::Cracked) {
            // Nobody says where it was struck: out from the corner of it that
            // has moved most, which is where its frame let it down.
            Vec3 from;
            float most = -1.0f;
            for (int i = 0; i < shell.pieceCount(); ++i) {
                if (shell.piece(i).slot != (int)p) continue;
                const std::vector<SimpleVertex>&v0 = shell.piece(i).mesh.verts, &v = shell.verts(i);
                for (size_t j = 0; j < v0.size(); ++j) {
                    const float d = length(v[j].pos - v0[j].pos);
                    if (d > most + 0.002f) { most = d; from = v0[j].pos; }
                }
            }
            // A little in from the very corner.
            if (most > 0.01f) from = from + (m_car->def.toBody(parts[p].center) - from) * 0.25f;
            else from = m_car->def.toBody(parts[p].center) + rotate(parts[p].rot, parts[p].half * Vec3(0.35f, 0.2f, 0.0f));
            shell.crack((int)p, &from);
            m_settle = std::max(m_settle, 1);     // the cracks have yet to be bent like the pane
        }
    }
}

// To the world a part that came off is its nodes, and those are its outer face:
// lying on its back a door would be a skin on the road with the rest of it
// underneath. So it is drawn up out of whatever it is on by as far as it is
// seen to be in it; the next pose has it.
void CrashShell::layOut(Off& o) {
    const float was = o.lift;
    Vec3 mid;
    for (int i = 0; i < o.body->nodeCount(); ++i) mid += o.body->pos(i) / (float)o.body->nodeCount();
    SurfaceHit hit;
    float in = -was;                      // off the ground altogether, it is where its nodes are
    if (m_car->world() && m_car->world()->statics().raycast(mid + Vec3(0, 0.5f, 0), mid - Vec3(0, 1.0f, 0), hit) && hit.normal.y > 0.5f) {
        const Vec3 on = hit.point + hit.normal * hit.depth;      // a ray stops a little inside
        for (int i = 0; i < shell.pieceCount(); ++i) {
            const int s = shell.piece(i).slot;
            if (!shell.visible(i) || shell.slots()[(size_t)s].part < 0 || m_parts->piece(s) != o.body) continue;
            const Mat4 at = shell.matrix(i) * m_toWorld;
            for (const SimpleVertex& v : shell.verts(i)) in = std::max(in, dot(on - transformPoint(at, v.pos), hit.normal) / hit.normal.y);
        }
    }
    o.lift = std::max(was + in, 0.0f);
    if (std::fabs(o.lift - was) > 0.001f) m_settle = std::max(m_settle, 1);
}

// Tempered glass goes to crumbs all at once, each on with the speed the pane had.
void CrashShell::spill(int slot) {
    const CarHybrid& h = *m_car;
    uint32_t seed = 77u + (uint32_t)slot * 131u;
    if (m_crumbs.empty()) m_crumbsAt = h.car.position();
    for (int i = 0; i < shell.pieceCount(); ++i) {
        const ShellPiece& p = shell.piece(i);
        if (p.slot != slot || p.look != ShellLook::Glass || p.crack) continue;
        const std::vector<SimpleVertex>& v = shell.verts(i);
        const Mat4 at = shell.matrix(i) * m_toWorld;
        const SoftBody* piece = m_parts->piece(slot);
        for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3) {
            const Vec3 a = transformPoint(at, v[p.mesh.idx[t]].pos), b = transformPoint(at, v[p.mesh.idx[t + 1]].pos), c = transformPoint(at, v[p.mesh.idx[t + 2]].pos);
            // Two faces: half as many off each.
            float count = 130.0f * 0.5f * length(cross(b - a, c - a));
            const Vec3 n = normalizeSafe(cross(b - a, c - a), Vec3(0, 1, 0));
            for (; count > chance(seed); count -= 1.0f) {
                float s = chance(seed), r = chance(seed);
                if (s + r > 1.0f) { s = 1.0f - s; r = 1.0f - r; }
                Crumb k;
                k.x = a + (b - a) * s + (c - a) * r;
                k.v = piece ? piece->v[0] : h.car.velocity() + cross(h.car.angularVel(), k.x - h.car.position());
                k.v += n * (0.2f + 1.0f * chance(seed)) + Vec3(chance(seed) - 0.5f, chance(seed) - 0.3f, chance(seed) - 0.5f) * 1.4f;
                k.w = Vec3(chance(seed) - 0.5f, chance(seed) - 0.5f, chance(seed) - 0.5f) * 40.0f;
                k.size = 0.006f + 0.008f * chance(seed) * chance(seed);
                if (m_crumbs.size() < kMostCrumbs) m_crumbs.push_back(k);
                else { m_crumbs[m_oldest] = k; m_oldest = (m_oldest + 1) % kMostCrumbs; }
            }
        }
    }
}

void CrashShell::fall(float dt) {
    bool any = m_crumbsMoved;
    m_crumbsMoved = false;
    const PhysWorld* w = m_car->world();
    for (Crumb& k : m_crumbs) {
        if (k.still || dt <= 0.0f) continue;
        any = true;
        k.v += (w ? w->gravity : Vec3(0, -9.81f, 0)) * dt;
        k.v = k.v * (1.0f - std::min(0.35f * dt, 1.0f));
        const Vec3 to = k.x + k.v * dt;
        const float s = length(k.w);
        if (s > 1.0e-3f) k.q = normalize(Quat::axisAngle(k.w / s, s * dt) * k.q);
        SurfaceHit hit;
        if (!w || !w->statics().raycast(k.x, to, hit)) { k.x = to; if (k.x.y < -200.0f) k.still = true; continue; }
        const float in = dot(k.v, hit.normal);
        k.x = hit.point + hit.normal * (hit.depth + 0.35f * k.size);
        const Vec3 along = k.v - hit.normal * in;
        k.v = along * 0.55f - hit.normal * (0.22f * in);
        k.w = k.w * 0.5f;
        if (hit.normal.y < 0.6f || length(k.v) > 0.35f) continue;
        // On one of its flats.
        k.still = true;
        const Vec3 up = rotate(k.q, Vec3(0, 1, 0));
        k.q = normalize(fromTo(up, hit.normal * (dot(up, hit.normal) < 0.0f ? -1.0f : 1.0f)) * k.q);
    }
    if (!any) return;
    m_crumbsMoved = true;                 // to be sent, below in upload()
    m_crumbMesh.verts.clear();
    m_crumbMesh.idx.clear();
    for (const Crumb& k : m_crumbs) {
        const Vec3 x = rotate(k.q, Vec3(k.size, 0, 0)), y = rotate(k.q, Vec3(0, 0.35f * k.size, 0)), z = rotate(k.q, Vec3(0, 0, 0.8f * k.size));
        for (int f = 0; f < 6; ++f) {
            const Vec3 &a = f < 2 ? y : f < 4 ? x : z, &b = f < 2 ? z : f < 4 ? y : x, &c = f < 2 ? x : f < 4 ? z : y;
            const float s = f & 1 ? -1.0f : 1.0f;
            const uint32_t base = (uint32_t)m_crumbMesh.verts.size();
            for (int i = 0; i < 4; ++i) {
                SimpleVertex v;
                v.pos = k.x - m_crumbsAt + a * s + b * (i == 1 || i == 2 ? 1.0f : -1.0f) + c * (i >= 2 ? 1.0f : -1.0f);
                v.nrm = normalizeSafe(a * s, Vec3(0, 1, 0));
                v.col = Vec3(0.50f, 0.62f, 0.58f);
                v.uv[0] = v.uv[1] = 0.0f;
                v.tan[0] = v.tan[3] = 127; v.tan[1] = v.tan[2] = 0;
                m_crumbMesh.verts.push_back(v);
            }
            for (uint32_t i : { 0u, 1u, 2u, 0u, 2u, 3u }) m_crumbMesh.idx.push_back(base + i);
        }
    }
}

// ------------------------------------------------------------------- GPU ---
void CrashShell::upload(Renderer& gfx) {
    shell.upload(gfx);
    if (!m_crumbsMoved) return;
    gfx.updateDynamicMesh(m_crumbGpu, m_crumbMesh.verts, m_crumbMesh.idx);
    m_crumbsMoved = false;
}

void CrashShell::draw(Renderer& gfx, const Vec3& tint, bool shadow) const {
    shell.draw(gfx, m_toWorld, tint, shadow);
    if (shadow || !m_crumbGpu.indexCount) return;     // a centimetre throws no shadow the map can hold
    gfx.setMaterial(shellMaterial(ShellLook::Glass));
    gfx.drawStatic(m_crumbGpu, matTranslate(m_crumbsAt), Vec3(1, 1, 1), false);
}

void CrashShell::release() {
    shell.release();
    m_crumbGpu.release();
}

} // namespace pm
