// impostor.h - eight orthographic views of a finished tree, rasterised here
// with the same textures the game samples, and the mesh file writer.
#pragma once
#include "grow.h"

static const int IC = 256, ISS = 4;                  // cell, supersampling
struct ImpTex { const std::vector<Img>*bc, *bd, *lc, *ln, *ld; };

static void rasterTree(const MeshB& M, const ImpTex& T, Img& colour, Img& normal, Img& data) {
    int W = IC * 4, H = IC * 2; colour = Img(W, H, 4); normal = Img(W, H, 3); data = Img(W, H, 4); float S = std::max(M.height, M.radius * 2) * 1.02f;
    par(8, [&](int view) {
        int n = IC * ISS; std::vector<float> zb((size_t)n * n, 1e9f); Img C(n, n, 4), N(n, n, 3), D(n, n, 4);
        float az = view * kPi / 4; Vec3 fwd(-std::sin(az), 0, -std::cos(az));            // eye looks along fwd, from azimuth az
        Vec3 right = cross(Vec3(0, 1, 0), fwd), up(0, 1, 0);
        for (int pass = 0; pass < 2; ++pass) {
            const Part& P = pass ? M.leaf[0] : M.bark[0];
            for (size_t t = 0; t + 2 < P.i.size(); t += 3) {
                const GV* v[3] = { &P.v[P.i[t]], &P.v[P.i[t + 1]], &P.v[P.i[t + 2]] }; float x[3], y[3], z[3];
                for (int k = 0; k < 3; ++k) { Vec3 p(v[k]->pos[0], v[k]->pos[1], v[k]->pos[2]); x[k] = (dot(p, right) / S + .5f) * n; y[k] = (1 - p.y / S) * n; z[k] = dot(p, fwd); }
                if (v[0]->b[2] == 255 && M.group != gGinkgo) continue;                    // litter and mulch stay out of it
                float det = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]); if (std::fabs(det) < 1e-8f) continue;
                int x0 = std::max(0, (int)std::floor(std::min(x[0], std::min(x[1], x[2])))), x1 = std::min(n - 1, (int)std::ceil(std::max(x[0], std::max(x[1], x[2])))), y0 = std::max(0, (int)std::floor(std::min(y[0], std::min(y[1], y[2])))), y1 = std::min(n - 1, (int)std::ceil(std::max(y[0], std::max(y[1], y[2]))));
                for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
                    float X = px + .5f, Y = py + .5f, b1 = ((X - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (Y - y[0])) / det, b2 = ((x[1] - x[0]) * (Y - y[0]) - (X - x[0]) * (y[1] - y[0])) / det, b0 = 1 - b1 - b2; if (b0 < 0 || b1 < 0 || b2 < 0) continue;
                    float zz = z[0] * b0 + z[1] * b1 + z[2] * b2; size_t o = (size_t)py * n + px; if (zz >= zb[o]) continue;
                    float u = v[0]->uv[0] * b0 + v[1]->uv[0] * b1 + v[2]->uv[0] * b2, w = v[0]->uv[1] * b0 + v[1]->uv[1] * b1 + v[2]->uv[1] * b2; int sl = v[0]->a[0]; const Img& tc = pass ? (*T.lc)[sl] : (*T.bc)[sl]; int tx = pass ? (int)clampf(u * tc.w, 0, tc.w - 1.f) : wrapi((int)std::floor(u * tc.w), tc.w), ty = pass ? (int)clampf(w * tc.h, 0, tc.h - 1.f) : wrapi((int)std::floor(w * tc.h), tc.h);
                    const float* c = tc.px(tx, ty); if (pass && c[3] < .5f) continue; const Img& td = pass ? (*T.ld)[sl] : (*T.bd)[sl]; const float* d = td.px(tx, ty);
                    auto L8 = [&](int k) { return (v[0]->nrm[k] * b0 + v[1]->nrm[k] * b1 + v[2]->nrm[k] * b2) / 127.f; }; Vec3 nn(L8(0), L8(1), L8(2)); nn = normalizeSafe(nn, up); float ao = saturate(L8(3));
                    if (pass) { Vec3 TT(v[0]->tan[0] / 127.f, v[0]->tan[1] / 127.f, v[0]->tan[2] / 127.f); Vec3 B = cross(nn, TT) * (v[0]->tan[3] < 0 ? -1.f : 1.f); const float* q = (*T.ln)[sl].px(tx, ty); nn = normalize(nn * 1.2f + TT * (q[0] * .8f) + B * (q[1] * .8f)); }
                    Vec3 vn(dot(nn, right), nn.y, -dot(nn, fwd)); if (vn.z < .1f) { vn.z = .1f; vn = normalize(vn); } zb[o] = zz; float* cc = C.px(px, py); cc[0] = toLin(c[0]); cc[1] = toLin(c[1]); cc[2] = toLin(c[2]); cc[3] = 1; float* q = N.px(px, py); q[0] = vn.x; q[1] = -vn.y; q[2] = vn.z; float* e = D.px(px, py); e[0] = d[0]; e[1] = pass ? d[1] : 0; e[2] = saturate(ao * (pass ? d[2] : d[1])); e[3] = pass ? 1.f : 0.f;
                }
            }
        }
        int ox = (view & 3) * IC, oy = (view >> 2) * IC;
        for (int y = 0; y < IC; ++y) for (int x = 0; x < IC; ++x) {
            float c[4] = {}, nn[3] = {}, d[4] = {}, w = 0; for (int j = 0; j < ISS; ++j) for (int i = 0; i < ISS; ++i) { int X = x * ISS + i, Y = y * ISS + j; const float* p = C.px(X, Y); if (p[3] < .5f) continue; w += 1; for (int k = 0; k < 3; ++k) { c[k] += p[k]; nn[k] += N.px(X, Y)[k]; } for (int k = 0; k < 4; ++k) d[k] += D.px(X, Y)[k]; }
            float* q = colour.px(ox + x, oy + y); float* r = normal.px(ox + x, oy + y); float* s = data.px(ox + x, oy + y); if (w <= 0) { r[2] = 1; s[0] = .6f; s[1] = .5f; s[2] = 1; s[3] = 1; continue; } for (int k = 0; k < 3; ++k) { q[k] = toSrgb(c[k] / w); r[k] = nn[k] / w; } for (int k = 0; k < 4; ++k) s[k] = d[k] / w; float a = w / (ISS * ISS); q[3] = saturate(a * 1.25f);
            if (x < 2 || y < 1 || x > IC - 3) q[3] = 0;
        }
    });
    { Img t(W, H, 8); for (size_t i = 0; i < (size_t)W * H; ++i) { float* p = &t.d[i * 8]; for (int c = 0; c < 3; ++c) p[c] = normal.d[i * 3 + c]; p[3] = colour.d[i * 4 + 3]; for (int c = 0; c < 4; ++c) p[4 + c] = data.d[i * 4 + c]; } dilate(t); dilate(colour); for (size_t i = 0; i < (size_t)W * H; ++i) { const float* p = &t.d[i * 8]; for (int c = 0; c < 3; ++c) normal.d[i * 3 + c] = p[c]; for (int c = 0; c < 4; ++c) data.d[i * 4 + c] = p[4 + c]; } }
}

