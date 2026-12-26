// maps_skin.inl - the layers of our own skin and how the four ways join them. Part of maps.h.
struct Skin {
    const Body* b; const face::Form* form; Tone t; Way way; Scan scan; Photo photo; bool f, ok = true; float age, nk = 0;      // nk: how much higher the neck starts than on the typical man
   
    Vec3 en, ex, eye, al, ch, st, tip, sub, root, gl, tr, zy, ja, chin; std::vector<std::pair<Vec3,float>> mole;
    // How much of each region a point belongs to. Everything is even left and right; noise breaks it.
    struct Place { float cheek, nose, wing, forehead, under, lid, rim, lip, lipDry, chin, ear, neck, scalp, beard, crow, philtrum; };
    Skin(const Body& body, const Tone& tone, Way w) : b(&body), form(face::formOf(body)), t(tone), way(w), f(body.who.female), age(body.who.age) {
        en = b->at("endocanthion"); ex = b->at("exocanthion"); eye = b->at("eye"); al = b->at("alare"); ch = b->at("cheilion"); st = b->at("stomion"); tip = b->at("pronasale"); sub = b->at("subnasale"); root = b->at("nose_root"); gl = b->at("glabella"); tr = b->at("tragion"); zy = b->at("malar"); ja = b->at("jaw_angle"); chin = b->at("chin_front"); nk = chin.y - 1.586f;
        if (way == Way::Scan || way == Way::Mix) ok = scan.load(); if (ok && (way == Way::Photo || way == Way::Mix)) ok = photo.load(body);
        auto put = [&](float x, float y, float z, float r) { mole.push_back({ Vec3(x,y,z), r*mm }); };      // a few moles where this seed has them: x, y from the marks, size in mm
        const float s = t.seed & 1 ? 1.f : -1.f; if (t.moles > 0) { put(s*(ch.x+.012f), ch.y+.013f, 0, .75f); put(-s*(zy.x-.004f), zy.y-.012f, 0, .95f); put(s*.022f, gl.y+.026f, 0, .6f); put(-s*(ja.x-.012f), ja.y+.004f, 0, .8f); put(s*.026f, 1.560f + nk, 0, 1.0f); }
    }
    static float bell(const Vec3& p, const Vec3& c, float rx, float ry, float rz) { return std::exp(-(sq((p.x-c.x)/rx) + sq((p.y-c.y)/ry) + sq((p.z-c.z)/rz))); }
    Place place(const Vec3& w) const {
        const Vec3 p = face::mir(w); Place q; const float front = step01(.0f, .045f, p.z);
        q.cheek = bell(p, Vec3(.6f*al.x + .4f*zy.x + .009f, .45f*al.y + .55f*zy.y - .001f, zy.z), .023f, .017f, .040f);
        q.nose = std::max(bell(p, tip, .012f, .011f, .016f), .75f*bell(p, lerp(tip, root, .45f), .0095f, .018f, .020f)); q.wing = bell(p, al, .0065f, .0085f, .012f);
        q.forehead = step01(gl.y - .004f, gl.y + .014f, p.y)*front*(1 - .5f*step01(.030f, .055f, p.x));
        const bool byEye = p.z > eye.z - .012f && std::fabs(p.y - eye.y) < .025f && p.x > en.x - .014f && p.x < ex.x + .022f; const float z = byEye ? form->eye.zone(p.x, p.y) : .03f, a = byEye ? form->eye.ap(p.x, p.y) : .03f, sd = form->eye.side(p), u = (p.x-en.x)/(ex.x-en.x);
        q.under = byEye ? step01(.0005f, .003f, z)*(1 - step01(.006f, .0125f, z))*step01(.002f, -.002f, sd)*(1 - .55f*step01(.35f, 1.0f, u))*.9f : 0; q.under = std::max(q.under, .8f*bell(p, en + Vec3(-.004f,-.003f,-.001f), .0055f, .0085f, .012f));
        q.lid = byEye ? step01(-.001f, .001f, sd)*(1 - step01(.0045f, .0095f, z)) : 0; q.rim = byEye ? 1 - step01(.0002f, .0013f, a) : 0;
        q.crow = bell(p, ex + Vec3(.013f, -.001f, -.010f), .010f, .011f, .016f);
        q.lip = form->mouth.red(p); q.lipDry = q.lip; q.chin = bell(p, chin + Vec3(0,.004f,.010f), .017f, .013f, .020f); q.philtrum = bell(p, lerp(sub, st, .4f), .009f, .008f, .015f);
        q.ear = step01(tr.x - .003f, tr.x + .003f, p.x)*(1 - step01(.80f, 1.02f, std::hypot((p.y - tr.y - .003f)/.032f, (p.z - tr.z + .012f)/.021f)));
        q.neck = step01(ja.y - .004f, ja.y - .034f, p.y + .20f*std::min(0.f, p.z - .03f)); const float hl = hairline(p); q.scalp = step01(-.022f, .034f, hl);
        // where a man shaves: upper lip, chin, jaw and up in front of the ear
        const float line = lerpf(st.y + .006f, tr.y + .002f, std::pow(saturate((p.x - ch.x - .006f)/(tr.x - ch.x - .010f)), 1.7f)); q.beard = f ? 0 : step01(line + .009f, line - .013f, p.y)*step01(1.545f + nk, 1.575f + nk, p.y)*step01(tr.z - .004f, tr.z + .010f, p.z)*(1 - q.lip); q.beard = f ? 0 : std::max(q.beard, (1-q.lip)*step01(ch.x + .010f, ch.x, p.x)*step01(sub.y + .000f, sub.y - .004f, p.y)*step01(1.545f + nk, 1.575f + nk, p.y)*front); q.beard *= 1 - .75f*bell(p, Vec3(ch.x*.72f, st.y - .016f, ch.z), .007f, .006f, .03f);
        return q;
    }
    // Above 0 where hair grows on the head, about metres. By height and by the angle from the front.
    float hairline(const Vec3& w) const {
        const Vec3 p = face::mir(w); const float a = std::atan2(p.x, p.z)*180/kPi, g = gl.y, e = tr.y; const float up = f ? .052f : .052f;
        const float k[][2] = { {0,g+up},{22,g+up+.002f},{36,g+up-.002f},{47,g+(f?.030f:.032f)},{57,g+(f?.014f:.010f)},{66,g-.006f},{73,e+.006f},{79,e-.002f},{86,e+.022f},{96,e+.030f},{108,e+.020f},{118,e-.014f},{135,e-.044f},{180,e-.056f} };
        float y = k[13][1]; for (int i = 0; i < 13; ++i) if (a <= k[i+1][0]) { y = lerpf(k[i][1], k[i+1][1], smoothstep01((a-k[i][0])/(k[i+1][0]-k[i][0]))); break; } return p.y - y + .0025f*noise(w*140.f);
    }

