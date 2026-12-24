// Windows, shopfronts and doors: one whole picture on one panel. The panel is
// a unit square, so each of these works in the metres of the real thing.
//
// The game finds the glass by its roughness (below .15 is a clear pane, .56 and
// up is solid) and by its blue being stronger than its red. Frames therefore
// stay rough and never lean to blue. See shaders/interior.hlsli.
#pragma once
#include "walls_painted.h"
#include "organic_wood.h"

namespace materials {
namespace kit {
inline float inRect(float x, float y, float x0, float x1, float y0, float y1) {
    return std::min(std::min(x-x0, x1-x), std::min(y-y0, y1-y));
}
} // namespace kit

// Two sashes hung one over the other, two panes each. The upper one runs in
// the outer groove, so it stands proud and throws a shadow on the lower.
struct Sashes {
    static constexpr float W = 1.2f, H = 1.7f, Y = .855f;
    int seed;
    Sashes(Tile, int, int s) : seed(s) {}
    struct At { float x, y, rim, pane; bool upper, lying; int part; };
    At locate(float u, float v) const {
        using namespace kit;
        At a; a.x = u*W; a.y = v*H; a.rim = std::min(std::min(a.x, W-a.x), std::min(a.y, H-a.y));
        a.upper = a.y > Y-.019f; a.pane = -1;
        const float y0 = a.upper ? Y+.019f : .142f, y1 = a.upper ? H-.116f : Y-.019f;
        for (int k = 0; k < 2; ++k) { const float x0 = k ? .5f*W+.011f : .116f, x1 = k ? W-.116f : .5f*W-.011f; a.pane = std::max(a.pane, inRect(a.x,a.y,x0,x1,y0,y1)); }
        const float side = std::min(a.x, W-a.x), bar = std::fabs(a.x-.5f*W);
        a.lying = a.rim < .062f ? std::min(a.y,H-a.y) < side : (side > .116f && (a.y < y0 || a.y > y1)) && bar > 0;
        a.part = a.rim < .062f ? (a.lying ? 1 : 2) : (a.lying ? (a.upper ? 3 : 4) : (bar < .012f ? 5 : 6)) + (a.x > .5f*W ? 10 : 0);
        return a;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u,v); const float hang = lerpf(-.0075f, .002f, sst(Y-.026f, Y-.016f, a.y));   // slopes, not cliffs: a normal map holds no more
        // along the grain of each member, for brush marks
        const float s = a.lying ? v : u, t = a.lying ? u : v;
        const float brush = fbm2(s, t, 260, 7, 2, seed+a.part), lump = fbm2(u,v, 40,60,3,seed+20);
        float h;
        if (a.rim < .062f) {                        // the casing, with a bead along its inner edge
            const float bead = 1 - sq(saturate(std::fabs(a.rim-.050f)/.010f));
            h = .010f + .6f*arris(a.rim, .006f) + .0036f*std::sqrt(std::max(0.f,bead)) - .0025f*sst(.034f,.040f,a.rim)*(1-bead);
        } else if (a.pane < 0) {
            h = hang + .8f*arris(-a.pane, .0035f) - .0085f*sst(.009f,.0010f, a.rim-.062f);
            
            // where a rail meets a stile the paint has cracked along the joint
            const float joint = std::fabs(std::min(a.x, W-a.x) - .1155f);
            const bool rail = (a.y < .142f || a.y > H-.116f || std::fabs(a.y-Y) < .019f);
            const float crack = rail ? sst(.0011f,.0002f, joint + .0006f*lump) : 0; h -= .0007f*crack; b.m[1] = crack;
        } else {                                    // putty, then the pane; old glass is never flat
            const float putty = saturate(1 - a.pane/.010f);
            h = hang - .0085f + .0065f*putty + .00022f*fbm2(u,v, 5,7,2,seed+21)*(1-putty);
        }
        const float solid = a.pane < .010f ? 1.f : 0.f;
        float fu = u, fv = v; flake(fu, fv, 210, seed+22, .85f);
        const float low = sst(.55f,.05f, a.upper ? (a.y-Y)/(H-Y) : a.y/Y);
        b.m[0] = a.pane;
        b.m[2] = solid*sst(.0f,.02f, fbm2(fu,fv, 19,25,4,seed+23) + .15f*low + .14f*sst(.004f,0.f,std::fabs(a.pane)) - (a.rim < .062f ? .58f : .47f));  // bare wood
        b.m[3] = a.rim > .062f && a.pane < 0 && (std::fabs(a.y-Y) < .02f || a.y > H-.12f) ? sst(.0f,.4f,noise2(u,.5f,70,1,seed+24)) : 0;
        b.h = h + solid*(.00010f*brush + .00016f*lump - .00035f*b.m[2]);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u,v); const float pane = a.pane;
        const float s = a.lying ? v : u, t = a.lying ? u : v;
        const float brush = fbm2(s, t, 260, 7, 2, seed+a.part), cloud = fbm2(u,v, 5,7,4,seed+30), fine = fbm2(u,v, 300,300,2,seed+31);
        const float clear = sst(.0098f,.0104f, pane);
        // the solid parts
        const bool casing = a.rim < .0625f;
        Vec3 c = casing ? Vec3(.248f,.246f,.236f) : (a.upper ? Vec3(.775f,.745f,.675f) : Vec3(.755f,.722f,.650f));
        if (pane > 0) c = c*.97f;
        c = c*(1 + .045f*brush + .05f*cloud + .035f*fine + .03f*(rnd(seed+a.part,3)-.5f));
        const float dust = saturate(.5f + .9f*cloud), deep = saturate(-around.relief/.0026f), low = saturate(-around.edge/.0008f);
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.63f,.585f,.52f), saturate(.60f*deep*dust + .35f*low + .28f*around.run*saturate(.5f+fbm2(u,v,140,12,2,seed+32)))));
        c = c*(1 - .55f*b.m[1]);
        c = lerp(c, casing ? Vec3(.37f,.32f,.275f) : Vec3(.56f,.485f,.405f)*(1+.25f*brush), .85f*b.m[2]);
        c = c*(1 + .10f*saturate(around.edge/.0006f));
        // the pane: a dark room with the sky in it, dust in the corners, dried rain
        const float corner = sst(.055f,.008f,pane), film = saturate(.5f + .8f*fbm2(u,v, 9,12,4,seed+33));
        const float drop = spots(u + .001f*fine, v, 150,170,seed+34, .06f, .10f,.36f), ring = drop > 0 ? sst(0.f,.12f,drop)*sst(.55f,.15f,drop) : 0;
        const float drip = sst(.12f,.5f, fbm2(u,v, 120,3,2,seed+35))*sst(.0f,.5f, fbm2(u,v,8,5,2,seed+36));
        Vec3 g = lerp(Vec3(.165f,.220f,.252f), Vec3(.395f,.505f,.585f), sst(-.1f,1.1f,v + .05f*fbm2(u,v,4,3,2,seed+37)));
        const float dirt = saturate(.55f*corner*film + .10f*drip + .22f*ring + .06f*film);
        g = lerp(g, Vec3(.46f,.515f,.535f), .55f*dirt);
        g = g*(.50f + .50f*sst(.0095f,.045f,pane))*(1 + .010f*noise2(u,v,470,470,seed+38));   // the grain breaks up the steps of 8 bits
        p.c = lerp(c, g, clear);
        p.r = lerpf(.60f + .05f*fine + .08f*low + .16f*b.m[2] + .04f*brush, .098f + .045f*dirt, clear);
    }
};

