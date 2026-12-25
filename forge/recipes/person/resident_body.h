#pragma once
// One surface from neck to feet. The opaque sports kit is part of the
// silhouette and of the atlas, so it follows every deformation and LOD.
namespace residentBody {
static TriMesh body;
static bool SOCKS = true;

static float oval(Vec3 p, Vec3 c, float rx, float ry, float rz) {
    Vec3 d = p-c;
    return (std::sqrt(sq(d.x/rx)+sq(d.y/ry)+sq(d.z/rz))-1)*std::min(rx,std::min(ry,rz));
}
static float taper(Vec3 p, Vec3 a, Vec3 b, float start, float end) {
    Vec3 ax = b-a; float u = saturate(dot(p-a,ax)/dot(ax,ax));
    return length(p-a-ax*u) - lerpf(start,end,u);
}
// Separate hands from hips during meshing, then bring the arms back into
// the rig's vertical bind pose before baking the atlas.
static float spread(float y) { return .235f*std::max(0.f,1.46f-y); }
static float armWeight(float x, float y) {
    return sst(.125f+.48f*spread(y),.185f+.48f*spread(y),x);
}
static float field(Vec3 p) {
    p.x = std::fabs(p.x);
    float x = p.x, y = p.y, z = p.z;
    float d = 1;
    if (y>.76f && x<.28f) {
        // Waist, ribcage, clavicles and the broad transitions at the
        // shoulder girdle. The chest forms one continuous sports panel.
        d = oval(p,{0,.944f,-.011f},FEMALE?.167f:.153f,.110f,FEMALE?.116f:.106f);
        d = smin(d,oval(p,{0,1.085f,.001f},FEMALE?.109f:.133f,.192f,FEMALE?.084f:.098f),.078f);
        d = smin(d,oval(p,{0,1.306f,.002f},FEMALE?.132f:.150f,.191f,.104f),.069f);
        d = smin(d,oval(p,{0,1.417f,-.013f},FEMALE?.151f:.174f,.083f,.091f),.055f);
        d = smin(d,oval(p,{.052f,1.355f,.063f},FEMALE?.078f:.086f,.084f,FEMALE?.064f:.051f),.045f);
        d = smin(d,taper(p,{0,1.502f,-.017f},{.163f,1.443f,-.004f},.046f,.043f),.052f);
        d = smin(d,taper(p,{0,1.464f,-.016f},{0,1.515f,-.02f},.070f,FEMALE?.042f:.048f),.040f);
        d = smax(d,y-1.535f,.011f);
        if (z>0) {
            float collar = z-.065f-.024f*sst(.13f,.028f,x);
            d -= .003f*std::exp(-sq((y-1.454f-.12f*x)/.009f)-sq(collar/.036f))*sst(.145f,.115f,x);
            if (!FEMALE) {
                d += .0025f*std::exp(-sq(x/.008f)-sq((y-1.26f)/.16f));
                d -= .0022f*std::exp(-sq((x-.047f)/.030f)-sq((y-1.21f)/.103f))*(1+.40f*std::cos(90*y));
            }
        } else d += .003f*std::exp(-sq(x/.014f)-sq((y-1.30f)/.17f));
    }
    if (y<1.075f && x<.24f) {
        // Boxer legs, quadriceps, knees and taper into the ankle.
        Vec3 q = p;
        q.z *= 1-.12f*sst(.45f,.80f,y);
        float leg = taper(q,{.092f,.910f,0},{.095f,.515f,.003f},FEMALE?.089f:.086f,FEMALE?.049f:.055f);
        leg = smin(leg,oval(p,{.100f,.735f,.006f},.073f,.175f,.087f),.038f);
        leg = smin(leg,oval(p,{.095f,.505f,.023f},.047f,.063f,.044f),.025f);
        leg = smin(leg,taper(p,{.095f,.493f,-.006f},{.095f,.086f,-.012f},.049f,.031f),.032f);
        leg = smin(leg,oval(p,{.091f,.365f,-.025f},FEMALE?.050f:.056f,.118f,.055f),.039f);
        leg = smin(leg,oval(p,{.095f,.096f,-.008f},.037f,.040f,.036f),.019f);
        if (y<.22f) {
            leg = smin(leg,oval(p,{.095f,.053f,-.018f},.035f,.062f,.046f),.025f);
            leg = smin(leg,oval(p,{.095f,.041f,.051f},.040f,.044f,.107f),.032f);
            leg = smin(leg,oval(p,{.093f,.026f,.133f},.049f,.028f,.063f),.021f);
            leg = smax(leg,.002f-y,.009f);
        }
        d = smin(d,leg,.061f*sst(.804f,.904f,y));
        // Waistband and opaque short hems.
        d -= .0028f*sst(.009f,.001f,std::fabs(std::fabs(y-1.019f)-.014f));
        d -= .0023f*sst(.009f,.002f,std::fabs(y-.699f));
    }
    if (y>.659f && x>.050f) {
        Vec3 q(x-spread(y),y,z);
        float r = FEMALE ? .89f : 1;
        float arm = taper(q,{.174f,1.435f,.001f},{.181f,1.172f,-.002f},.051f*r,.034f*r);
        arm = smin(arm,oval(q,{.167f,1.417f,-.002f},.059f*r,.072f,.066f*r),.033f);
        arm = smin(arm,oval(q,{.182f,1.306f,.011f},.045f*r,.105f,.045f*r),.026f);
        arm = smin(arm,taper(q,{.18f,1.169f,0},{.187f,.925f,.003f},.037f*r,.024f*r),.023f);
        arm = smin(arm,oval(q,{.188f,1.092f,.002f},.039f*r,.088f,.042f*r),.019f);
        if (y<1.035f) {
            arm = smin(arm,oval(q,{.191f,.871f,0},.022f*r,.071f,.041f*r),.019f);
            for (int i=0;i<4;i++) {
                float t = (.0345f-.023f*i)*r, end = .759f+.008f*sq(i-1.f);
                arm = smin(arm,taper(q,{.190f,.842f,t*.78f},{.184f,end+.018f,t},.0098f*r,.0076f*r),.006f);
                arm = smin(arm,taper(q,{.184f,end+.018f,t},{.169f,end,t},.0076f*r,.0071f*r),.004f);
            }
            arm = smin(arm,taper(q,{.185f,.890f,.022f},{.165f,.834f,.052f*r},.015f*r,.010f*r),.013f);
        }
        d = smin(d,arm,.042f*sst(1.327f,1.413f,y));
    }
    return d;
}

static void fabric(const S& s, M& m, float border, bool trim, float line) {
    Vec3 p = s.P;
    Vec3 ground = FEMALE ? Vec3(.185f,.21f,.31f) : Vec3(.17f,.245f,.277f);
    Vec3 accent = FEMALE ? Vec3(.77f,.335f,.316f) : Vec3(.73f,.62f,.39f);
    float rib = .5f+.5f*std::sin(2150.f*(p.x+.94f*p.z));
    float fibre = noise(p*830.f);
    m.c = (trim ? ground*.63f : ground)*(.97f+.075f*fibre+.10f*fbm(p*32.f,3));
    if (border<.004f || std::fabs(border-.012f)<.0014f || line<.002f) m.c = accent;
    m.r = .83f; m.h = .00021f*fibre + .0003f*rib*(trim?1:.15f) + .0007f*sst(.003f,0,border);
    stitch(border-.007f,p.x+p.z+.7f*p.y,m,Vec3(.59f,.56f,.51f));
}
static bool paint(const S& s, M& m) {                         // true: bare skin
    Vec3 p = s.P; float x = std::fabs(p.x), y = p.y, z = p.z;
    bool arm = s.d>.5f;
    if (!arm && y>=.694f && y<=1.037f) {
        float edge = std::min(y-.694f,1.037f-y);
        float panel = std::fabs(x-.146f-.04f*(y-.86f)-.005f*std::sin(y*20.f));
        fabric(s,m,edge,y>1.002f || edge<.019f,panel);
        return false;
    }
    if (FEMALE && !arm) {
        float scoop = 1.425f+.140f*sst(.0f,.093f,x);
        float opening = 1.326f+.225f*sst(.158f,.105f,x);
        float edge = std::min(y-1.218f,std::min(scoop,opening)-y);
        if (edge>=0) {
            fabric(s,m,edge,y<1.249f || edge<.016f,std::fabs(x-.135f+.11f*(y-1.321f)));
            return false;
        }
    }
    if (y<.175f && SOCKS) {
        fabric(s,m,.175f-y,y>.145f,1);
        m.c = m.c*.84f;
        return false;
    }
    float flush = std::exp(-sq((y-.5f)/.058f)) + (arm ? std::exp(-sq((y-1.17f)/.048f)) : 0);
    float spots = noise(p*112.f);
    auto px = tri(SW_SKIN,p,s.N,s.fw);
    m.c = mulv(cSkin,Vec3(1+.04f*flush,1-.055f*flush,1-.04f*flush))*(1+.030f*spots+.041f*fbm(p*25.f,3));
    m.r = .59f+.04f*spots; m.h = px.h*.65f;
    return true;
}
static void build() {
    With k;
    if (!LOD) {
        body = TriMesh();
        Field f = field;
        surfaceNets(f,{-.45f,-.013f,-.167f},{.45f,1.56f,.219f},.0055f,body);
        DecOpt opt; opt.err = .00024f; opt.maxEdge = .018f; opt.spread = .40f;
        decimate(&f,body,opt);
    }
    G.atlas = 0; G.group = gT; G.shade = kShadeSkin; G.paint = [](const S& s, M& m) { paint(s,m); };
    Wfn torso = wTorso(), leg[] = {wLeg(0),wLeg(1)}, foot[] = {wBoot(0),wBoot(1)}, arm[] = {wArm(0),wArm(1)};
    G.w = [=](const Vec3& p) {
        int i = p.x>0; float x = std::fabs(p.x), y = p.y;
        BW w = mixBW(foot[i](p),leg[i](p),sst(.125f,.21f,y));
        w = mixBW(w,torso(p),sst(.91f,.992f,y));
        return mixBW(w,arm[i](p),armWeight(x,y)*sst(.69f,.739f,y));
    };
    size_t first = PCS.size();
    addTriMesh(body);
    for (size_t i=first; i<PCS.size(); ++i) {
        Piece& chart = PCS[i];
        for (Vtx& v : chart.v) {
            float a = armWeight(std::fabs(v.p.x),v.p.y)*sst(.69f,.739f,v.p.y);
            // This surface has no displacement callback. Carry the original
            // arm mask in d across the return from spread to bind pose.
            v.d = a;
            float sign = v.p.x>0 ? 1.f : -1.f;
            v.p.x -= sign*a*spread(v.p.y);
            if (v.p.y<1.46f) {
                v.n.y -= sign*a*.235f*v.n.x;
                v.n = normalizeSafe(v.n,Vec3(0,1,0));
                v.t.x += sign*a*.235f*v.t.y;
                v.t = normalizeSafe(v.t,Vec3(1,0,0));
            }
        }
    }
}
}
