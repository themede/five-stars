// =============================================================================
//  WaterRender.cpp - everything in the water engine that touches the renderer:
//  the surface grid, the constants the shaders read, and the spray particles.
//
//  It is a separate file from Water.cpp so that the simulation can be built and
//  tested against nothing but Math.h - see tests/water_swim.cpp.
// =============================================================================
#include "Water.h"
#include "../render/MeshBuilder.h"
#include <cmath>

namespace pm {

// ---------------------------------------------------------------- meshes ----
bool Water::createMeshes(Renderer& r) {
    releaseMeshes();
    SimpleMeshData grid;
    // Resolve wakes close up. Stretch the outer rows cubicly to keep the
    // horizon covered without spending most vertices on distant water.
    MeshBuilder::buildWaterGrid(m_gridStep, 128, .017f, grid);
    for (auto& v : grid.verts) {
        auto stretch = [](float x) {
            const float f = std::max(0.f, std::fabs(x)-18.f) / 39.f;
            return x + std::copysign(480.f*f*f*f, x);
        };
        v.pos.x = stretch(v.pos.x);
        v.pos.z = stretch(v.pos.z);
    }
    m_grid = r.createSimpleMesh(grid.verts, grid.idx);
    if (!m_grid.vb) return false;
    MeshBuilder::buildWaterGrid(1.f,72,0,grid);
    m_offshore = r.createSimpleMesh(grid.verts,grid.idx);
    if (!m_offshore.vb) return false;
    for (unsigned i=0; i<seabed::variants; ++i) {
        seabed::buildTile(i,grid,settings.eelgrass,settings.fish);
        m_bed[i] = r.createSimpleMesh(grid.verts,grid.idx);
        if (!m_bed[i].vb) return false;
    }
    if (settings.fish) {
        seabed::buildShoal(grid);
        m_shoal=r.createSimpleMesh(grid.verts,grid.idx);
        if (!m_shoal.vb) return false;
        seabed::buildRay(grid);
        m_ray=r.createSimpleMesh(grid.verts,grid.idx);
        if (!m_ray.vb) return false;
    }
    if (!m_hasFountain) return true;
    MeshBuilder::buildWaterGrid(.05f, 61, 0, grid);
    // A shared parameterisation for the jet tubes. The vertex shader
    // bends each ring along its ballistic path in the current wind.
    constexpr unsigned sides=8, rows=44;
    for (unsigned jet=0; jet<19; ++jet) {
        const auto start = (uint32_t)grid.verts.size();
        for (unsigned j=0; j<=rows; ++j) for (unsigned k=0; k<sides; ++k) {
            const float a=TWO_PI*float(k)/sides;
            SimpleVertex v;
            v.nrm=Vec3(std::cos(a),0,std::sin(a));
            v.pos=v.nrm*.03f+Vec3(0,1.f+float(j)/rows,0);
            v.col=Vec3(1,1,1);
            v.uv[0]=float(jet);
            grid.verts.push_back(v);
            if (j==rows) continue;
            const auto lo=start+j*sides+k, hi=start+j*sides+(k+1)%sides;
            grid.idx.insert(grid.idx.end(),{lo,hi,lo+sides,hi,hi+sides,lo+sides});
        }
    }
    m_basin = r.createSimpleMesh(grid.verts, grid.idx);
    return m_basin.vb != nullptr;
}

void Water::releaseMeshes() {
    m_grid.release();
    m_basin.release();
    for (auto& mesh : m_bed) mesh.release();
    m_shoal.release();
    m_ray.release();
    m_offshore.release();
}

// Keep all three passes on the same world grid. Each patch sinks below
// the sand in the vertex shader before the CPU stops submitting it.
void Water::renderBed(Renderer& r, const Vec3& eye, bool depth) const {
    constexpr float step = seabed::tileSize;
    constexpr float radius = 36.f;
    if (eye.y > 26.f || shoreDistance(eye.x,eye.z)<-radius) return;
    const int cx = int(std::floor(eye.x/step+.5f));
    const int cz = int(std::floor(eye.z/step+.5f));
    const auto prev = r.material();
    const auto surface = r.surface();
    Material m;
    m.finish = StreetFinish::Seabed;
    m.roughness = .83f;
    r.setSurface(nullptr);
    r.setMaterial(m);
    const bool shadow=depth && !r.inDepthPrepass();
    // Outside the town the collision query still returns an ocean floor.
    // Continue the same profile under the eye with metre-aligned vertices.
    const float half=settings.terrainHalfSize;
    if (!shadow && std::max(std::fabs(eye.x),std::fabs(eye.z))>half-60.f) {
        const Vec3 origin(std::floor(eye.x),0,std::floor(eye.z));
        r.drawStatic(m_offshore,matTranslate(origin),Vec3(1),depth,half);
    }
    for (int z=cz-3; z<=cz+3; ++z) for (int x=cx-3; x<=cx+3; ++x) {
        const Vec3 centre(x*step,0,z*step);
        if (lengthXZ(centre-eye)>radius || shoreDistance(centre.x,centre.z)<-12.f) continue;
        if (!r.visibleBounds(centre-Vec3(10,m_shore.maxDepth+1.f,10),
                             centre+Vec3(10,1,10),shadow)) continue;
        const unsigned key=seabed::tileKey(x,z);
        const auto transform = matFromQuatPos(Quat::rotY(float(key&3u)*HALF_PI),centre);
        r.drawStatic(m_bed[(key>>2)%seabed::variants], transform, Vec3(1), depth);

    }
    // One draw per group, with individual poses shared by all passes.
    // Negative grid amounts index the shoal in CBWater.
    if (m_shoal.vb) for (size_t j=0;j<m_shoals.size();++j) {
        const auto& school=m_shoals[j];
        Vec3 lo=school.fish[0].pos, hi=lo;
        bool nearby=false;
        for (const auto& f:school.fish) {
            lo=minV(lo,f.pos);
            hi=maxV(hi,f.pos);
            nearby|=lengthSq(f.pos-eye)<sq(21.f);
        }
        if (nearby && r.visibleBounds(lo-Vec3(.4f),hi+Vec3(.4f),shadow))
            r.drawStatic(m_shoal,Mat4::identity(),Vec3(1),depth,-1.f-float(j));
    }
    // One circuit per 24 m patch. An approaching diver makes the ray
    // climb out of reach. Banking follows the turn along the ellipse.
    if (m_ray.vb) {
        constexpr float span=step*2;
        const int ix=int(std::floor(eye.x/span+.5f));
        const int iz=int(std::floor((eye.z-6.f)/span+.5f));
        for (int j=iz-1;j<=iz+1;++j) for (int i=ix-1;i<=ix+1;++i) {
            const unsigned key=seabed::tileKey(i,j);
            const float phase=TWO_PI*float(key>>16)/65536.f;
            const float t=m_time*(.174f+.036f*std::sin(phase))+phase;
            const float sn=std::sin(t), cs=std::cos(t);
            Vec3 p(i*span-7.5f*sn,0,j*span+6.f-5.8f*cs);
            if (lengthXZ(eye-p)>21.f) continue;
            const float column=stillDepth(p.x,p.z);
            if (column<3.f) continue;
            const float size=(.81f+.28f*float(key&255u)/255.f)*smoothstep01((column-3.f)/1.25f);
            const Vec3 tangent=normalize(Vec3(-7.5f*cs,0,5.8f*sn));
            const float rise=bedHeight(p.x+tangent.x,p.z+tangent.z)-
                             bedHeight(p.x-tangent.x,p.z-tangent.z);
            p.y=settings.level-column+1.51f+.21f*std::sin(2*t+phase);
            const float avoid=smoothstep01((4.4f-length(m_swimmer-p))/3.6f);
            p.y=std::min(p.y+avoid*1.34f,settings.level-1.15f);
            const float scale=size*smoothstep01((21.f-length(eye-p))/7.f);
            if (scale<.01f || !r.visibleBounds(p-Vec3(2.5f),p+Vec3(2.5f),shadow)) continue;
            const Quat facing=Quat::rotY(std::atan2(tangent.x,tangent.z))
                             *Quat::rotX(-std::atan(.5f*rise))*Quat::rotZ(.12f+.06f*cs);
            r.drawStatic(m_ray,matScale(Vec3(scale))*matFromQuatPos(facing,p),Vec3(1),depth);
        }
    }
    r.setMaterial(prev);
    r.setSurface(surface);
}

// ------------------------------------------------------------- constants ----
WaterConstants Water::constants() const {
    WaterConstants c;
    c.params[0] = settings.level;
    c.params[1] = m_time;
    c.params[2] = m_camSub;
    c.params[3] = (float)m_waveCount;

    c.params2[0] = settings.gravity;
    c.params2[1] = settings.breakRatio;
    c.params2[2] = swashRunUp();
    c.params2[3] = settings.rainRipple;

    // Clear sea water: it scatters blue-green back out and swallows red within
    // a couple of metres. The extinction figures are the real ones, per metre.
    c.tint[0] = 0.016f; c.tint[1] = 0.078f; c.tint[2] = 0.105f;
    c.tint[3] = 0.055f;                       // surface roughness - all but a mirror
    c.absorb[0] = 0.45f; c.absorb[1] = 0.09f; c.absorb[2] = 0.035f;
    c.absorb[3] = 1.0f;                       // foam amount

    c.shore[0] = m_shore.normal.x; c.shore[1] = m_shore.normal.z;
    c.shore[2] = m_shore.distance; c.shore[3] = m_shore.maxDepth;
    c.shoreB[0] = m_shore.slopeLen; c.shoreB[1] = m_shore.wobbleAmp;
    c.shoreB[2] = m_shore.wobbleLen; c.shoreB[3] = m_shore.ripple;

    if (m_hasFountain) {
        c.basin[0]=m_fountain.x; c.basin[1]=m_fountain.z;
        c.basin[2]=m_fountain.y+kPoolHeight; c.basin[3]=kPoolRadius;
    }
    c.drift[0] = m_drift.x; c.drift[1] = m_drift.z;
    c.drift[2] = std::sin(m_windDir); c.drift[3] = std::cos(m_windDir);
    c.surf[0] = m_surfPhase;
    c.surf[1] = significantHeight();
    c.surf[2] = settings.currentSpeed;
    c.surf[3] = float(m_rippleCount);
    c.swimmer[0]=m_swimmer.x; c.swimmer[1]=m_swimmer.y;
    c.swimmer[2]=m_swimmer.z; c.swimmer[3]=m_swimmerYaw;
    int idx=0;
    for (const auto& school:m_shoals) for (const auto& f:school.fish) {
        const Vec3 p=f.pos+f.velocity*m_fishClock;
        const float size=smoothstep01((21.f-length(p-m_camera))/5.f)
                        *smoothstep01((stillDepth(p.x,p.z)-1.94f)/.93f);
        const Vec3 dir=normalizeSafe(f.velocity,Vec3(0,0,1));
        float* a=c.fishPose[idx++];
        float* b=c.fishPose[idx++];
        a[0]=p.x; a[1]=p.y; a[2]=p.z; a[3]=size;
        b[0]=dir.x; b[1]=dir.y; b[2]=dir.z; b[3]=f.beat;
    }
    for (int i=0; i<m_rippleCount; ++i) {
        const auto& r = m_ripples[i];
        c.impulses[i][0]=r.x; c.impulses[i][1]=r.z;
        c.impulses[i][2]=r.age; c.impulses[i][3]=r.amp;
        c.wakes[i][0]=r.dirX; c.wakes[i][1]=r.dirZ;
        c.wakes[i][2]=r.spread; c.wakes[i][3]=r.width;
        const float reach = r.spread > 0.f ? 1.4f+r.age*r.spread+2.6f*r.width : 1.32f+r.age*1.65f;
        float* b = c.wakeBounds;
        b[0] = i ? std::min(b[0],r.x-reach) : r.x-reach;
        b[1] = i ? std::min(b[1],r.z-reach) : r.z-reach;
        b[2] = i ? std::max(b[2],r.x+reach) : r.x+reach;
        b[3] = i ? std::max(b[3],r.z+reach) : r.z+reach;
    }
    for (int i = 0; i < kMaxWaves; ++i) {
        const bool live = i < m_waveCount;
        const GerstnerWave& w = m_waves[live ? i : 0];
        c.waveA[i][0] = live ? w.dirX : 0.0f;
        c.waveA[i][1] = live ? w.dirZ : 1.0f;
        c.waveA[i][2] = live ? w.amp : 0.0f;
        c.waveA[i][3] = live ? w.k : 1.0f;
        c.waveB[i][0] = live ? w.omega : 1.0f;
        c.waveB[i][1] = live ? w.phase : 0.0f;
        c.waveB[i][2] = live ? w.steep : 0.0f;
        c.waveB[i][3] = 0.0f;
    }
    return c;
}

// ------------------------------------------------------------- particles ----
void Water::buildParticleVerts(std::vector<ParticleVertex>& out) const {
    out.clear();
    out.reserve(m_parts.size());
    for (const WaterParticle& p : m_parts) {
        const float t = saturate(p.life / std::max(p.maxLife, 1e-4f));
        ParticleVertex v;
        v.pos = p.pos;
        v.vel = p.vel * 0.02f;               // the particle shader wants a streak
        v.size = p.size;
        v.kind = (float)(int)p.kind;
        v.rnd = p.rnd;

        switch (p.kind) {
        case WKind::Spray:
            // Droplets are thrown, seen, and gone: they fade only at the very end.
            v.alpha = 0.85f * saturate((1.0f - t) * 3.0f);
            break;
        case WKind::Bubble:
            v.alpha = 0.55f * saturate((1.0f - t) * 4.0f) * saturate(t * 8.0f);
            break;
        case WKind::Silt:
            if (m_camSub<=0) continue;
            v.alpha=.39f*m_camSub*smoothstep01(t*8)*sq(1-t)*saturate(length(p.pos-m_camera)*2);
            break;
        default:
            // Foam fades slowly and spreads while it does - that is what makes a
            // wake read as something the water is dissolving rather than as a
            // sprite switching off.
            v.alpha = 0.45f * (1.0f - t) * (1.0f - t);
            break;
        }
        out.push_back(v);
    }
}

// A steady train of ballistic drops, independent of simulation frame rate.
// Generate only the visible part of each flight, no post-impact teleport.
void Water::appendFountainSpray(std::vector<ParticleVertex>& out) const {
    const float dist = length(m_camera-m_fountain);
    if (!m_hasFountain || dist > 55.f) return;
    const float fade=saturate((55.f-dist)/20.f);
    const Vec3 drift(std::sin(m_windDirTarget),0,std::cos(m_windDirTarget));
    for (int k=0; k<540; ++k) {
        const float a = k*2.3999632f;
        const float rnd = wrap01(k*.618034f);
        const bool impact=k<300;
        const float lifetime=impact?.23f:1.46f;
        const float t=wrap01(m_time/lifetime + k*.38117f)*lifetime;
        const Vec3 dir(std::cos(a),0,std::sin(a));
        const float angle=(k%12)*TWO_PI/12;
        const Vec3 origin=impact ? Vec3(std::cos(angle),0,std::sin(angle))*1.62f : Vec3();
        const Vec3 v=dir*(.35f+1.02f*rnd)+Vec3(0,impact?.45f+1.1f*rnd:5.15f+1.53f*rnd,0);
        const Vec3 disp=origin+v*t+Vec3(0,(impact?kPoolHeight:.65f)-4.905f*t*t,0)
                       +drift*(std::min(12.f,m_windTarget)*.012f*t*t);
        if (disp.y < kPoolHeight) continue;
        ParticleVertex p = {};
        p.pos=m_fountain+disp;
        p.vel=(v-Vec3(0,9.81f*t,0))*.012f;
        p.rnd=rnd;
        p.size=(.006f+.010f*rnd)*(impact?.85f:1.f);
        p.alpha=fade*(.46f+.47f*rnd);
        p.kind=float(WKind::Spray);
        out.push_back(p);
    }
}

void Water::renderSurface(Renderer& r, const Vec3& camPos) const {
    if (!m_grid.vb || m_waveCount <= 0) return;
    const bool pool = m_basin.vb && lengthSq(camPos-m_fountain) < 95.f*95.f;
    r.drawWater(m_grid, camPos, m_gridStep, pool ? &m_basin : nullptr);
}

void Water::render(Renderer& r) const {
    buildParticleVerts(m_scratch);
    appendFountainSpray(m_scratch);
    if (m_camSub > .01f) {
        // Suspended flecks are fixed in a slowly drifting 3D field. Wrap
        // beyond the fade radius so moving the camera reveals new particles.
        uint32_t seed=0xb301u;
        auto offset = [&seed]() {
            seed=seed*1664525u+1013904223u;
            return float(seed>>8)*(14.f/16777216.f);
        };
        for (int j=0; j<1320; ++j) {
            const float x=offset(), z=offset(), y=offset(), rnd=offset()/14.f;
            const float drift=.12f+.21f*rnd;
            Vec3 d(std::remainder(x-m_camera.x+drift*m_drift.x,14.f),
                   std::remainder(y-m_camera.y+.10f*std::sin(x+m_time),14.f),
                   std::remainder(z-m_camera.z+drift*m_drift.z,14.f));
            if (lengthSq(d)>46.f || m_camera.y+d.y > settings.level-.10f) continue;
            ParticleVertex v={};
            v.pos=m_camera+d;
            v.rnd=rnd;
            v.kind=3.f;
            v.size=.003f+.009f*rnd;
            v.alpha=m_camSub*.46f*saturate((6.8f-length(d))*.48f)*saturate(length(d)-.38f);
            m_scratch.push_back(v);
        }
    }
    if (!m_scratch.empty()) r.drawParticles(m_scratch);
}

// ------------------------------------------------------------------ debug ----
void Water::debugDraw(Renderer& r) const {
    const Vec3 n = m_shore.normal;
    const Vec3 t(n.z, 0.0f, -n.x);

    // The water line and the contours the waves refract against, so the shape of
    // the basin can be seen without swimming it.
    for (int c = 0; c < 4; ++c) {
        const float wantDepth = (float)c * 1.5f;      // 0, 1.5, 3, 4.5 m
        const Vec3 col = (c == 0) ? Vec3(0.2f, 1.0f, 0.9f) : Vec3(0.15f, 0.45f, 0.75f);
        Vec3 prev;
        bool have = false;
        for (int i = -30; i <= 30; ++i) {
            const float along = (float)i * 2.5f;
            // Walk out from the shore until the bed is deep enough.
            float d = 0.0f;
            for (int s = 0; s < 64; ++s) {
                const Vec3 p = t * along + n * (m_shore.distance + (float)s * 1.5f);
                if (stillDepth(p.x, p.z) >= wantDepth) { d = m_shore.distance + (float)s * 1.5f; break; }
            }
            if (d <= 0.0f) { have = false; continue; }
            const Vec3 p = t * along + n * d;
            const Vec3 q(p.x, heightAt(p.x, p.z) + 0.03f, p.z);
            if (have) r.line(prev, q, col, 0.8f);
            prev = q; have = true;
        }
    }

    // The wave set: one arrow per component, length by amplitude.
    const Vec3 o = t * 0.0f + n * (m_shore.distance + 12.0f);
    const Vec3 base(o.x, settings.level + 1.5f, o.z);
    for (int i = 0; i < m_waveCount; ++i) {
        const GerstnerWave& w = m_waves[i];
        r.line(base, base + Vec3(w.dirX, 0.0f, w.dirZ) * (2.0f + w.amp * 12.0f),
               Vec3(1.0f, 0.85f, 0.25f), 0.9f);
    }
}

} // namespace pm