// A single pane in an anodised aluminium frame with a rubber gasket.
struct Shopfront {
    static constexpr float W = 1.12f, H = 2.04f;
    int seed;
    Shopfront(Tile, int, int s) : seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*W, y = v*H, sx = std::min(x,W-x), sy = std::min(y,H-y), e = std::min(sx,sy);
        const float mitre = std::fabs(sx-sy);
        float h;
        if (e < .042f) {
            h = .012f - .0016f*sst(.0090f,.0028f,e) - .0020f*sst(.0015f,.0005f,std::fabs(e-.021f)) - .0026f*sst(.0270f,.0285f,e) + arris(.042f-e,.0015f);
            h -= .0009f*sst(.0009f,.0002f,mitre);
        } else if (e < .0485f) h = .0095f + .0018f*std::sqrt(std::max(0.f, 1 - sq((e-.0452f)/.0035f)));
        else h = .0040f + .00010f*fbm2(u,v, 3,4,2,seed+1);
        b.h = h; b.m[0] = e; b.m[1] = sx < sy ? 0.f : 1.f; b.m[2] = mitre;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float e = b.m[0], y = v*H; const bool lying = b.m[1] > .5f;
        const float brushed = lying ? fbm2(u,v, 7,900,2,seed+2) : fbm2(u,v, 900,9,2,seed+3);
        const float cloud = fbm2(u,v, 5,9,4,seed+4), fine = fbm2(u,v, 420,420,2,seed+5);
        const float metal = sst(.0424f,.0416f,e), glass = sst(.0480f,.0490f,e), low = saturate(-around.edge/.0009f);
        Vec3 c = Vec3(.392f,.378f,.352f)*(1 + .10f*brushed + .07f*cloud);
        const float scuff = sst(.30f,.55f, fbm2(u,v, 60,90,3,seed+6))*sst(.8f,.1f,y); 
        c = lerp(c, Vec3(.50f,.485f,.455f), .5f*scuff);
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.42f,.40f,.37f), saturate(.8f*low + .25f*sst(.25f,.0f,y))));
        const Vec3 rubber = Vec3(.105f,.103f,.100f)*(1 + .3f*fine);
        c = lerp(rubber, c, metal);
        // street dust along the bottom, a hand here and there, the arcs of the squeegee
        const float splash = sst(.42f,.02f, y - .10f*fbm2(u,v, 9,3,3,seed+7))*saturate(.55f + .8f*fbm2(u,v, 90,120,3,seed+8));
        const float edge = sst(.030f,.0f,e-.0485f)*saturate(.5f+cloud);
        const float px = u + .05f*noise2(u,v,3,3,seed+9), arc = std::sqrt(sq(px-.5f)*1.2f + sq(fr(v*3)-1.2f)*.35f);
        const float wipe = sst(.15f,.6f, noise2(fr(arc*1.0f), .5f, 90, 1, seed+10))*sst(-.1f,.4f,noise2(u,v,4,7,seed+11));
        const float hand = sst(.22f,.50f, fbm2(u,v, 16,30,3,seed+12))*sst(.35f,.05f,std::fabs(y-1.15f));
        const float dirt = saturate(.60f*splash + .55f*edge + .10f*wipe + .20f*hand);
        Vec3 g = lerp(Vec3(.122f,.172f,.205f), Vec3(.285f,.398f,.490f), sst(-.1f,1.1f,v));
        g = lerp(g, Vec3(.40f,.455f,.475f), .42f*dirt)*(.72f + .28f*sst(.0485f,.075f,e))*(1 + .010f*noise2(u,v,470,470,seed+13));
        p.c = lerp(c, g, glass); p.m = metal;
        p.r = lerpf(lerpf(.86f, .585f + .05f*brushed + .12f*low + .06f*scuff, metal), .072f + .070f*dirt, glass);
    }
};