    // ---------------------------------------------------------------- colour ---
    void pigments(const Vec3& p, const Place& q, bool own, float& M, float& H, float& V) const {
        const Vec3 s = p + Vec3((float)(t.seed*7 % 97), 0, 0)*.01f; const float big = fbm(s*55.f, 3), mid = fbm(s*250.f + Vec3(2.2f,2.2f,2.2f)*noise(s*410.f) + Vec3(3,1,7), 4), small = noise(s*620.f), tiny = noise(s*1500.f);
        M = t.melanin*(1 + .10f*big + .10f*q.forehead + .11f*q.lid + .10f*q.under - .10f*q.neck ); H = t.blood*(1 + .16f*big);
        const float r = t.ruddy*t.blood; H += r*(.62f*q.cheek*(1 + .6f*mid) + .72f*q.nose + .75f*q.wing + .60f*q.ear + .28f*q.chin + .20f*q.lid + .95f*q.rim + .12f*q.crow - .22f*q.forehead - .20f*q.neck - .16f*q.philtrum - .25f*q.under);
        V = .13f*q.under + .04f*q.lid + .05f*q.neck*saturate(.5f + fbm(s*30.f, 2)) + t.beard*q.beard*.15f;
        if (own) { const float web = std::fabs(noise(s*560.f + Vec3(1,1,1)*(1.4f*small))); H *= 1 + .34f*mid + .20f*small + .10f*tiny + .22f*(.22f - web); M *= 1 + .14f*mid + .22f*small + .16f*tiny; }
    }
    float freckle(const Vec3& p, const Place& q, float amount) const {
        const float where_ = saturate(.25f + 1.0f*std::max(q.cheek, q.nose) + .30f*q.forehead - .5f*q.neck - q.lip*2 - q.under*.6f)*saturate(.65f + 1.1f*fbm(p*70.f + Vec3(5,5,5), 2)); float m = 0;
        for (int k = 0; k < 2; ++k) { const float s = k ? 2.0f*mm : 3.6f*mm; const Vec3 w = p*(1/s) + Vec3(.35f*noise(p*900.f), .35f*noise(p*900.f + Vec3(9,2,4)), 0); const Cell c = cells(w, 40 + k); if (rnd(c.id,0) < amount*where_*.8f) { const float r = lerpf(.12f, .30f, rnd(c.id,1)*rnd(c.id,2)); m += (1 - step01(r*.45f, r*1.15f, c.d1))*lerpf(.25f, 1.f, rnd(c.id,2)); } }
        return m;
    }
    Vec3 colour(const Vec3& p, const Vec3& n, const Place& q, float cav, const Limb* l = nullptr) const {
        const bool pic = way == Way::Photo || way == Way::Mix; float M, H, V; pigments(p, q, !pic, M, H, V); if (l) l->pigments(p, t.melanin, t.blood, M, H, V);
        const float fr = freckle(p, q, way == Way::Photo ? 0.f : way == Way::Scan ? t.freckles*.35f : t.freckles)*(l ? 1 - l->palm : 1); M += .60f*fr*(1 + .3f*t.melanin); H += .10f*fr;
        // small red threads by the wings of the nose and on the cheek
        const float th = std::fabs(noise(p*330.f + Vec3(2,2,2)*noise(p*150.f))); H += t.ruddy*.30f*(1 - step01(0, .055f, th))*saturate(q.wing + .35f*q.cheek)*saturate(noise(p*120.f) + .3f);
        for (auto& m : mole) if (p.z > .02f || p.y < 1.60f) { const float d = std::hypot(p.x-m.first.x, p.y-m.first.y)*(1 + .15f*noise(p*1800.f)); if (d < m.second*2 && p.z > 0) M += .95f*(1 - step01(m.second*.55f, m.second*1.15f, d)); }
        // roots of a shaven beard, seen through the skin
        if (q.beard > .02f) { const Cell c = cells(p*(1/(.95f*mm)), 60); const float dot_ = 1 - step01(.10f, .30f, c.d1); V += t.beard*q.beard*.42f*dot_*step01(.15f, .5f, rnd(c.id,0)); M += t.beard*q.beard*(.05f + .30f*dot_*step01(.15f, .5f, rnd(c.id,0))); }
        if (q.scalp > 0) { M += .03f*q.scalp; V += .02f*q.scalp; }
        Vec3 c = pigment(M, H, V);
        if (pic) { Vec3 fine, broad; float known; photo.at(p, n, fine, broad, known); const float skin = 1 - q.lip, depth = 1/(1 + .9f*std::max(0.f, t.melanin - .3f)); c = c*exp3(fine*((way == Way::Photo ? 1.25f : .85f)*skin*depth) + broad*((way == Way::Photo ? .55f : .24f)*skin*depth)); }
        if (way == Way::Scan) { const Vec3 k = scan.tint(p, n, Scan::kSize); c = Vec3(c.x*std::pow(k.x, 1.5f), c.y*std::pow(k.y, 1.7f), c.z*std::pow(k.z, 1.7f)); }
        const float grey = .2126f*c.x + .7152f*c.y + .0722f*c.z; c = lerp(Vec3(grey,grey,grey), c, .86f);      // judged in the game: under its sun the plain sum of pigments is orange
        // The red of the lips: thin skin over blood, darker towards the slit, uneven along the folds.
        if (q.lip > 0) { const float y = std::fabs(p.y - st.y); const float lm = t.melanin*(t.melanin > .6f ? .92f : 1.15f) + .05f, lb = (f ? 1.42f : 1.12f) + .30f*noise(p*420.f) + .16f*fbm(p*150.f, 2) + .22f*step01(.004f, 0, y); c = lerp(c, pigment(lm, lb, t.melanin > .6f ? .20f : f ? .24f : .26f), q.lip*.92f); }
        if (l && l->nail > 0) c = lerp(c, pigment(.12f + .10f*t.melanin, .62f + .10f*noise(p*300.f), .02f)*1.08f, l->nail*.9f);
        return c*exp3(Vec3(.34f,.62f,.68f)*-cav);
    }

