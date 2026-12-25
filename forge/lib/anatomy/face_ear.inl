// face_ear.inl - the auricle: a thin plate W(u,v) folded into helix, antihelix and concha, a rolled
// rim on it, tragus, lobe, canal. Included by face.h. Ear frame in mm: u to the front, v up, w out.
struct Ear {
    Vec3 o, U, V, W; float k = 1; Sampled2 w, edge; Tube rim; Vec3 root[2], under; Vec3 lo, hi, canal[2];
    static Line outline() { return curve({ {9,9,0},{7.5f,20,0},{0,29,0},{-10,31.5f,0},{-20,26,0},{-25,14,0},{-24.5f,1,0},{-20,-11,0},{-14,-21,0},{-9.5f,-29,0},{-3,-32,0},{3,-29,0},{6,-21,0},{8.5f,-9,0} }, 8, true); }
    static Line concha() { return curve({ {4,8.5f,0},{-3,10.5f,0},{-10,8.5f,0},{-14,1,0},{-12.5f,-7,0},{-7,-13,0},{-1,-14.5f,0},{3.0f,-10.5f,0},{4.5f,-2,0} }, 8, true); }
    static float height(const Line& out, const Line& con, const Line& anti, const Line& inf, const Line& crus, float u, float v) {
        const float e = -lineDist(out, u, v, true), c = -lineDist(con, u, v, true); const float upper = step01(-24, -12, v);
        float h = 3.4f - 2.2f*(1-upper); h += 1.2f*bump(e - 1.5f, 2.6f)*upper; h -= 1.6f*bump(e - 5.5f, 2.4f)*upper*step01(-12, 0, v);
        h += 3.6f*bump(lineDist(anti, u, v, false), 3.1f); h += 2.7f*bump(lineDist(inf, u, v, false), 2.2f);
        h -= 1.8f*std::exp(-sq((u+3.2f)/4.f) - sq((v-18.5f)/3.6f));                                                 // triangular fossa
        h -= 13.5f*step01(-1.2f, 5.6f, c); h += 4.2f*bump(lineDist(crus, u, v, false), 3.0f)*step01(-.5f, 3.f, c);
        h += 6.0f*std::exp(-sq((u-6.6f)/2.9f) - sq((v+2.2f)/4.6f)) + 2.8f*std::exp(-sq((u+4.6f)/3.8f) - sq((v+16.f)/3.2f));   // tragus, antitragus
        return h;
    }
    Ear(const Body& b, const Look& l) : o(b.at("tragion") + Vec3(-1.2f + 3.2f*std::max(0.f, std::min(b.who.shape.fat, kMaxFat) - .5f),0,0)*mm), k(l.earSize*mm) {
        const float a = .36f*l.earOut, t = .27f; W = Vec3(std::cos(a), 0, std::sin(a)); const Vec3 f(-std::sin(a), 0, std::cos(a)); V = normalize(Vec3(0, std::cos(t), 0) - f*std::sin(t)); U = cross(W, V)*-1.f; if (dot(U, f) < 0) U = U*-1.f;
        const Line out = outline(), con = concha(), anti = curve({ {-6,-15,0},{-12.5f,-10,0},{-15.6f,-1,0},{-14.6f,8,0},{-11.5f,15,0},{-8.5f,24,0} }), inf = curve({ {-14,9,0},{-9,12.6f,0},{-2,14,0},{4,14.5f,0} }), crus = curve({ {8.5f,8.5f,0},{4,4.6f,0},{-2,2.2f,0},{-7,1.5f,0} });
        w.build([=](float u, float v) { return height(out, con, anti, inf, crus, u, v); }, -30, -37, 16, 36, .25f);
        for (int n = 0; n < 34; ++n) { const auto q = w.d; for (int j = 1; j+1 < w.ny; ++j) for (int i = 1; i+1 < w.nx; ++i) { const size_t s = (size_t)j*w.nx + i; w.d[s] = .5f*q[s] + .125f*(q[s-1] + q[s+1] + q[s-w.nx] + q[s+w.nx]); } }     // no facets of the small map
        edge.build([=](float u, float v) { return lineDist(out, u, v, true); }, -30, -37, 16, 36, .25f);
        // The rolled rim: springs from the concha as the crus, runs over the top and dies into the lobe.
        const Vec3 way[] = { {6.6f,6.0f,1.0f},{8.4f,10.5f,1.6f},{7.0f,18.5f,2.0f},{-.4f,26.8f,2.4f},{-9.8f,29.2f,2.5f},{-18.4f,24.2f,2.3f},{-23,13.4f,2.1f},{-22.6f,1.4f,1.9f},{-18.6f,-9.8f,1.7f},{-13.6f,-19.0f,1.2f},{-9.6f,-25.5f,.7f} };
        std::vector<Knot> kn; for (const Vec3& q : way) kn.push_back({ at(q.x, q.y, w(q.x, q.y) + (q.z < 1.1f ? -.2f : q.z - 1.0f)), q.z*1.12f*k, q.z*.92f*k }); rim = Tube(kn, W, 6);
        canal[0] = at(3.0f,-2.2f,-9.f); canal[1] = b.marks.count("ear_canal") ? b.at("ear_canal") : canal[0] + Vec3(-13,1,1)*mm;
        root[0] = at(8.5f, 9, -3.5f); root[1] = at(5.0f, -17, -4.5f); under = at(7.6f, -2.4f, 1.2f);       // along this line the ear grows out of the cheek
        lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (int i = 0; i < 8; ++i) { const Vec3 q = at(i&1 ? 12.f : -29.f, i&2 ? 35.f : -36.f, i&4 ? 14.f : -14.f); lo = minV(lo, q); hi = maxV(hi, q); }
    }
    Vec3 at(float u, float v, float h) const { return o + (U*u + V*v + W*h)*k; }
    bool nearby(const Vec3& p) const { const float m = 14*mm; return p.x > lo.x - m && p.x < hi.x + m && p.y > lo.y - m && p.y < hi.y + m && p.z > lo.z - m && p.z < hi.z + m; }
    Vec3 local(const Vec3& p) const { const Vec3 q = p - o; return Vec3(dot(q,U), dot(q,V), dot(q,W))*(1/k); }
    // Slope of the plate, to turn a height into a distance.
    float slope(float u, float v) const { const float a = w(u+.7f, v) - w(u-.7f, v), b = w(u, v+.7f) - w(u, v-.7f); return 1/std::sqrt(1 + (a*a + b*b)/1.96f); }
    float plate(const Vec3& q) const { const float lobe = 1 - step01(-26, -14, q.y), t = lerpf(1.25f, 2.3f, lobe); const float h = std::fabs(q.z - w(q.x, q.y))*slope(q.x, q.y) - t, e = edge(q.x, q.y) + t*.6f; return smax(h, e, 1.8f*t)*k; }
    float form(const Vec3& p) const { return smin(plate(local(p)), rim(p), 1.1f*mm); }
    float stem(const Vec3& p) const { return smin(sdCapsule(p, root[0], root[1], 4.4f*k), length(p - under) - 3.7f*k, 3*mm); }      // and the tragus is solid behind
    float join(const Vec3& p, float d) const {
        if (!nearby(p)) return d; const Vec3 q = local(p);
        const float air = std::max(edge(q.x, q.y) + lerpf(2.5f, 7.f, step01(1, 6, q.x)), (w(q.x, q.y) - q.z)*slope(q.x, q.y))*k; d = smax(d, -air, 2.5f*mm); // in front and behind it grows out of the head, only its open side has a sharp edge
        const float back = step01(1.f, -4.f, q.z - w(q.x, q.y)), fore = step01(1.f, 7.f, q.x); d = smin(d, stem(p), 8*mm); return smin(d, form(p), lerpf(2.6f, 8.f, std::max(back, fore))*mm);
    }
    float cut(const Vec3& p, float d) const { return nearby(p) || (p.x > o.x - 22*mm && length(p - o) < 30*mm) ? smax(d, -sdCapsule(p, canal[0], canal[1], 2.9f*mm), 1.6f*mm) : d; }
    void add(Body& b) const { const Ear e = *this; const int s[2] = { b.rig.head, b.rig.head }; b.pair("ear", Layer::Skin, s, [e](const Vec3& p) { return e.cut(p, e.form(p)); }, lo - Vec3(6,6,6)*mm, hi + Vec3(6,6,6)*mm); }
};