// A four panel front door: stiles and rails with the grain running along each,
// raised panels in a moulding, varnish worn through where hands and feet go.
struct FrontDoor {
    static constexpr float W = 1.0f, H = 2.1f;
    int seed; kit::Plane scratch;
    FrontDoor(Tile, int size, int s) : seed(s), scratch(size) {
        std::fill(scratch.v.begin(), scratch.v.end(), -.01f);
        for (int i = 0; i < 26; ++i)        // boots and keys
            kit::stroke(scratch, 1, i < 16 ? .14f + .72f*hf(i,1,s) : .74f + .14f*hf(i,1,s), i < 16 ? .05f + .10f*hf(i,2,s) : .44f + .05f*hf(i,2,s), (i < 16 ? 0.f : 1.4f) + 1.2f*(hf(i,3,s)-.5f), .02f + .07f*hf(i,4,s), .0005f, .05f, s*23+i, 0);
    }
    struct At { float x, y, leaf, panel, brass, plate; int part; bool lying; float knob, slot; };
    At locate(float u, float v) const {
        using namespace kit;
        At a; a.x = u*W; a.y = v*H; a.leaf = inRect(a.x,a.y, .078f,W-.078f, .030f,H-.078f);
        a.panel = -1; int which = 0;
        for (int k = 0; k < 4; ++k) {
            const float x0 = k&1 ? .546f : .186f, x1 = x0 + .268f, y0 = k < 2 ? .285f : 1.105f, y1 = k < 2 ? .885f : 1.895f;
            const float d = inRect(a.x,a.y,x0,x1,y0,y1); if (d > a.panel) { a.panel = d; which = k; }
        }
        const bool stile = a.x < .186f || a.x > .814f, mid = std::fabs(a.x-.5f) < .046f && ((a.y > .285f && a.y < .885f) || (a.y > 1.105f && a.y < 1.895f));
        a.lying = a.leaf > 0 ? !(stile || mid || a.panel > 0) : std::min(a.y,H-a.y) < std::min(a.x,W-a.x);
        a.part = a.leaf < 0 ? (a.lying ? 1 : 2) + (a.x > .5f ? 2 : 0) : a.panel > 0 ? 10+which : stile ? (a.x < .5f ? 20 : 21) : mid ? (a.y > 1 ? 22 : 23) : (a.y < .285f ? 24 : a.y > 1.5f ? 25 : 26);
        a.plate = inRect(a.x,a.y, .100f,.900f, .052f,.215f);                             // kick plate
        const float bx = a.x-.868f, by = a.y-1.0f; a.brass = .0f;
        a.brass = .024f - std::sqrt(sq(bx) + sq(std::max(std::fabs(by)-.095f,0.f)));    // long plate with round ends
        a.knob = std::sqrt(sq(bx) + sq(by-.030f)); 
        a.slot = std::max(std::fabs(bx)-.0022f, std::fabs(by+.062f)-.007f);
        a.slot = std::min(a.slot, std::sqrt(sq(bx)+sq(by+.053f))-.0044f);
        return a;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u,v); float h;
        const float s = a.lying ? v*H : u, t = a.lying ? u : v*H; (void)t;
        const float lump = fbm2(u,v, 30,60,3,seed+1);
        if (a.leaf < 0) h = .012f + .6f*arris(std::min(std::min(a.x,W-a.x),H-a.y), .006f) + .004f*std::sqrt(std::max(0.f, 1 - sq((a.leaf+.012f)/.011f)));
        else {
            h = -.009f*sst(.0100f,.0015f,a.leaf);
            if (a.panel > 0) {                      // ovolo, a flat, then the field rising
                const float k = a.panel;
                if (k < .018f) h += .0030f*std::sqrt(std::max(0.f, 1 - sq((k-.0065f)/.0078f))) - .0060f*sst(.004f,.018f,k);
                else h += -.0060f + .0050f*sst(.030f,.068f,k) + .0009f*sst(.0675f,.0690f,k);
            } else if (a.panel > -.004f) h += .0f;
            const float joint = a.lying ? std::min(std::fabs(a.x-.186f), std::fabs(a.x-.814f)) : 1;
            const float seam = sst(.0010f,.0002f, joint); h -= .0008f*seam; b.m[1] = seam;
        }
        b.h = h + .00010f*lump; b.m[0] = scratch.sample(u,v); b.m[2] = 0;
        if (a.plate > 0) { b.h = .0014f + arris(a.plate,.0010f) - .00012f*sst(-.0003f,.0003f,b.m[0]); b.m[2] = 1;
            const float gx = .5f*.800f - std::fabs(a.x-.5f) - .014f, gy = std::fabs(a.y-.1335f) - .0675f, head = .0045f - std::sqrt(gx*gx + gy*gy); if (head > 0) b.h += .0012f*std::sqrt(head/.0045f); }
        if (a.brass > 0) { b.h = .0030f + arris(a.brass,.0022f) - .0045f*sst(.0006f,-.0006f,a.slot); b.m[2] = 1; }
        if (a.knob < .027f) { const float k = a.knob/.027f; b.h = .005f + .020f*std::sqrt(std::max(0.f,1-k*k)); b.m[2] = 1; }
        else if (a.knob < .032f) { b.h = std::max(b.h, .0055f); b.m[2] = 1; }
        (void)s;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u,v);
        // the board this member was cut from
        grown::Boards kind; kind.ring = .0030f; kind.knots = 0;
        grown::OnBoard o; o.id = a.part*3 + 1; o.len = a.lying ? 1.f : 2.1f; o.width = .27f;
        const float ox = a.lying ? a.x : a.y, oy = a.lying ? a.y : a.x; o.x = ox; 
        const float centre = a.lying ? (a.part == 24 ? .15f : a.part == 25 ? 1.96f : .995f) : a.panel > 0 ? (a.x < .5f ? .32f : .68f) : a.x < .3f ? .13f : a.x > .7f ? .87f : .5f;
        o.y = oy - centre; o.toEnd = .5f; o.toEdge = .1f;
        const grown::Grain g = grown::grainAt(kind, o, seed*7 + 5);
        const float cloud = fbm2(u,v, 5,11,4,seed+10), fine = fbm2(u,v, 420,420,2,seed+11);
        const float deep = saturate(-around.relief/.0022f), low = saturate(-around.edge/.0008f);
        // hands round the knob, boots at the foot, weather along the bottom rail
        const float hand = sst(.17f,.035f, std::sqrt(sq(a.x-.862f) + sq(.62f*(a.y-1.01f))) + .035f*cloud);
        const float foot = sst(.34f,.10f, a.y + .10f*cloud), worn = saturate(.95f*hand + .60f*foot + .9f*sst(.0006f,.0016f,around.edge)*saturate(.5f+cloud));
        const float cut = sst(-.0003f,.0003f,b.m[0]);
        Vec3 c;
        if (a.leaf < 0) {
            c = Vec3(.200f,.182f,.158f)*(1 + .10f*cloud + .06f*fine);
            c = lerp(c, Vec3(.30f,.275f,.24f), .5f*sst(.0005f,.0016f,around.edge)); p.r = .56f + .06f*fine;
        } else {
            Vec3 light(.380f,.232f,.152f), dark(.268f,.158f,.112f);
            const float tone = 1 + .12f*(rnd(seed+a.part,5)-.5f);
            c = lerp(light, dark, saturate(.82f*g.late + .10f))*(1 + .07f*g.fibre + .12f*g.streak - .22f*g.pore - .06f*g.ray + .10f*g.fleck)*tone;
            c = c*(1 + .10f*cloud);
            const Vec3 bare = lerp(Vec3(.56f,.43f,.32f), Vec3(.42f,.30f,.215f), g.late)*(1 + .10f*g.fibre - .2f*g.pore);
            c = lerp(c, bare, .60f*worn); c = lerp(c, bare, .7f*cut);
            c = mulv(c, lerp(Vec3(1,1,1), Vec3(.50f,.45f,.41f), saturate(.75f*deep + .35f*low)));
            c = c*(1 - .5f*b.m[1]);
            p.r = .37f + .26f*worn + .09f*g.pore + .10f*low + .05f*cloud + .15f*cut;
        }
        p.h += a.leaf > 0 && b.m[2] < .5f ? -.00007f*g.late - .00012f*g.pore - .0002f*cut*(1-b.m[2]) : 0.f;
        if (b.m[2] > .5f) {                         // brass: bright where it is rubbed, brown where it is not
            const float tarnish = saturate(.42f + .45f*fbm2(u,v, 14,34,5,seed+12) + .25f*fbm2(u,v, 9,160,3,seed+15) + .5f*low + .35f*deep - .5f*sst(.0002f,.0012f,around.edge) - (a.knob < .027f ? .45f : 0.f));
            const float hair = a.plate > 0 ? fbm2(u,v, 12,700,2,seed+13) : fbm2(u,v, 300,300,2,seed+14);
            c = lerp(Vec3(.835f,.660f,.375f), Vec3(.430f,.320f,.185f), tarnish)*(1 + .07f*hair);
            if (a.brass > 0 && a.slot < 0 && a.knob > .032f) c = Vec3(.05f,.04f,.03f);
            if (a.plate > 0) c = lerp(c, Vec3(.86f,.72f,.46f), .7f*cut);
            p.m = 1; p.r = .27f + .30f*tarnish + .04f*hair + .1f*cut;
            if (a.brass > 0 && a.slot < 0 && a.knob > .032f) { p.m = 0; p.r = .9f; }
        }
        p.c = c;
    }
};
} // namespace materials