    // ---------------------------------------------------------------- relief ---
    // Height in metres. `fine`: size of the step it is asked with; what is smaller fades out.
    float relief(const Vec3& p, const Place& q, float fine, float* pit = nullptr) const {
        float h = 0; const float skin = 1 - q.lip; const bool own = way != Way::Scan; auto seen = [&](float size) { return saturate(1.6f - 1.2f*fine/size); };
        // Pores: funnels, widest on the nose and beside it, drawn out along the pull of the cheek.
        const float cheekIn = q.cheek*step01(al.x + .030f, al.x, std::fabs(p.x)), wide = saturate(.30f + .75f*q.nose + .8f*q.wing + .75f*cheekIn + .25f*q.cheek + .30f*q.chin + .15f*q.forehead - .8f*q.under - .7f*q.lid - .25f*q.neck);
        if (skin > 0) for (int k = 0; k < 2; ++k) { const float s = (k ? .85f : 1.35f)*mm; const float lean = q.cheek*(p.x > 0 ? 1.f : -1.f)*.30f; Vec3 w(p.x + lean*p.y, p.y*(1 - .22f*q.cheek), p.z); w = w*(1/s); w = w + Vec3(noise(w*.6f), noise(w*.6f + Vec3(7,0,0)), noise(w*.6f + Vec3(0,7,0)))*.35f; const Cell c = cells(w, 10 + k); if (rnd(c.id,0) > .25f + .75f*wide) continue; const float r = lerpf(.17f, .34f, rnd(c.id,1))*(.62f + .45f*wide); const float d = (own ? 1.f : .75f)*(k ? .065f : .190f)*mm*(.25f + wide)*(1 - step01(0, r, c.d1))*lerpf(.5f, 1.2f, rnd(c.id,2))*seen(.35f*mm)*skin; h -= d; if (pit) *pit += d; }
        // The net of fine lines that covers all skin: plates of .5 to 1 mm between furrows.
        if (own && skin > 0) { Vec3 w = p*(1/(.80f*mm)); w.y *= 1 + .7f*q.forehead + .5f*q.neck; w = w + Vec3(noise(w*.35f), noise(w*.35f + Vec3(3,9,1)), 0)*.6f; const Cell c = cells(w, 20); const float e = c.d2 - c.d1; h += .021f*mm*(step01(0, .30f, e) - .5f)*(1 + .5f*q.neck + .5f*q.under + .4f*q.crow - .4f*q.nose)*seen(.30f*mm)*skin;
            const Cell g = cells(p*(1/(.33f*mm)), 21); h += .0065f*mm*(step01(0, .35f, g.d2 - g.d1) - .5f)*seen(.12f*mm)*skin; }
        // Uneven flesh of millimetres: without it skin looks like wax.
        h += skin*(.030f*mm*noise(p*420.f) + .055f*mm*noise(p*170.f)*(1 - .5f*q.lid))*(1 + .35f*q.chin);
        const float old = saturate((age - 18)/45);
        if (q.forehead > .05f) { for (int i = 0; i < 4; ++i) { const float y = gl.y + .017f + i*.0092f + .0022f*noise(Vec3(p.x*22, i*3.7f, 1)) + .0016f*std::cos(p.x*48 + i), d = (p.y - y)/(.42f*mm), on = saturate(.55f + 1.1f*noise(Vec3(p.x*38, i*9.1f, 4))); h -= .060f*mm*(.25f + 1.6f*old)*on*std::exp(-d*d)*q.forehead*step01(.052f, .030f, std::fabs(p.x)); } }
        if (q.crow > .05f) { const Vec3 m = face::mir(p); const float an = std::atan2(m.y - ex.y, m.x - ex.x + .004f) + .25f*noise(p*110.f), r = std::hypot(m.x-ex.x, m.y-ex.y); const float s = std::sin(an*13); h -= .045f*mm*(.2f + 1.7f*old)*q.crow*step01(.003f, .006f, r)*std::exp(-sq((1-s)/.22f)); }
        if (q.under > .05f || q.lid > .05f) { const Vec3 m = face::mir(p); const float z = form->eye.zone(m.x, m.y)/mm + .8f*noise(p*130.f); h += .020f*mm*(q.under + .8f*q.lid)*std::sin(z*2*kPi/1.15f + 2.2f*noise(p*340.f))*saturate(.35f + 1.5f*noise(p*260.f))*.8f*(.7f + .8f*old); }
        if (q.neck > .05f) { const float d = (p.y - 1.557f - nk - .006f*std::cos(p.x*22) - .003f*noise(p*30.f))/(.7f*mm); h -= .10f*mm*q.neck*std::exp(-d*d)*saturate(.7f + noise(p*40.f)); }
        // Lips: folds that run from the slit outwards, fanning to the corners, and small cross creases.
        if (q.lip > 0) { const float x = p.x/mm, y = std::fabs(p.y - st.y)/mm, fan = x*(1 - .018f*y) + .55f*noise(p*260.f) + .25f*noise(p*700.f), k = fan/1.55f; const float s = std::fabs(k - std::floor(k + .5f))*2, l = std::floor(k + .5f), deep = .35f + .65f*hf((int)l, 3, 5); const float s2 = std::fabs(k*2.3f - std::floor(k*2.3f + .5f))*2; h -= q.lip*mm*(.085f*deep*std::exp(-sq(s/.24f)) + .028f*std::exp(-sq(s2/.30f)))*step01(.3f, 1.6f, y); const Cell c = cells(Vec3(p.x*900, p.y*1500, p.z*900), 30); h += q.lip*.010f*mm*step01(0, .3f, c.d2 - c.d1); }
        for (auto& m : mole) if (p.z > 0) { const float d = std::hypot(p.x-m.first.x, p.y-m.first.y); if (d < m.second*1.3f) h += .10f*mm*(1 - step01(m.second*.4f, m.second*1.3f, d)); }
        return h;
    }

