// gear.cpp - see gear.h. From the soldier, unchanged.
#include "gear.h"

void placed(const Warp& w, const Paint& p, const Vec3& c, const Vec3& h, float r, int faces, float puff, float rx, float ry, float rz) {
    With k; G.warp = comp(w, atRot(c,rx,ry,rz)); G.paint = p; addBox(h,r,faces,puff);
}
void pouch(const Warp& w, Vec3 col, const Vec3& c, const Vec3& h, float flap, bool tab) {
    placed(w, nylon(col), c, h, .009f, 63-32, .006f);
    if (flap > 0) {
        placed(w, nylon(col*1.06f), c + Vec3(0,h.y-flap*.5f+.004f,.0055f), Vec3(h.x+.003f,flap*.5f,h.z), .007f, 63-32, .003f);
        if (tab) { placed(w, strap(col*.8f), c + Vec3(0,h.y-flap-.006f,h.z+.0075f), Vec3(.011f,.018f,.0022f), .002f);
                   placed(w, polymer(kGear,.6f), c + Vec3(0,h.y-flap-.028f,h.z+.0060f), Vec3(.012f,.006f,.004f), .002f); }
    }
}
void magBody(const Warp& w, const Vec3& c, float hx, float hz, float len, Paint p) {
    placed(w, p, c + Vec3(0,len*.5f,0), Vec3(hx,len*.5f,hz), .004f);
    for (int k = 0; k < 3; ++k) placed(w, p, c + Vec3(0,len-.010f-.013f*k,0), Vec3(hx+.0012f,.0030f,hz+.0012f), .0018f);
}
void ringStrap(const Loft& L, float y, float off, float hw, float ht, Paint p, float tiltF, float step) {
    With k; G.paint = p; std::vector<Vec3> pts, out; int n = 48;
    for (int i = 0; i < n; ++i) { float u = (float)i/n; float t = L.tOfY(y + tiltF*std::cos(2*kPi*u)); Vec3 N = L.N(u,t); pts.push_back(L.P(u,t) + N*off); out.push_back(N); }
    addSweep(pts,out,hw,ht,true,step);
}
void buckle(const Warp& w, const Vec3& c, float hx, float hy) {
    placed(w, polymer(kGear,.5f), c, Vec3(hx,hy,.0045f), .003f);
    placed(w, polymer(kGear*.7f,.6f), c + Vec3(0,0,.0035f), Vec3(hx*.62f,hy*.55f,.0025f), .0015f);
    placed(w, polymer(kGear,.5f), c + Vec3(hx*.92f,0,0), Vec3(hx*.14f,hy*1.12f,.0055f), .003f);
    placed(w, polymer(kGear,.5f), c + Vec3(-hx*.92f,0,0), Vec3(hx*.14f,hy*1.12f,.0055f), .003f);
}
