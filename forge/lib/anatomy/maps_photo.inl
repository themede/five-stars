// maps_photo.inl - what a portrait of ours (forge/lib/portrait/lead_*.png) still gives after light, hair,
// brows, lashes and beard are taken away. Part of maps.h.
// The broad light and dark of the picture is thrown out. Two things stay: how red or yellow each place is
// against the others (a ratio of channels, which light hardly changes), and the spots and mottling
// smaller than about 5 mm. Only inside hand drawn outlines of bare skin; everywhere else pieces of a clean
// patch are scattered, so the neck, the scalp and the side of the head get the same skin without a border.
struct Photo {
    int w = 0, h = 0; float pxmm = 6.5f; std::vector<Vec3> fine, broad; std::vector<float> bare; std::vector<std::pair<double,double>> from; std::vector<std::array<double,2>> coef;
    struct Patch { float x, y, w, h; }; std::vector<Patch> patch;
    typedef std::vector<std::array<float,2>> Poly;
    static bool inside(const Poly& q, float x, float y) { bool in = false; for (size_t i = 0, j = q.size()-1; i < q.size(); j = i++) if ((q[i][1] > y) != (q[j][1] > y) && x < q[i][0] + (y-q[i][1])*(q[j][0]-q[i][0])/(q[j][1]-q[i][1])) in = !in; return in; }
    template <class T> static void blur(std::vector<T>& a, int w, int h, float s) {      // three running means make a bell
        const int r = std::max(1, (int)std::lround(std::sqrt(s*s*4 + 1)*.5f)); std::vector<T> b(a.size());
        for (int pass = 0; pass < 3; ++pass) { for (int y = 0; y < h; ++y) { T sum{}; auto g = [&](int x) { return a[(size_t)y*w + std::clamp(x, 0, w-1)]; }; for (int x = -r; x <= r; ++x) sum = sum + g(x); for (int x = 0; x < w; ++x) { b[(size_t)y*w+x] = sum*(1.f/(2*r+1)); sum = sum + g(x+r+1) - g(x-r); } }
            for (int x = 0; x < w; ++x) { T sum{}; auto g = [&](int y) { return b[(size_t)std::clamp(y, 0, h-1)*w + x]; }; for (int y = -r; y <= r; ++y) sum = sum + g(y); for (int y = 0; y < h; ++y) { a[(size_t)y*w+x] = sum*(1.f/(2*r+1)); sum = sum + g(y+r+1) - g(y-r); } } }
    }
    bool load(const Body& b) {
        const bool f = b.who.female; pm::PngImage im; std::string e; if (!pm::loadPng(std::string("forge/lib/portrait/lead_") + (f ? "woman" : "man") + ".png", im, e)) { printf("[maps] photo: %s\n", e.c_str()); return false; }
        w = im.width; h = im.height; const float k = w/1254.f; const size_t n = (size_t)w*h;
        // Bare skin, drawn by hand on the pictures at 1254 px.
        std::vector<Poly> bareIn = f ? std::vector<Poly>{ {{575,235},{650,195},{720,180},{790,205},{860,275},{915,345},{925,425},{850,425},{760,455},{700,480},{690,540},{655,560},{610,560},{585,540},{570,480},{505,440},{425,425},{440,380},{520,300}},
                                         {{545,640},{600,560},{665,560},{725,640},{800,655},{900,640},{955,650},{960,780},{950,900},{905,985},{850,1050},{790,1120},{640,1165},{480,1120},{400,1050},{345,985},{305,900},{290,780},{300,690},{350,655},{450,655}} }
                                       : std::vector<Poly>{ {{330,320},{440,300},{450,375},{560,390},{600,350},{700,270},{800,235},{880,240},{925,320},{950,440},{940,480},{860,470},{740,500},{690,520},{690,580},{610,580},{610,520},{560,500},{430,470},{330,480},{310,420}},
                                         {{560,650},{610,580},{690,580},{745,650},{860,660},{960,630},{985,680},{960,800},{880,860},{760,835},{655,830},{540,835},{420,860},{330,800},{290,690},{320,630},{430,660}} };
        std::vector<Poly> notIn = f ? std::vector<Poly>{ {{465,925},{560,895},{640,905},{720,895},{810,925},{815,985},{730,1055},{560,1055},{460,985}}, {{545,795},{600,790},{680,790},{730,795},{715,865},{560,865}} } : std::vector<Poly>{ {{545,800},{610,800},{690,800},{760,800},{750,870},{560,870}} };
        std::vector<Vec3> l(n); bare.assign(n, 0);
        auto lin = [](uint8_t c) { return std::pow(std::max(1.f, (float)c)/255.f, 2.2f); };
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const size_t i = (size_t)y*w + x; const uint8_t* q = &im.rgba[i*4]; l[i] = Vec3(std::log(lin(q[0])), std::log(lin(q[1])), std::log(lin(q[2]))); bool in = false; for (auto& p : bareIn) in = in || inside(p, x/k, y/k); for (auto& p : notIn) in = in && !inside(p, x/k, y/k); bare[i] = in ? 1.f : 0.f; }
        // Single hairs that cross the skin: thin, much darker than what lies round them.
        { std::vector<float> d(n), m = bare; for (size_t i = 0; i < n; ++i) d[i] = l[i].y*bare[i]; blur(d, w, h, 9*k); blur(m, w, h, 9*k); std::vector<float> hair(n); for (size_t i = 0; i < n; ++i) hair[i] = bare[i] > 0 && l[i].y < d[i]/std::max(.05f, m[i]) - .55f ? 1.f : 0.f; blur(hair, w, h, 1.6f*k); for (size_t i = 0; i < n; ++i) if (hair[i] > .12f) bare[i] = 0; }
        auto mean = [&](float s, std::vector<Vec3>& o) { o = l; std::vector<float> m = bare; for (size_t i = 0; i < n; ++i) o[i] = o[i]*bare[i]; blur(o, w, h, s*k); blur(m, w, h, s*k); for (size_t i = 0; i < n; ++i) o[i] = o[i]*(1/std::max(.02f, m[i])); };
        std::vector<Vec3> low; mean(15, low); mean(22, broad); fine.resize(n); double s[3] = {}, c = 0;
        for (size_t i = 0; i < n; ++i) { Vec3 d = (l[i] - low[i])*bare[i]; auto cut = [](float v) { return v > 0 ? .30f*std::tanh(v*.62f/.30f) : .55f*std::tanh(v/.55f); }; fine[i] = Vec3(cut(d.x), cut(d.y), cut(d.z)); { const float g = fine[i].x*.3f + fine[i].y*.6f + fine[i].z*.1f; fine[i] = lerp(Vec3(g*.62f,g,g*1.12f), fine[i], .72f); }      // half of the speckle of colour is noise of the picture
            if (bare[i] > 0) { s[0] += broad[i].x; s[1] += broad[i].y; s[2] += broad[i].z; ++c; } }      // the bright side is held back: there it is shine, not colour
        const Vec3 m((float)(s[0]/c), (float)(s[1]/c), (float)(s[2]/c)); for (Vec3& q : broad) { q = q - m; const float g = q.x*.3f + q.y*.6f + q.z*.1f; q = q - Vec3(g,g,g); }
        blur(bare, w, h, 9*k); for (float& q : bare) q = step01(.45f, .95f, q);
        for (const Patch& p : f ? std::vector<Patch>{ {660,235,190,170}, {765,690,150,150}, {330,690,150,150} } : std::vector<Patch>{ {640,400,220,90}, {770,680,150,120}, {340,690,150,110} }) patch.push_back({ p.x*k, p.y*k, p.w*k, p.h*k });
        // The marks of the face on the picture. A bent sheet carries the body's marks, seen from the front, onto them.
        std::vector<std::array<double,2>> to; auto pin = [&](Vec3 q, float x, float y) { from.push_back({ q.x*1000, (q.y-1.678)*1000 }); to.push_back({ x*k, y*k }); };
        auto both = [&](const Vec3& q, float xr, float yr, float xl, float yl) { pin(Vec3(-q.x,q.y,0), xr, yr); pin(Vec3(q.x,q.y,0), xl, yl); };      // the person's right side is on the left of the picture
        const Vec3 en = b.at("endocanthion"), ex = b.at("exocanthion"), al = b.at("alare"), ch = b.at("cheilion"), tr = b.at("tragion"), ja = b.at("jaw_angle"), gl = b.at("glabella");
        if (f) { both(en, 538,598, 732,595); both(ex, 384,582, 888,578); both(al, 545,790, 727,790); both(ch, 487,957, 788,956); both(tr, 262,690, 1000,690); both(ja + Vec3(.006f,0,0), 322,1000, 940,1000); pin(b.at("stomion"), 640,966); pin(b.at("pronasale"), 638,772); pin(b.at("subnasale"), 637,838); pin(b.at("nose_root"), 635,572); pin(b.at("chin"), 640,1195); pin(gl + Vec3(0,.055f,0), 700,170); both(gl + Vec3(.045f,.030f,0), 400,350, 900,340); }
        else   { both(en, 550,600, 738,600); both(ex, 403,590, 888,586); both(al, 553,800, 752,800); both(ch, 512,964, 797,962); both(tr, 266,700, 1006,700); both(ja + Vec3(.006f,0,0), 290,1000, 995,1000); pin(b.at("stomion"), 655,968); pin(b.at("pronasale"), 652,782); pin(b.at("subnasale"), 651,846); pin(b.at("nose_root"), 648,588); pin(b.at("chin"), 650,1235); pin(gl + Vec3(0,.055f,0), 650,225); both(gl + Vec3(.045f,.030f,0), 350,360, 930,360); }
        const int c0 = (int)from.size(), N = c0 + 3; std::vector<std::vector<double>> A(N, std::vector<double>(N+2, 0.0)); auto U = [](double r2) { return r2 > 1e-9 ? r2*std::log(r2) : 0.0; };
        for (int i = 0; i < c0; ++i) { for (int j = 0; j < c0; ++j) { const double dx = from[i].first-from[j].first, dy = from[i].second-from[j].second; A[i][j] = U(dx*dx+dy*dy) + (i == j ? 60 : 0); } const double r[3] = { 1, from[i].first, from[i].second }; for (int q = 0; q < 3; ++q) A[i][c0+q] = A[c0+q][i] = r[q]; A[i][N] = to[i][0]; A[i][N+1] = to[i][1]; }
        for (int a = 0; a < N; ++a) { int p = a; for (int r = a+1; r < N; ++r) if (std::fabs(A[r][a]) > std::fabs(A[p][a])) p = r; std::swap(A[a], A[p]); for (int r = 0; r < N; ++r) if (r != a) { const double q = A[r][a]/A[a][a]; for (int z = a; z < N+2; ++z) A[r][z] -= q*A[a][z]; } }
        coef.resize(N); for (int i = 0; i < N; ++i) coef[i] = { A[i][N]/A[i][i], A[i][N+1]/A[i][i] };
        float x0, y0, x1, y1; where(Vec3(-.02f,1.66f,0), x0, y0); where(Vec3(.02f,1.66f,0), x1, y1); pxmm = std::hypot(x1-x0, y1-y0)/40; return true;
    }
    void where(const Vec3& p, float& x, float& y) const { const double X = p.x*1000, Y = (p.y-1.678)*1000; const int n = (int)from.size(); double o[2] = {}; for (int i = 0; i < n; ++i) { const double r = sq((float)(X-from[i].first)) + sq((float)(Y-from[i].second)), u = r > 1e-9 ? r*std::log(r) : 0; o[0] += coef[i][0]*u; o[1] += coef[i][1]*u; } for (int k = 0; k < 2; ++k) o[k] += coef[n][k] + coef[n+1][k]*X + coef[n+2][k]*Y; x = (float)o[0]; y = (float)o[1]; }
    template <class T> T read(const std::vector<T>& a, float x, float y) const { x = clampf(x-.5f, 0, w-1.01f); y = clampf(y-.5f, 0, h-1.01f); const int i = (int)x, j = (int)y; const float u = x-i, v = y-j; auto g = [&](int p, int q) { return a[(size_t)q*w+p]; }; return (g(i,j)*(1-u) + g(i+1,j)*u)*(1-v) + (g(i,j+1)*(1-u) + g(i+1,j+1)*u)*v; }
    // fineOut: log of the small spots; broadOut: log of the tint of the place. known: how far the picture itself speaks here.
    void at(const Vec3& p, const Vec3& n, Vec3& fineOut, Vec3& broadOut, float& known) const {
        float x, y; where(p, x, y); known = p.z > .02f ? read(bare, x, y)*step01(.45f, .75f, n.z) : 0; Vec3 there, else_;
        if (known > .001f) { there = read(fine, x, y); broadOut = read(broad, x, y)*known; } else broadOut = Vec3(0,0,0);
        if (known < .999f) else_ = scattered<Vec3>(p, n, 6*mm, 11, [&](float u, float v, uint32_t h0, const Plane&) { const Patch& q = patch[h0 % patch.size()]; const float r = 6.2f*pxmm, ax = std::min(r, q.w*.5f), ay = std::min(r, q.h*.5f); return read(fine, clampf(q.x + ax + rnd(h0,1)*(q.w - 2*ax) + u*1000*pxmm, q.x, q.x + q.w), clampf(q.y + ay + rnd(h0,2)*(q.h - 2*ay) + v*1000*pxmm, q.y, q.y + q.h)); });
        // Two independent pictures mixed half and half lose contrast; give it back.
        const float k = known, g = 1/std::sqrt(k*k + (1-k)*(1-k)); fineOut = (there*k + else_*(1-k))*g;
    }
};