    // ------------------------------------------------------------- everything ---
    void at(const Vec3& p, const Vec3& n, float fine, Sample& o, const Limb* l = nullptr) const {
        const Place q = place(p); const Vec3 a = normalizeSafe(cross(std::fabs(n.y) < .9f ? Vec3(0,1,0) : Vec3(1,0,0), n), Vec3(1,0,0)), c = cross(n, a); const float e = std::max(.035f*mm, fine*.75f);
        float pit = 0; const float h = relief(p, q, fine, &pit), ha = relief(p + a*e, q, fine), hc = relief(p + c*e, q, fine), hm = relief(p - a*e, q, fine), hn = relief(p - c*e, q, fine);
        o.grad = a*((ha-hm)/(2*e)) + c*((hc-hn)/(2*e)); o.cavity = saturate(pit/(.10f*mm));
        const float skin = 1 - q.lip;
        if (way == Way::Scan) { const Vec3 g = scan.slope(p, n, Scan::kSize); o.grad += (g - n*dot(g,n))*(skin*(3.0f + .5f*q.neck + .3f*q.forehead - 1.6f*q.nose - 1.6f*q.lid)); }
        if (way == Way::Mix) {
            const Vec3 g = scan.slope(p, n, Scan::kSize); o.grad += (g - n*dot(g,n))*(skin*(f ? .75f : 1.f)*(.42f + .55f*q.neck + .20f*q.forehead - .25f*q.nose - .1f*q.lid));
            // where the picture has a dark dot there is a hollow: relief and colour tell the same story
            const auto deep = [&](const Vec3& x) { Vec3 u, v; float k; photo.at(x, n, u, v, k); return u.y; }; const float w = std::max(e, .12f*mm); o.grad += (a*(deep(p+a*w)-deep(p-a*w)) + c*(deep(p+c*w)-deep(p-c*w)))*(skin*(f ? .22f : .29f)*mm/(2*w)); }
        o.colour = colour(p, n, q, o.cavity, l);
        const float oil = t.oil*saturate(.55f*q.forehead + .95f*q.nose + .55f*q.wing + .35f*q.chin + .20f*q.cheek + .35f*q.lid);
        o.rough = .475f - .125f*oil + .05f*q.neck + .03f*q.under + .05f*noise(p*260.f) + .035f*noise(p*900.f) + .10f*o.cavity; o.rough = lerpf(o.rough, .37f + .06f*noise(p*500.f), q.lip); o.rough = clampf(lerpf(o.rough, .22f, q.rim), .18f, .75f);
        if (l) o.rough = lerpf(o.rough + .03f*l->joint - .03f*l->palm, .26f, l->nail); o.shine = (1 + .25f*oil)*(1 - .85f*o.cavity); o.shine = lerpf(o.shine, 1.15f, q.lip); o.thin = saturate(q.ear + .6f*q.wing); o.fuzz = skin*(1 - q.nose)*(1 - .5f*q.forehead);
    }
};
