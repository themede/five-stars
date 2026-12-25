// old_skin.h - ONLY FOR LOOKING: the colour map of a present person (assets/character)
// laid over a new head. New landmarks are bent onto the old ones, then the nearest
// point of the old head gives its texel. No map of the new people is made this way.
#pragma once
#include <fstream>
#include "../../forge/lib/anatomy/person.h"
#include "../../src/render/Png.h"
namespace anat {
struct OldSkin {
    struct Tri { Vec3 a, b, c; float u[3], v[3]; };
    std::vector<Tri> tri; pm::PngImage map; std::map<int,std::vector<int>> cell; std::vector<Vec3> from; std::vector<std::array<double,3>> coef; float seamY = 0; static constexpr float kCell = .006f;
    static int key(int x, int y, int z) { return (x+512)*1048576 + (y+512)*1024 + z+512; }
    static int at(float x) { return (int)std::floor(x/kCell); }
    static Vec3 nearest(const Tri& t, const Vec3& p, float w[3]) {
        const Vec3 ab = t.b-t.a, ac = t.c-t.a, ap = p-t.a; const float d1 = dot(ab,ap), d2 = dot(ac,ap); auto r = [&](float a, float b, float c) { w[0] = a; w[1] = b; w[2] = c; return t.a*a + t.b*b + t.c*c; };
        if (d1 <= 0 && d2 <= 0) return r(1,0,0); const Vec3 bp = p-t.b; const float d3 = dot(ab,bp), d4 = dot(ac,bp); if (d3 >= 0 && d4 <= d3) return r(0,1,0);
        const float vc = d1*d4-d3*d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) { const float v = d1/(d1-d3); return r(1-v,v,0); } const Vec3 cp = p-t.c; const float d5 = dot(ab,cp), d6 = dot(ac,cp); if (d6 >= 0 && d5 <= d6) return r(0,0,1);
        const float vb = d5*d2-d1*d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) { const float v = d2/(d2-d6); return r(1-v,0,v); } const float va = d3*d6-d5*d4; if (va <= 0 && d4 >= d3 && d5 >= d6) { const float v = (d4-d3)/((d4-d3)+(d5-d6)); return r(0,1-v,v); }
        const float s = 1/(va+vb+vc); return r(1-(vb+vc)*s, vb*s, vc*s);
    }
    bool load(const Body& b, const std::string& who) {
        MeshFile f; std::string e; const std::string dir = "assets/character/" + who; if (!readMesh(dir + "/resident.mesh", 2, f, e) || !pm::loadPng(dir + "/head/resident_head_Color.png", map, e)) { printf("[old skin] %s\n", e.c_str()); return false; }
        const MeshPart& m = f.lods[0][1]; for (size_t i = 0; i+2 < m.ix.size(); i += 3) { Tri t; const MeshVertex* q[3] = { &m.v[m.ix[i]], &m.v[m.ix[i+1]], &m.v[m.ix[i+2]] };
            const int s = q[0]->mat[3]; if (s != kShadeSkin && s != kShadeFaceMan && s != kShadeFaceWoman && s != kShadeLiveMan && s != kShadeLiveWoman) continue;                                         // hair, eyes, clothes stay out
            t.a = q[0]->pos; t.b = q[1]->pos; t.c = q[2]->pos; for (int k = 0; k < 3; ++k) { t.u[k] = q[k]->uv[0]; t.v[k] = q[k]->uv[1]; } const float mu = (t.u[0]+t.u[1]+t.u[2])/3, mv = (t.v[0]+t.v[1]+t.v[2])/3; if (t.a.y < 1.46f || (mv > .705f && !(mv < .80f && mu > .325f && mu < .575f))) continue; tri.push_back(t); }      // the lining of mouth and lids lies in the lower part of the map
        for (int i = 0; i < (int)tri.size(); ++i) { const Vec3 lo = minV(tri[i].a, minV(tri[i].b, tri[i].c)), hi = maxV(tri[i].a, maxV(tri[i].b, tri[i].c)); for (int z = at(lo.z); z <= at(hi.z); ++z) for (int y = at(lo.y); y <= at(hi.y); ++y) for (int x = at(lo.x); x <= at(hi.x); ++x) cell[key(x,y,z)].push_back(i); }
        // the old marks, out of the cage the old head was made from (mm round 0, 1678, 0)
        std::ifstream in("forge/lib/portrait/makehuman/" + who + ".cage"); std::string line; std::getline(in, line); size_t nv = 0, nf = 0; in >> nv >> nf; std::vector<Vec3> v(nv); float skip; for (auto& q : v) in >> q.x >> q.y >> q.z >> skip >> skip >> skip >> skip; for (size_t i = 0; i < nf; ++i) for (int k = 0; k < 13; ++k) in >> skip;
        auto curve = [&] { size_t n = 0; in >> n; std::vector<std::array<float,2>> l(n); for (auto& q : l) in >> q[0] >> q[1]; return l; }; std::vector<std::array<float,2>> up[2], lo[2]; for (int s = 0; s < 2; ++s) { up[s] = curve(); lo[s] = curve(); } const auto seam = curve(); if (!in) { printf("[old skin] cage\n"); return false; }
        auto W = [](const Vec3& q) { return Vec3(q.x*.001f, 1.678f + q.y*.001f, q.z*.001f); };
        auto depth = [&](float x, float y) { float best = 1e9f, z = 80; for (auto& q : v) if (q.z > 20) { const float d = sq(q.x-x)+sq(q.y-y) - .02f*q.z; if (d < best) { best = d; z = q.z; } } return z; };
        auto mid = [&](float y0, float y1, bool most, bool byY = false) { Vec3 o; float best = -1e9f; for (auto& q : v) if (std::fabs(q.x) < 2.5f && q.y > y0 && q.y < y1) { const float s = (byY ? q.y : q.z)*(most ? 1 : -1); if (s > best) { best = s; o = q; } } o.x = 0; return o; };
        const Vec3 tip = mid(-50,-5,true), nas = [&] { Vec3 o; float best = 1e9f; for (auto& q : v) if (std::fabs(q.x) < 2.5f && q.y > 2 && q.y < 25 && q.z > 60 && q.z < best) { best = q.z; o = q; } o.x = 0; return o; }(); const float my = seam[seam.size()/2][1];
        const Vec3 sub = [&] { Vec3 o; float best = 1e9f; for (auto& q : v) if (std::fabs(q.x) < 2.5f && q.y < tip.y-3 && q.y > my+8 && q.z > 60 && q.z < best) { best = q.z; o = q; } o.x = 0; return o; }(), pog = mid(my-50, my-22, true);
        float wing = 0; Vec3 al; for (auto& q : v) if (q.y > sub.y-2 && q.y < tip.y+8 && q.z > tip.z-30 && q.x < 24 && q.x > wing && q.z > 78) { wing = q.x; al = q; }
        std::vector<Vec3> to; auto pair = [&](const Vec3& n, const Vec3& o) { from.push_back(n); to.push_back(W(o)); if (n.x > .004f) { from.push_back(Vec3(-n.x,n.y,n.z)); to.push_back(W(Vec3(-o.x,o.y,o.z))); } };
        auto evenEye = [&](int which) { auto& u = up[0]; auto& l = lo[0]; const bool in0 = std::fabs(u.front()[0]) < std::fabs(u.back()[0]); auto e = which == 0 ? (in0 ? u.front() : u.back()) : which == 1 ? (in0 ? u.back() : u.front()) : which == 2 ? u[u.size()/2] : l[l.size()/2]; const float x = std::fabs(e[0]); return Vec3(x, e[1], depth(x, e[1])); };
        const face::Form& F = *face::formOf(b); const Vec3 en = b.at("endocanthion"), ex = b.at("exocanthion"), eye = b.at("eye"); (void)F;
        pair(en, evenEye(0)); pair(ex, evenEye(1));
        { const float x = std::fabs(up[0][up[0].size()/2][0]); float t = 1, lo_ = 1; const float X = .5f*(en.x+ex.x); auto f = [&](float y) { return F.eye.ap(X, y); }; for (float y = 0; y < .012f; y += .0002f) { if (t == 1 && f(eye.y+y) > 0) t = eye.y+y; if (lo_ == 1 && f(eye.y-y) > 0) lo_ = eye.y-y; } const Vec3 a = evenEye(2), c = evenEye(3); (void)x; if (t < 1.71f && t > 1.68f) pair(Vec3(X,t,eye.z+.0115f), a); if (lo_ < 1.71f && lo_ > 1.67f) pair(Vec3(X,lo_,eye.z+.0115f), c); }
        const Vec3 mo = b.at("stomion"), ch = b.at("cheilion"); pair(mo, Vec3(0, my, depth(0,my))); { const float x = .5f*(std::fabs(seam.front()[0])+std::fabs(seam.back()[0])); pair(ch, Vec3(x, seam.back()[1], depth(x, seam.back()[1]))); }
        pair(b.at("pronasale"), tip); pair(b.at("subnasale"), sub); pair(b.at("nose_root"), nas); if (wing > 8) pair(b.at("alare"), al); pair(b.at("chin_front") + Vec3(0,0,.010f), pog);
        pair(b.at("glabella") + Vec3(0,0,.005f), Vec3(0, nas.y + (b.at("glabella").y-b.at("nose_root").y)*1000, depth(0, nas.y+8)));
        { Vec3 top = mid(60,200,true,true), back; float bz = 1e9f; for (auto& q : v) if (std::fabs(q.x) < 4 && q.y > -20 && q.y < 60 && q.z < bz) { bz = q.z; back = q; } back.x = 0; pair(b.at("vertex") + Vec3(0,.006f,0), top); pair(b.at("inion") + Vec3(0,.02f,-.008f), back); }
        { Vec3 side; for (auto& q : v) if (q.y > 35 && q.y < 60 && q.x > side.x) side = q; pair(b.at("euryon") + Vec3(.006f,0,0), side); Vec3 ear; float lowx = 0; (void)lowx; float eyMin = 1e9f, eyMax = -1e9f, ez = 0; int n = 0; for (auto& q : v) if (q.x > side.x+4) { eyMin = std::min(eyMin,q.y); eyMax = std::max(eyMax,q.y); ez += q.z; ear.x = std::max(ear.x,q.x); ++n; } if (n > 8) pair(b.at("tragion") + Vec3(.006f,.004f,-.010f), Vec3(ear.x-8, .5f*(eyMin+eyMax), ez/n)); }
        const int n = (int)from.size(), N = n+4; std::vector<std::vector<double>> A(N, std::vector<double>(N+3, 0.0)); for (int i = 0; i < n; ++i) { for (int j = 0; j < n; ++j) A[i][j] = length(from[i]-from[j]); const double r[4] = {1,from[i].x,from[i].y,from[i].z}; for (int k = 0; k < 4; ++k) A[i][n+k] = A[n+k][i] = r[k]; const Vec3 d = to[i]; A[i][N] = d.x; A[i][N+1] = d.y; A[i][N+2] = d.z; }
        for (int c = 0; c < N; ++c) { int p = c; for (int r = c+1; r < N; ++r) if (std::fabs(A[r][c]) > std::fabs(A[p][c])) p = r; std::swap(A[c],A[p]); for (int r = 0; r < N; ++r) if (r != c) { const double k = A[r][c]/A[c][c]; for (int q = c; q < N+3; ++q) A[r][q] -= k*A[c][q]; } }
        coef.resize(N); for (int i = 0; i < N; ++i) for (int k = 0; k < 3; ++k) coef[i][k] = A[i][N+k]/A[i][i];
        printf("[old skin] %s: %zu triangles, %d marks\n", who.c_str(), tri.size(), n); for (int i = 0; i < n; ++i) if (from[i].x >= 0) printf("   %.1f %.1f %.1f -> %.1f %.1f %.1f\n", from[i].x*1000,from[i].y*1000-1678,from[i].z*1000, to[i].x*1000,to[i].y*1000-1678,to[i].z*1000); return true;
    }
    Vec3 bend(const Vec3& p) const { double o[3] = {0,0,0}; const int n = (int)from.size(); for (int i = 0; i < n; ++i) { const double r = length(p-from[i]); for (int k = 0; k < 3; ++k) o[k] += coef[i][k]*r; } for (int k = 0; k < 3; ++k) o[k] += coef[n][k] + coef[n+1][k]*p.x + coef[n+2][k]*p.y + coef[n+3][k]*p.z; return Vec3((float)o[0],(float)o[1],(float)o[2]); }
    Vec3 texel(float u, float v) const { const float x = clampf(u*map.width-.5f,0,map.width-1.01f), y = clampf(v*map.height-.5f,0,map.height-1.01f); const int i = (int)x, j = (int)y; auto g = [&](int a, int b) { const uint8_t* q = &map.rgba[((size_t)b*map.width+a)*4]; return Vec3(q[0]/255.f,q[1]/255.f,q[2]/255.f); }; return lerp(lerp(g(i,j),g(i+1,j),x-i), lerp(g(i,j+1),g(i+1,j+1),x-i), y-j); }
    // sRGB colour of the old map under a point of the new skin; false: nothing near
    bool colour(const Vec3& p, Vec3& c) const {
        const Vec3 q = bend(p); const int x = at(q.x), y = at(q.y), z = at(q.z); float best = 1e9f, w[3], bw[3] = {1,0,0}; int bi = -1;
        for (int R = 0; R < 5; ++R) { for (int k = -R; k <= R; ++k) for (int j = -R; j <= R; ++j) for (int i = -R; i <= R; ++i) { if (std::max(std::abs(i),std::max(std::abs(j),std::abs(k))) != R) continue; auto it = cell.find(key(x+i,y+j,z+k)); if (it == cell.end()) continue; for (int t : it->second) { const float d = lengthSq(nearest(tri[t],q,w)-q); if (d < best) { best = d; bi = t; for (int e = 0; e < 3; ++e) bw[e] = w[e]; } } } if (bi >= 0 && best < sq(R*kCell)) break; }
        if (bi < 0) return false; const Tri& t = tri[bi]; c = texel(t.u[0]*bw[0]+t.u[1]*bw[1]+t.u[2]*bw[2], t.v[0]*bw[0]+t.v[1]*bw[1]+t.v[2]*bw[2]); return true;
    }
};
} // namespace anat