// ------------------------------------------------------------ .pmtm output --
#pragma pack(push, 1)
struct LodRec { uint32_t barkI, barkN, leafI, leafN; };
struct MeshRec { char name[16]; uint32_t group; int32_t impostor; float height, radius, trunk, impSize; LodRec lod[3]; };
#pragma pack(pop)
static void writeMeshes(const std::string& path, const std::vector<MeshB>& M, const std::vector<int>& imp) {
    std::vector<GV> V; std::vector<uint32_t> I; std::vector<MeshRec> R;
    for (size_t k = 0; k < M.size(); ++k) {
        MeshRec r; memset(&r, 0, sizeof(r)); strncpy(r.name, M[k].name.c_str(), 15); r.group = M[k].group; r.impostor = imp[k]; r.height = M[k].height; r.radius = M[k].radius; r.trunk = M[k].trunk; r.impSize = std::max(M[k].height, M[k].radius * 2) * 1.02f;
        for (int L = 0; L < 3; ++L) { for (int p = 0; p < 2; ++p) { const Part& P = p ? M[k].leaf[L] : M[k].bark[L]; uint32_t b = (uint32_t)V.size(), i0 = (uint32_t)I.size(); V.insert(V.end(), P.v.begin(), P.v.end()); for (uint32_t i : P.i) I.push_back(b + i); if (p) { r.lod[L].leafI = i0; r.lod[L].leafN = (uint32_t)P.i.size(); } else { r.lod[L].barkI = i0; r.lod[L].barkN = (uint32_t)P.i.size(); } } }
        printf("%-12s H %.2f R %.2f  tris bark %u/%u/%u leaf %u/%u/%u\n", r.name, r.height, r.radius, r.lod[0].barkN / 3, r.lod[1].barkN / 3, r.lod[2].barkN / 3, r.lod[0].leafN / 3, r.lod[1].leafN / 3, r.lod[2].leafN / 3); R.push_back(r);
    }
    FILE* f = fopen(path.c_str(), "wb"); if (!f) { printf("cannot write %s\n", path.c_str()); return; } uint32_t hd[8] = { 0x4D544D50u /* PMTM */, 1u, (uint32_t)R.size(), (uint32_t)V.size(), (uint32_t)I.size(), (uint32_t)sizeof(GV), 0, 0 }; fwrite(hd, 4, 8, f); fwrite(R.data(), sizeof(MeshRec), R.size(), f); fwrite(V.data(), sizeof(GV), V.size(), f); fwrite(I.data(), 4, I.size(), f); fclose(f);
    printf("%s %.1f MB, %zu verts, %zu tris\n", path.c_str(), (V.size() * sizeof(GV) + I.size() * 4) / 1048576.0, V.size(), I.size() / 3);
}
