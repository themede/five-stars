// mesh.cpp - see mesh.h.
#include "mesh.h"

Wfn rigid(int b) { return [=](const Vec3&) { BW w; w.b[0] = b; return w; }; }
Wfn chain(std::vector<CJ> c, bool down) {
    return [=](const Vec3& p) {
        std::vector<float> w(c.size(),0); w[0] = 1;
        for (size_t k = 1; k < c.size(); ++k) { float t = down ? sst(c[k].y+c[k].hw, c[k].y-c[k].hw, p.y) : sst(c[k].y-c[k].hw, c[k].y+c[k].hw, p.y); for (size_t j = 0; j < k; ++j) w[j] *= 1-t; w[k] = t; }
        std::vector<int> id; for (size_t k = 0; k < c.size(); ++k) id.push_back((int)k);
        std::sort(id.begin(), id.end(), [&](int a, int b) { return w[a] > w[b]; });
        BW o; float s = 0; for (int k = 0; k < 4; ++k) { if (k < (int)id.size()) { o.b[k] = c[id[k]].bone; o.w[k] = w[id[k]]; } else o.w[k] = 0; s += o.w[k]; }
        for (float& x : o.w) x /= s; return o;
    };
}

static int8_t s8(float x) { return (int8_t)clampf(x*127+(x<0?-.5f:.5f),-127,127); }
void collectPart(int atlas, const std::vector<PieceRect>& rects, MeshPart& out, float minArea) {
    float N = (float)AT[atlas].N;
    for (size_t k = 0; k < PCS.size(); ++k) {
        Piece& P = PCS[k]; if (P.atlas != atlas) continue;
        if (minArea > 0 && P.W*P.H < minArea) continue;
        const PieceRect& r = rects[k]; uint32_t base = (uint32_t)out.v.size();
        for (Vtx& q : P.v) {
            MeshVertex s; s.pos = q.p; s.nrm = normalizeSafe(q.n,Vec3(0,1,0)); s.col = Vec3(1,1,1);
            // Mapped strands have no vertex tint. Send the binding along the
            // guide and the strand length to all three skinned shader passes.
            if (P.shade == kShadeStrand) s.col = Vec3(q.rootToTip,q.lockLength,q.across);
            float sum = 0; int w[4], tot = 0; for (int i = 0; i < 4; ++i) sum += q.w.w[i];
            for (int i = 0; i < 4; ++i) { w[i] = (int)(q.w.w[i]/std::max(1e-6f,sum)*255+.5f); tot += w[i]; }
            int big = 0; for (int i = 1; i < 4; ++i) if (w[i] > w[big]) big = i; w[big] += 255-tot;
            for (int i = 0; i < 4; ++i) { s.bone[i] = (uint8_t)(w[i] ? q.w.b[i] : 0); s.weight[i] = (uint8_t)w[i]; }
            s.mat[0] = (uint8_t)clampf(r.rough*255+.5f,0,255); s.mat[1] = (uint8_t)clampf(r.metal*255+.5f,0,255); s.mat[2] = 255; s.mat[3] = (uint8_t)P.shade;
            s.uv[0] = (r.px+P.ax(q)/P.AW()*r.pw)/N; s.uv[1] = (r.py+P.ay(q)/P.AH()*r.ph)/N;
            Vec3 t = normalizeSafe(q.t,Vec3(1,0,0)); s.tan[0] = s8(t.x); s.tan[1] = s8(t.y); s.tan[2] = s8(t.z); s.tan[3] = q.tw < 0 ? -127 : 127;
            out.v.push_back(s);
        }
        for (uint32_t i : P.ix) out.ix.push_back(base+i);
    }
}

bool writeMeshLevels(const std::string& path, int parts, const std::function<void()>& build, const LodSpec& spec, FILE* lg, const std::vector<std::string>& names) {
    std::vector<PieceRect> rects = pieceRects(); size_t pieces = PCS.size();
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") || !f) { if (lg) fprintf(lg,"cannot write %s\n",path.c_str()); return false; }
    uint32_t head[4] = { kMeshMagic, kMeshVersion, (uint32_t)sizeof(MeshVertex), 3u }; fwrite(head,4,4,f);
    bool ok = true;
    for (int l = 0; l < 3; ++l) {
        LOD = l; if (l) { resetBuild(); build(); }
        if (PCS.size() != pieces) { ok = false; if (lg) fprintf(lg,"LOD %d piece mismatch: %zu vs %zu\n",l,PCS.size(),pieces); }
        for (int a = 0; a < parts; ++a) {
            MeshPart m; collectPart(a, rects, m, spec.minArea[l]);
            uint32_t n[2] = { (uint32_t)m.v.size(), (uint32_t)m.ix.size() }; fwrite(n,4,2,f);
            fwrite(m.v.data(), sizeof(MeshVertex), m.v.size(), f); fwrite(m.ix.data(), 4, m.ix.size(), f);
            if (lg) fprintf(lg,"lod %d %s: %u verts %u tris\n",l,a < (int)names.size() ? names[a].c_str() : "part",n[0],n[1]/3);
        }
    }
    fclose(f); LOD = 0;
    return ok;
}

bool readMesh(const std::string& path, int parts, MeshFile& out, std::string& err) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "rb") || !f) { err = path + " is missing"; return false; }
    uint32_t head[4] = {};
    if (fread(head,4,4,f) != 4 || head[0] != kMeshMagic || head[1] != kMeshVersion || head[2] != sizeof(MeshVertex) || head[3] < 1 || head[3] > 8) { fclose(f); err = path + ": not a version 1 mesh"; return false; }
    out.lods.assign(head[3], {});
    for (uint32_t l = 0; l < head[3]; ++l) for (int a = 0; a < parts; ++a) {
        uint32_t n[2]; if (fread(n,4,2,f) != 2) { fclose(f); err = path + " is truncated"; return false; }
        if (n[0] > 4000000u || n[1] > 24000000u) { fclose(f); err = path + " is damaged"; return false; }
        MeshPart p; p.v.resize(n[0]); p.ix.resize(n[1]);
        if (fread(p.v.data(), sizeof(MeshVertex), n[0], f) != n[0] || fread(p.ix.data(), 4, n[1], f) != n[1]) { fclose(f); err = path + " is truncated"; return false; }
        for (uint32_t i : p.ix) if (i >= n[0]) { fclose(f); err = path + ": index out of range"; return false; }
        out.lods[l].push_back(std::move(p));
    }
    bool tail = fgetc(f) != EOF; fclose(f);
    if (tail) { err = path + ": bytes left after the last part (wrong part count?)"; return false; }
    return true;
}
