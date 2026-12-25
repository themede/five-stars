#include "CarRain.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// Must match CBCarRain in shaders/car_rain.hlsl.
struct CBCarRain {
    Mat4  toCar, toWorld;
    float how[4];               // x wetness, y rain, z spray, w 0 paint 1 glass 2 a wiper
    float flow[4];              // x run down, y run back, z the air's share, w seed
    float box[4];               // x road, y 1 = has a windscreen, z its half width, w its height
    float foot[4], up[4], out[4];
    float arm[2][4];            // pivot across and up, inner and outer reach
    float sweep[4];             // x angle at rest, y how far it turns, z s into the cycle, w s the sweep takes
    float clock[4];             // x cycle, y s they have been going, z s since they stopped
};

const float kRest = 0.07f, kTurn = 1.42f;       // rad, from straight across

void arms(const Windscreen& s, float a[2][4]) {
    const float reach = std::min(0.93f * s.height, 0.86f * s.half);
    const float at[2] = { -0.84f * s.half, 0.06f * s.half };
    for (int i = 0; i < 2; ++i) {
        a[i][0] = at[i]; a[i][1] = 0.015f;
        a[i][2] = 0.24f * reach; a[i][3] = reach;
    }
}

} // namespace

// ================================ the screen ==================================
void Windscreen::fit(const std::vector<SimpleVertex>& v, const std::vector<uint32_t>& idx) {
    *this = Windscreen();
    if (v.size() < 4) return;
    float w = 0.0f, y0 = 1e9f, y1 = -1e9f;
    for (const SimpleVertex& p : v) { w = std::max(w, std::fabs(p.pos.x)); y0 = std::min(y0, p.pos.y); y1 = std::max(y1, p.pos.y); }
    // The middle of the lower and of the upper edge, from the vertices nearest them.
    auto edge = [&](float y) {
        Vec3 sum; float n = 0.0f;
        for (const SimpleVertex& p : v) {
            const float q = std::exp(-sq((p.pos.y - y) / 0.04f) - sq(p.pos.x / (0.35f * std::max(w, 0.1f))));
            sum += p.pos * q; n += q;
        }
        return n > 1e-6f ? sum * (1.0f / n) : Vec3();
    };
    foot = edge(y0); foot.x = 0.0f;
    Vec3 head = edge(y1); head.x = 0.0f;
    height = length(head - foot);
    if (w < 0.3f || height < 0.2f || height > 2.5f) return;
    up = (head - foot) * (1.0f / height);
    out = Vec3(0.0f, up.z, -up.y);
    if (out.y < 0.0f || out.z < 0.0f) out = out * -1.0f;
    half = w;
    for (int j = 0; j < kY; ++j)
        for (int i = 0; i < kX; ++i) {
            const float x = lerpf(-half, half, (float)i / (kX - 1)), y = height * (float)j / (kY - 1);
            float near2 = 1e9f, h = 0.0f, best = -1e9f;
            for (size_t t = 0; t + 2 < idx.size(); t += 3) {
                float px[3], py[3], pz[3];
                for (int k = 0; k < 3; ++k) {
                    const Vec3 d = v[idx[t + k]].pos - foot;
                    px[k] = d.x; py[k] = dot(d, up); pz[k] = dot(d, out);
                    const float r2 = sq(px[k] - x) + sq(py[k] - y);
                    if (r2 < near2) { near2 = r2; h = pz[k]; }
                }
                const float area = (px[1] - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (py[1] - py[0]);
                if (std::fabs(area) < 1e-9f) continue;
                const float a = ((px[1] - x) * (py[2] - y) - (px[2] - x) * (py[1] - y)) / area;
                const float b = ((px[2] - x) * (py[0] - y) - (px[0] - x) * (py[2] - y)) / area;
                if (a < -1e-3f || b < -1e-3f || a + b > 1.001f) continue;
                best = std::max(best, a * pz[0] + b * pz[1] + (1.0f - a - b) * pz[2]);
            }
            bulge[j][i] = best > -1e8f ? best : h;
        }
    ok = true;
}

float Windscreen::at(float x, float y) const {
    const float u = clampf((x + half) / (2.0f * half), 0.0f, 1.0f) * (kX - 1), v = clampf(y / height, 0.0f, 1.0f) * (kY - 1);
    const int i = std::min((int)u, kX - 2), j = std::min((int)v, kY - 2);
    return lerpf(lerpf(bulge[j][i], bulge[j][i + 1], u - (float)i), lerpf(bulge[j + 1][i], bulge[j + 1][i + 1], u - (float)i), v - (float)j);
}

// ================================= the layer ==================================
bool CarRain::init(Renderer& r) {
    release();
    if (m_prog < 0) {
        ShaderProgramDesc d;
        d.file = L"car_rain.hlsl";
        d.vsScene = "VSRain"; d.psScene = "PSRain";
        d.vsPrepass = d.psPrepass = d.vsShadow = nullptr;
        d.twoSided = true;
        m_prog = r.registerProgram(d);
        if (m_prog < 0) return false;
    }
    m_cb = r.device()->createConstantBuffer(sizeof(CBCarRain));
    return m_cb != nullptr;
}

void CarRain::release() {
    if (m_cb) { m_cb->release(); m_cb = nullptr; }
    m_cars.clear(); m_items.clear();
}

bool CarRain::begin(const Car& c, const Vec3& eye, const Renderer& r) {
    const Vec3 at = transformPoint(c.toWorld, Vec3());
    if (!m_cb || length(at - eye) > 48.0f || !r.visible(at, 3.5f)) return false;
    m_cars.push_back(c);
    return true;
}

void CarRain::add(const GpuMesh& m, bool glass, const Mat4& toCar) {
    if (m.indexCount && !m_cars.empty()) m_items.push_back({ &m, toCar, (int)m_cars.size() - 1, glass });
}

// Two arms and their rubbers, laid on the glass at the angle of the moment.
void CarRain::blades(const Car& c, std::vector<SimpleVertex>& out) const {
    const Windscreen& s = *c.screen;
    float a[2][4];
    arms(s, a);
    const float t = kRest + kTurn * c.water.swing(), ct = std::cos(t), st = std::sin(t);
    auto quad = [&](const Vec3& p, const Vec3& q, const Vec3& u, const Vec3& v) {
        const Vec3 n = normalizeSafe(cross(q - p, v - p), s.out);
        const Vec3 k[6] = { p, q, u, p, u, v };
        for (const Vec3& x : k) { SimpleVertex w; w.pos = x; w.nrm = n; w.col = Vec3(1, 1, 1); out.push_back(w); }
    };
    // A bar from r0 to r1 along the arm, `off` beside it.
    auto bar = [&](int i, float r0, float r1, float wide0, float wide1, float low, float high) {
        const int n = 7;
        Vec3 was[4];
        for (int k = 0; k <= n; ++k) {
            const float f = (float)k / n, r = lerpf(r0, r1, f), w = 0.5f * lerpf(wide0, wide1, f);
            const float x = a[i][0] + ct * r, y = a[i][1] + st * r;
            const Vec3 now[4] = { s.point(x + st * w, y - ct * w, low),  s.point(x - st * w, y + ct * w, low),
                                  s.point(x - st * w, y + ct * w, high), s.point(x + st * w, y - ct * w, high) };
            if (k) for (int e = 0; e < 4; ++e) quad(was[e], now[e], now[(e + 1) & 3], was[(e + 1) & 3]);
            std::copy(now, now + 4, was);
        }
    };
    for (int i = 0; i < 2; ++i) {
        bar(i, a[i][2], a[i][3], 0.013f, 0.011f, 0.004f, 0.021f);                                    // the rubber
        bar(i, 0.0f, 0.5f * (a[i][2] + a[i][3]), 0.026f, 0.012f, 0.022f, 0.030f);                    // the arm
    }
}

void CarRain::draw(Renderer& r, float wet, float rain) {
    if (!m_items.empty() && m_cb && r.bindProgram(m_prog)) {
        gpu::Device* dev = r.device();
        dev->setBlend(gpu::Blend::Alpha);
        gpu::DepthState look; look.write = false;
        dev->setDepth(look);
        dev->setCB(11, m_cb);
        auto fill = [&](const Car& c, const Mat4& toCar, float kind) {
            CBCarRain b = {};
            const BodyWater& w = c.water;
            b.toCar = toCar; b.toWorld = c.toWorld;
            b.how[0] = wet; b.how[1] = rain; b.how[2] = w.spray; b.how[3] = kind;
            b.flow[0] = std::fmod(w.down, 512.0f); b.flow[1] = std::fmod(w.back, 512.0f); b.flow[2] = w.air; b.flow[3] = c.seed;
            b.box[0] = c.ground;
            if (c.screen && c.screen->ok) {
                const Windscreen& s = *c.screen;
                b.box[1] = 1.0f; b.box[2] = s.half; b.box[3] = s.height;
                const Vec3 v[3] = { s.foot, s.up, s.out };
                float* to[3] = { b.foot, b.up, b.out };
                for (int i = 0; i < 3; ++i) { to[i][0] = v[i].x; to[i][1] = v[i].y; to[i][2] = v[i].z; }
                arms(s, b.arm);
                b.sweep[0] = kRest; b.sweep[1] = kTurn; b.sweep[2] = w.wiper; b.sweep[3] = BodyWater::kSweep;
                b.clock[0] = w.cycle; b.clock[1] = w.wiped; b.clock[2] = w.idle;
            }
            m_cb->update(&b, sizeof(b));
        };
        for (const Item& i : m_items) {
            fill(m_cars[(size_t)i.car], i.toCar, i.glass ? 1.0f : 0.0f);
            dev->setVertexBuffer(i.mesh->vb, i.mesh->stride);
            dev->setIndexBuffer(i.mesh->ib);
            dev->drawIndexed(i.mesh->indexCount);
        }
        std::vector<SimpleVertex> v;
        for (const Car& c : m_cars) {
            if (!c.screen || !c.screen->ok) continue;
            v.clear();
            blades(c, v);
            fill(c, Mat4::identity(), 2.0f);
            dev->setVertexData(v.data(), v.size() * sizeof(SimpleVertex), sizeof(SimpleVertex));
            dev->draw((uint32_t)v.size());
        }
        dev->setBlend(gpu::Blend::Opaque);
        dev->setDepth(gpu::DepthState());
        r.endProgram();
    }
    m_cars.clear();
    m_items.clear();
}

} // namespace pm
