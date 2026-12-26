#include "CityRender.h"
#include "LandHeight.h"
#include "Facades.h"
#include "StreetKinds.h"
#include "../render/MeshBuilder.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

const Vec3 up(0,1,0);
const Vec3 rail(.074f,.062f,.044f);                      // black paint, a warm one: a cold one turns navy under the sky
const Vec3 limestone(.415f,.382f,.325f);
const Vec3 granite(.250f,.236f,.217f);
const Vec3 walnut(.128f,.058f,.030f);

// Set while only half of a facade is wanted. Every triangle goes through quad().
thread_local const SimpleMeshData* t_only = nullptr;
thread_local const SimpleMeshData* t_skip = nullptr;
bool unwanted(const SimpleMeshData& m) { return (t_only && &m != t_only) || &m == t_skip; }

// Corners are counter-clockwise viewed from outside. Stone uses metres.
// Glass gets one full panel and integer repeat offsets for the room hash.
void quad(SimpleMeshData& m, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 color, int room = -1) {
    if (unwanted(m)) return;
    const auto start = (uint32_t)m.verts.size();
    const Vec3 tangent = normalize(b-a);
    SimpleVertex v;
    v.nrm = normalize(cross(tangent, d-a));
    v.col = color;
    v.tan[0] = (int8_t)std::round(tangent.x*127);
    v.tan[1] = (int8_t)std::round(tangent.y*127);
    v.tan[2] = (int8_t)std::round(tangent.z*127);
    v.tan[3] = 127;
    const Vec3 bitangent = cross(v.nrm, tangent);
    const Vec3 corners[] = {a,b,c,d};
    for (int k = 0; k < 4; ++k) {
        v.pos = corners[k];
        if (room >= 0) {
            // Repeat zero is reserved for ordinary opaque door panels.
            v.uv[0] = float(room > 0 ? 2 + room % 41 : 0) + ((k==1 || k==2) ? .5f : -.5f);
            v.uv[1] = float((room / 41) % 41) + (k>=2 ? .5f : -.5f);
        } else {
            v.uv[0] = dot(v.pos, tangent);
            v.uv[1] = dot(v.pos, bitangent);
        }
        m.verts.push_back(v);
    }
    m.idx.insert(m.idx.end(), {start,start+1,start+2, start,start+2,start+3});
}

void face(SimpleMeshData& m, Vec3 p, Vec3 x, Vec3 y, Vec3 color, int room = -1) {
    quad(m, p-x-y, p+x-y, p+x+y, p-x+y, color, room);
}

void solid(SimpleMeshData& m, Vec3 p, Vec3 x, Vec3 y, Vec3 z, Vec3 color) {
    if (unwanted(m)) return;
    face(m,p+z, x, y,color);
    face(m,p-z,-x, y,color);
    face(m,p+x,-z, y,color);
    face(m,p-x, z, y,color);
    face(m,p+y, x,-z,color);
    face(m,p-y, x, z,color);
}

// Local coordinates are across the wall, up, and out toward the pavement.
// The right vector changes sign at the rear, keeping all faces outward.
struct Wall {
    Vec3 origin, right, out;
    Vec3 at(float x, float y, float z) const { return origin + right*x + up*y + out*z; }
    void box(SimpleMeshData& m, float x,float y,float z, float w,float h,float d, Vec3 tint) const {
        solid(m,at(x,y,z),right*w,up*h,out*d,tint);
    }
    void slope(SimpleMeshData& m, float x, float y0,float z0, float y1,float z1,
               float w,float thickness, Vec3 tint) const {
        const Vec3 run = (out*(z1-z0)+up*(y1-y0))*.5f;
        const Vec3 normal = normalize(cross(run,right));
        solid(m,at(x,(y0+y1)*.5f,(z0+z1)*.5f),right*w,normal*thickness,run,tint);
    }
};

// The front doors of a street: every house painted its own, most of them dark.
Vec3 doorPaint(const Wall& wall) {
    static const Vec3 coats[] = { walnut, Vec3(.022f,.021f,.020f), Vec3(.026f,.060f,.036f), Vec3(.150f,.022f,.018f), walnut*1.7f, Vec3(.030f,.045f,.085f), walnut*.7f, Vec3(.070f,.095f,.080f), Vec3(.205f,.150f,.085f) };
    const uint32_t h = (uint32_t)(int)std::lround(wall.origin.x*2.1f)*73856093u ^ (uint32_t)(int)std::lround(wall.origin.z*2.3f)*19349663u;
    return coats[(h >> 7) % (uint32_t)(sizeof(coats)/sizeof(coats[0]))];
}

#include "StreetFurniture.inl"

void stoop(CityBatches& m, const Wall& wall, bool detailed) {
    // Landing and four risers contained within the original 2.3 x 2.0 stoop.
    for (int i=0; i<4; ++i) {
        float h = .76f - .19f*i;
        float d = i==0 ? .97f : .36f;
        float z = i==0 ? .485f : .79f+.36f*i;
        wall.box(m.masonry,0,h*.5f,z,1.15f,h*.5f,d*.5f,granite);
        wall.box(m.masonry,0,h-.025f,z+.5f*d,1.16f,.026f,.041f,limestone);
    }
    face(m.oak,wall.at(0,1.79f,.055f),wall.right*.595f,up*1.03f,doorPaint(wall),0);
    wall.box(m.masonry,0,2.94f,.115f,.85f,.12f,.19f,limestone);
    wall.box(m.masonry,0,3.075f,.135f,.94f,.032f,.25f,granite);
    for (int s : {-1,1}) {
        wall.box(m.masonry,.69f*s,1.79f,.066f,.095f,1.03f,.10f,limestone);
        wall.box(m.iron,1.01f*s,1.135f,.10f,.032f,.385f,.032f,rail);
        wall.box(m.iron,1.01f*s,1.53f,.47f,.042f,.033f,.42f,rail);
        wall.slope(m.iron,1.01f*s,1.53f,.89f,.96f,1.98f,.042f,.033f,rail);
        for (int i=0; i<4; ++i) {
            float z=.89f+i*.36f, y=.76f-.19f*i;
            wall.box(m.iron,1.01f*s,y+.37f,z,.032f,.395f,.032f,rail);
            if (detailed && i<3)
                wall.box(m.iron,1.01f*s,y+.21f,z+.18f,.015f,.46f,.015f,rail);
        }
    }
}

// A sheet between any four points, turned to be seen from `toward`.
void sheet(SimpleMeshData& m, const Vec3& toward, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 tint) {
    if (dot(cross(b-a,d-a),toward) < 0) std::swap(b,d);
    quad(m,a,b,c,d,tint);
}
// Turned iron and zinc: `n` sides, light going round it, open at both ends.
void drum(SimpleMeshData& m, const Vec3& foot, float r0, float r1, float high, int n, Vec3 tint) {
    if (unwanted(m)) return;
    for (int i=0; i<n; ++i) {
        const float a=TWO_PI*(float)i/(float)n, b=TWO_PI*(float)(i+1)/(float)n;
        const Vec3 p(std::sin(a),0,std::cos(a)), q(std::sin(b),0,std::cos(b));
        const size_t first=m.verts.size();
        quad(m,foot+p*r0,foot+q*r0,foot+q*r1+up*high,foot+p*r1+up*high,tint);
        for (int k=0; k<4; ++k) m.verts[first+(size_t)k].nrm = (k==1||k==2) ? q : p;
    }
}
void lid(SimpleMeshData& m, const Vec3& c, float r, float rise, int n, Vec3 tint) {
    if (unwanted(m)) return;
    for (int i=0; i<n; i+=2) {
        auto rim=[&](int k) { const float a=TWO_PI*(float)k/(float)n; return c+Vec3(std::sin(a),0,std::cos(a))*r; };
        const size_t first=m.verts.size();
        quad(m,c+up*rise,rim(i),rim(i+1),rim(i+2),tint);
        for (int k=0; k<4; ++k) m.verts[first+(size_t)k].nrm = normalize(up*r*1.6f+(m.verts[first+(size_t)k].pos-c));
    }
}

// What lies beside a stoop: the way down to the cellar. A sloping pair of steel leaves
// between stone cheeks, or a railed-off area with the ash cans in it. The place is the
// one the plain block had: 1.4 wide, a metre out from the wall.
void areaway(CityBatches& m, const Wall& wall, float x) {
    const Vec3& o=wall.origin;
    const uint32_t h=((uint32_t)(int)std::lround(o.x*3.1f)*73856093u ^ (uint32_t)(int)std::lround(o.z*2.7f)*19349663u)*2654435761u >> 9;
    static const Vec3 leafs[] = { Vec3(.115f,.120f,.122f), Vec3(.060f,.075f,.066f), Vec3(.150f,.142f,.130f), Vec3(.120f,.052f,.040f), Vec3(.050f,.055f,.062f) };
    const Vec3 steel=leafs[(h>>5)%5];
    const Vec3& right=wall.right; const Vec3& out=wall.out;
    auto P=[&](float a,float b,float c) { return wall.at(x+a,b,c); };
    if (h%5 < 3) {
        // The leaves fall from .60 at the wall to .27 at the kerb; the cheeks stand a hand above them.
        const float back=.03f, front=1.05f, top=.60f, low=.27f, t=.105f, lip=.055f;
        auto y=[&](float z) { return top+(low-top)*(z-back)/(front-back); };
        const Vec3 slope=normalize(up*(front-back)+out*(top-low));
        for (float s : {-1.f,1.f}) {
            const float a=s*.70f, b=s*(.70f-t), c=s*(.70f-.018f), e=s*(.70f-t+.018f);
            const float z=front+.02f, yb=y(back)+lip, yf=y(front)+lip;
            sheet(m.masonry,right*s,P(a,0,back),P(a,0,z),P(a,yf-.02f,z),P(a,yb-.02f,back),granite);
            sheet(m.masonry,right*-s,P(b,.1f,back),P(b,.1f,z),P(b,yf-.02f,z),P(b,yb-.02f,back),granite);
            sheet(m.masonry,out,P(a,0,z),P(b,0,z),P(b,yf-.02f,z),P(a,yf-.02f,z),granite);
            // The arris is rounded by a hundred years of deliveries.
            sheet(m.masonry,right*s+up,P(a,yf-.02f,z),P(a,yb-.02f,back),P(c,yb,back),P(c,yf,z-.018f),limestone);
            sheet(m.masonry,right*-s+up,P(b,yf-.02f,z),P(b,yb-.02f,back),P(e,yb,back),P(e,yf,z-.018f),limestone);
            sheet(m.masonry,slope,P(c,yf,z-.018f),P(e,yf,z-.018f),P(e,yb,back),P(c,yb,back),limestone);
            sheet(m.masonry,out+up,P(a,yf-.02f,z),P(b,yf-.02f,z),P(e,yf,z-.018f),P(c,yf,z-.018f),limestone);
        }
        const float w=.70f-t;
        sheet(m.masonry,out,P(-w,0,front),P(w,0,front),P(w,low-.03f,front),P(-w,low-.03f,front),granite);
        sheet(m.masonry,up,P(-w,low-.03f,front),P(w,low-.03f,front),P(w,low-.03f,front-.12f),P(-w,low-.03f,front-.12f),limestone);
        for (float s : {-1.f,1.f}) {
            const float a=s*.006f, b=s*(w-.004f), z0=back+.02f, z1=front-.03f, thick=.016f;
            auto Q=[&](float u,float z,float lift) { return P(u,y(z),z)+slope*lift; };
            sheet(m.iron,slope,Q(a,z0,0),Q(b,z0,0),Q(b,z1,0),Q(a,z1,0),steel);
            sheet(m.iron,out,Q(a,z1,-thick),Q(b,z1,-thick),Q(b,z1,0),Q(a,z1,0),steel*.7f);
            // Folded rims, the raised bars people do not slip on, a ring to lift it by, hinges.
            const float n0=a+s*.012f, n1=b-s*.012f;
            auto bar=[&](float u0,float v0,float u1,float v1) {
                const float lift=.010f; const Vec3 c=(Q(u0,v0,0)+Q(u1,v1,0))*.5f;
                const Vec3 p=Q(u0,v0,0), q=Q(u1,v0,0), r=Q(u1,v1,0), d=Q(u0,v1,0);
                auto raise=[&](const Vec3& k) { return k+slope*lift+(c-k)*.02f; };
                sheet(m.iron,slope,raise(p),raise(q),raise(r),raise(d),steel*1.35f);
                sheet(m.iron,out+slope*.4f,d,r,raise(r),raise(d),steel);
                sheet(m.iron,right+slope*.4f,(dot(q-p,right)>0?q:p),(dot(q-p,right)>0?r:d),raise(dot(q-p,right)>0?r:d),raise(dot(q-p,right)>0?q:p),steel);
                sheet(m.iron,slope*.4f-right,(dot(q-p,right)>0?p:q),(dot(q-p,right)>0?d:r),raise(dot(q-p,right)>0?d:r),raise(dot(q-p,right)>0?p:q),steel*.8f);
            };
            bar(n0,z0+.01f,n0+s*.030f,z1-.01f); bar(n1-s*.030f,z0+.01f,n1,z1-.01f);
            bar(n0+s*.035f,z1-.045f,n1-s*.035f,z1-.012f); bar(n0+s*.035f,z0+.012f,n1-s*.035f,z0+.045f);
            for (int i=1; i<6; ++i) { const float z=z0+(z1-z0)*(float)i/6.f; bar(n0+s*.055f,z-.007f,n1-s*.055f,z+.007f); }
            const float hx=a+s*.075f, hz=z1-.16f;
            for (float d : {-.045f,.045f}) wall.box(m.iron,x+hx,y(hz+d)+.018f,hz+d,.008f,.022f,.008f,rail);
            wall.box(m.iron,x+hx,y(hz)+.040f,hz,.008f,.008f,.053f,rail);
            for (float z : {z0+.13f,z1-.13f}) wall.box(m.iron,x+s*(w-.02f),y(z)+.014f,z,.030f,.012f,.035f,rail);
        }
        return;
    }
    // The area: a stone kerb on three sides, railings let into it, two steel leaves flush in
    // the flags, and what stands about there.
    const float z1=1.02f, k=.070f;
    auto kerb=[&](float x0,float x1,float za,float zb) {
        const float c=.018f, hi=.17f;
        const Vec3 a0=P(x0,0,za), b0=P(x1,0,za), c0=P(x1,0,zb), d0=P(x0,0,zb);
        const Vec3 u=up*(hi-c), v=up*hi, i=right*c, j=out*c;
        sheet(m.masonry,out,d0,c0,c0+u,d0+u,granite);        sheet(m.masonry,-out,a0,b0,b0+u,a0+u,granite);
        sheet(m.masonry,right,b0,c0,c0+u,b0+u,granite);      sheet(m.masonry,-right,a0,d0,d0+u,a0+u,granite);
        sheet(m.masonry,out+up,d0+u,c0+u,c0+v-i-j,d0+v+i-j,limestone);   sheet(m.masonry,up-out,a0+u,b0+u,b0+v-i+j,a0+v+i+j,limestone);
        sheet(m.masonry,right+up,b0+u,c0+u,c0+v-i-j,b0+v-i+j,limestone); sheet(m.masonry,up-right,a0+u,d0+u,d0+v+i-j,a0+v+i+j,limestone);
        sheet(m.masonry,up,a0+v+i+j,b0+v-i+j,c0+v-i-j,d0+v+i-j,limestone);
    };
    kerb(-.72f,.72f,z1-k,z1+k);
    kerb(-.72f,-.72f+2*k,.04f,z1-k); kerb(.72f-2*k,.72f,.04f,z1-k);
    const float fx=.72f-k, head=1.02f;
    // A paling: square iron with a spear on it.
    auto paling=[&](float px,float pz,float r,float high,float spear) {
        const Vec3 c=P(px,0,pz), X=right*r, Z=out*r;
        for (int i=0; i<4; ++i) {
            const Vec3 n = i==0?out: i==1?right: i==2?-out: -right, e = i==0||i==2 ? X : Z, f = i==0?Z: i==1?X: i==2?-Z: -X;
            sheet(m.iron,n,c+f-e+up*.16f,c+f+e+up*.16f,c+f+e+up*high,c+f-e+up*high,rail);
            sheet(m.iron,n+up*.2f,c+(f-e)*1.7f+up*(high+spear*.25f),c+(f+e)*1.7f+up*(high+spear*.25f),c+up*(high+spear),c+up*(high+spear),rail);
            sheet(m.iron,n-up*.3f,c+f-e+up*high,c+f+e+up*high,c+(f+e)*1.7f+up*(high+spear*.25f),c+(f-e)*1.7f+up*(high+spear*.25f),rail);
        }
    };
    for (float ry : {.30f,.90f}) {
        wall.box(m.iron,x,ry,z1,fx,.012f,.018f,rail);
        for (float s : {-1.f,1.f}) wall.box(m.iron,x+s*fx,ry,.5f*(z1+.06f),.018f,.012f,.5f*(z1-.06f),rail);
    }
    for (int i=1; i<10; ++i) paling(-fx+2*fx*(float)i/10.f,z1,.0085f,head-.05f,.09f);
    for (float s : {-1.f,1.f}) {
        for (int i=1; i<7; ++i) paling(s*fx,z1-(z1-.08f)*(float)i/7.f,.0085f,head-.05f,.09f);
        paling(s*fx,z1,.022f,head,.12f); paling(s*fx,.085f,.022f,head,.12f);
    }
    for (float s : {-1.f,1.f}) {
        sheet(m.iron,up,P(s*.01f,.022f,.16f),P(s*.46f,.022f,.16f),P(s*.46f,.022f,.72f),P(s*.01f,.022f,.72f),steel);
        wall.box(m.iron,x+s*.09f,.030f,.60f,.012f,.008f,.045f,rail);
    }
    const Vec3 zinc(.36f,.37f,.37f);
    const int cans=1+(int)((h>>9)%2);
    for (int i=0; i<cans; ++i) {
        const Vec3 c=P((i?.27f:-.25f)+.03f*(float)((h>>(11+i))%3),.02f,.30f+.05f*(float)((h>>(14+i))%3));
        drum(m.iron,c,.185f,.205f,.27f,12,zinc); drum(m.iron,c+up*.27f,.213f,.213f,.022f,12,zinc*1.1f); drum(m.iron,c+up*.292f,.205f,.222f,.28f,12,zinc);
        drum(m.iron,c+up*.555f,.236f,.238f,.045f,12,zinc*1.05f); lid(m.iron,c+up*.600f,.238f,.055f,12,zinc*1.1f);
        wall.box(m.iron,dot(c-wall.origin,right),.692f,dot(c-wall.origin,out),.055f,.008f,.010f,zinc*.7f);
    }
}

void balcony(CityBatches& m, const Wall& wall, float x,float y) {
    wall.box(m.iron,x,y,.55f,1.15f,.064f,.55f,rail);
    wall.box(m.iron,x,y+.94f,1.065f,1.15f,.034f,.037f,rail);
    wall.box(m.iron,x,y+.26f,1.064f,1.135f,.021f,.026f,rail);
    for (int j=-6; j<=6; ++j)
        wall.box(m.iron,x+j*.185f,y+.48f,1.059f,.017f,.44f,.017f,rail);
    for (int s : {-1,1}) {
        wall.slope(m.iron,x+s*.90f,y-.44f,0,y-.06f,.86f,.035f,.03f,rail);
        wall.box(m.iron,x+s*1.11f,y+.94f,.51f,.035f,.034f,.516f,rail);
        for (int i=0; i<5; ++i)
            wall.box(m.iron,x+s*1.11f,y+.48f,.068f+i*.20f,.019f,.44f,.019f,rail);
    }
}

enum Room { Home=1, Office, Store, Cafe, Gallery };

void window(CityBatches& m, const Wall& wall, float x, float y, float w, float h, int id, Room kind) {
    // The panel albedo replaces vertex colour. Use that channel for the
    // physical aperture and room type, scaled to a muted blue fallback
    // when tile textures are disabled. See shaders/interior.hlsli.
    const Vec3 data = Vec3(2*w,2*h,float(kind)+1.f) / 16.f;
    face(m.glass,wall.at(x,y,kind>=Store ? .052f : .033f),wall.right*w,up*h,data,id);
}

void shop(CityBatches& m, const Wall& wall, float x, float width, int variant, int id) {
    const Vec3 colors[] = {Vec3(.055f,.146f,.14f),Vec3(.39f,.065f,.055f),
                           Vec3(.083f,.108f,.19f),Vec3(.46f,.22f,.054f)};
    const Vec3 canvas=colors[variant%4];
    const Room display[] = {Cafe,Store,Gallery};
    m.shopfronts.push_back(wall.at(x,1.73f,1.38f));
    const int panes=std::max(2,int(width*1.8f));
    const float w = width/panes;
    for (int i=0; i<panes; ++i) {
        const float px = x-width+(2*i+1)*w;
        window(m,wall,px,1.45f,w,1.02f,id+i,display[variant%3]);
    }
    for (int i=0; i<=panes; ++i)
        wall.box(m.iron,x-width+2*w*i,1.45f,.065f,.036f,1.04f,.044f,rail);
    wall.box(m.masonry,x,.215f,.085f,width+.08f,.215f,.113f,granite);
    wall.box(m.iron,x,2.07f,.076f,width,.037f,.039f,rail);
    const int stripes = (variant%3==0) ? 1 : 2*panes+3;
    const float strip = (width+.10f)/stripes;
    // Cut a two-sided sheet into colour bands. Adjacent stripes have no
    // end faces, saving 16 triangles per stripe on long retail frontages.
    const Vec3 incline = up*.19f-wall.out*.52f;
    for (int i=0; i<stripes; ++i) {
        const float sx = x+(2*i+1-stripes)*strip;
        const Vec3 color=(i&1) ? Vec3(.70f,.611f,.465f) : canvas;
        for (int side : {-1,1}) {
            const Vec3 band = wall.right*(strip*side);
            face(m.fabric,wall.at(sx,2.51f,.52f),band,incline,color);
            face(m.fabric,wall.at(sx,2.24f,1.04f),band,up*.08f,color);
        }
    }
    wall.box(m.fabric,x,2.156f,1.035f,width+.10f,.014f,.025f,canvas);
}

void facade(CityBatches& m, const CityFacade& b, int id) {
    const int variant = std::abs(b.variant);
    const bool tower = b.kind==CityFacade::Tower;
    const bool campus = b.kind==CityFacade::Campus;
    const float height = b.half.y*2;
    const float base = b.upper ? 0.0f : tower ? 4.1f : campus ? 3.55f : 3.20f;
    const float pitch = tower ? 3.40f : campus ? 3.46f : 2.73f;
    const int floors = std::max(1, int(std::round((height-base)/pitch)));
    const float step = (height-base)/floors;
    const float h = step * (tower ? .39f : .312f);
    const Vec3 center = b.center-up*b.half.y;
    const Vec3 trim = (variant%3==0) ? granite : limestone;
    const Vec3 side = cross(up,b.out);
    int nextRoom = id*163;
    int faceBit = 1;
    for (Vec3 normal : {b.out,-b.out,side,-side}) {
        const bool wanted = (b.faces & faceBit) != 0;
        faceBit <<= 1;
        if (!wanted) continue;
        const bool front = dot(normal,b.out)>.5f;
        const bool crossStreet = std::fabs(dot(normal,side))>.5f;
        const Vec3 right = cross(up,normal);
        const float across=std::fabs(dot(b.half,right));
        const Wall wall{center+normal*std::fabs(dot(b.half,normal)),right,normal};
        // The original fire escape and areaway use positive and negative
        // world axes. Mirror those along the local axis at opposite walls.
        const float sign = right.x + right.z;
        const float edge = tower ? .36f : .48f;
        const float bay = tower ? 2.25f : campus ? 2.50f : crossStreet ? 2.82f : 2.08f;
        const int cols=std::max(2,int(std::round((across-edge)*2/bay)));
        const float dx=(across-edge)*2/cols;
        const float w=tower ? dx*((variant&1) ? .43f : .376f) :
                              std::min(dx*.335f, .57f+.044f*(variant%3));
        const bool balconyFront = front && b.kind==CityFacade::Brownstone &&
                                  b.detail && (variant%2==1);
        if (!b.upper) wall.box(m.masonry,0,base-.01f,.067f,across,.076f,.105f,trim);
        wall.box(m.masonry,0,height-.16f,.065f,across,.095f,.129f,trim);
        for (int s : {-1,1}) {
            // Full-height masonry piers turn the corner without meeting on
            // the same polygon. Bands project farther than their faces.
            wall.box(m.masonry,s*(across-.154f),height*.5f,.048f,
                     .150f,height*.5f,.052f,trim*.90f);
        }
        for (int row=0; row<floors; ++row) {
            const float y=base+step*(row+.5f);
            if ((tower && (row+1)%4==0) || (campus && row>0))
                wall.box(m.masonry,0,y-step*.5f,.059f,across,.07f,.09f,trim);
            for (int i=0; i<cols; ++i) {
                float x=dx*(i-(cols-1)*.5f);
                if (campus && front && row==0 && std::fabs(x)<5.15f) continue;
                window(m,wall,x,y,w,h,++nextRoom,tower?Office:Home);
                // High rises share continuous vertical ribs. A single pane
                // costs two triangles regardless of the building's height.
                if (!tower) {
                    wall.box(m.masonry,x,y-h-.049f,.071f,w+.094f,.055f,.118f,trim);
                    if (front || (b.detail && variant%3==1)) {
                        wall.box(m.masonry,x,y+h+.055f,.047f,w+.084f,.062f,.087f,trim);
                        if (variant%3==2 && front)
                            wall.box(m.masonry,x,y+h+.083f,.11f,.109f,.10f,.066f,limestone);
                    }
                }
            }
            if (balconyFront) balcony(m,wall,across*.42f*sign,y-h-.078f);
        }
        if (tower) {
            for (int i=1; i<cols; ++i)
                wall.box(m.masonry,dx*(i-cols*.5f),(base+height)*.5f,.055f,
                         .067f,(height-base)*.5f,.072f,trim);
        }
        if (b.upper) continue;
        if (front && b.kind==CityFacade::Brownstone) {
            stoop(m,wall,b.detail);
            if (b.detail) areaway(m,wall,-across*.55f*sign);
        }
        if (front && tower) {
            if (b.detail && height<24.f) {
                // Two rows of warm bulbs on the projecting theatre marquee.
                for (int j=-16;j<=16;++j) for (int k : {-1,1}) {
                    Vec3 p=wall.at(across*.68f*j/16,3.8f+.31f*k,2.665f);
                    face(m.lenses,p,right*.048f,up*.047f,Vec3(1,.55f,.20f));
                }
            }
            for (int s : {-1,1}) {
                face(m.oak,wall.at(s*.62f,1.44f,.067f),right*.62f,up*1.44f,walnut,0);
                wall.box(m.masonry,s*1.37f,1.95f,.068f,.13f,1.95f,.159f,trim);
            }
            wall.box(m.iron,0,3.08f,.80f,1.76f,.098f,.80f,rail);
            wall.box(m.masonry,0,3.56f,.07f,1.43f,.37f,.094f,trim);
        }
        for (int s : {-1,1}) {
            float inner = front ? (campus ? 5.28f : tower ? 1.90f : 1.34f) : .15f;
            const float span = across-edge-inner;
            if (span<.55f) continue;
            const float middle = s*(inner+span*.5f);
            bool shopfront = front && !campus && (tower || variant%4==2 ||
                             (variant%3==1 && s*sign<0));
            if (shopfront && span>1.2f) {
                shop(m,wall,middle,span*.5f-.115f,variant,nextRoom+1);
                nextRoom += 13;
                if (tower) {
                    wall.box(m.masonry,middle,3.34f,.065f,span*.5f,.57f,.088f,trim);
                    const float width=std::min(6.1f,span-.32f);
                    const int shops[] = {0,1,2,4,5};
                    if (width>2.3f) {
                        const float height=width/6.f;
                        wall.box(m.hardware,middle,3.34f,.22f,width*.5f+.065f,height*.5f+.055f,.072f,rail);
                        signPanel(m.signs,wall.at(middle,3.34f,.30f),normal,width,height,
                             shops[(variant+(s>0?2:0))%5],6);
                    }
                }
            } else {
                int n=std::max(1,int(std::round(span/2.08f)));
                for (int j=0; j<n; ++j) {
                    float x=middle+(j-(n-1)*.5f)*span/n;
                    float hw=std::min(w,span*.35f/n);
                    float y=base*.53f, hh=base*.29f;
                    window(m,wall,x,y,hw,hh,++nextRoom,tower?Office:Home);
                    wall.box(m.masonry,x,y-hh-.05f,.066f,hw+.07f,.063f,.106f,trim);
                }
            }
        }
    }
}

void lantern(CityBatches& m, const CityLamp& lamp) {
    // Light and emissive lens stay in main. Keep the casing out of the
    // shadow passes so a post cannot eclipse its own point light.
    Wall wall{Vec3(lamp.pos.x,0,lamp.pos.z),Vec3(1,0,0),Vec3(0,0,1)};
    const float y=lamp.pos.y;
    const float base = std::min(.55f,y*.45f);
    wall.box(m.iron,0,(y-.10f)*.5f,0,.063f,(y-.10f)*.5f,.063f,rail);
    wall.box(m.iron,0,base*.5f,0,.132f,base*.5f,.132f,rail);
    wall.box(m.iron,0,.072f,0,.179f,.072f,.179f,rail);
    wall.box(m.iron,0,base+.025f,0,.146f,.029f,.146f,rail);
    wall.box(m.iron,0,y-.148f,0,.195f,.048f,.195f,rail);
    wall.box(m.iron,0,y+.134f,0,.224f,.035f,.224f,rail);
    wall.box(m.iron,0,y+.20f,0,.131f,.038f,.131f,rail);
    for (int x : {-1,1}) for (int z : {-1,1})
        wall.box(m.iron,x*.162f,y,z*.162f,.018f,.102f,.018f,rail);
}

void park(CityBatches& m, const City& city) {
    // Masonry between the existing piers. Build both spandrels and the
    // soffit explicitly so the opening reads as an arch from either walk.
    auto& stone = m.masonry;
    const Vec3 z(0,0,1);
    Vec3 center = city.arch()+up*6.90f;
    constexpr int segments = 30;
    for (int i=0; i<segments; ++i) {
        auto arc = [&](int k, float r) {
            float a=PI*(float(k)/segments-.5f);
            return center+Vec3(std::sin(a)*r,std::cos(a)*r,0);
        };
        const Vec3 a=arc(i,4.17f), b=arc(i+1,4.17f);
        quad(stone,a-z*.80f,b-z*.80f,b+z*.80f,a+z*.80f,limestone);
        for (float s : {-1.f,1.f}) {
            const Vec3 shift=z*(s*.80f);
            const Vec3 l=s>0?a:b, r=s>0?b:a;
            quad(stone,l+shift,r+shift,Vec3(r.x,11.74f,r.z)+shift,
                 Vec3(l.x,11.74f,l.z)+shift,limestone);
            Vec3 edge = z*(s*.945f);
            Vec3 lo=arc(s>0?i:i+1,4.59f), ro=arc(s>0?i+1:i,4.59f);
            quad(stone,l+edge,r+edge,ro+edge,lo+edge,limestone*((i&1)?.87f:1.f));
            quad(stone,r+edge,l+edge,l+shift,r+shift,limestone);
            quad(stone,lo+edge,ro+edge,ro+shift,lo+shift,limestone);
        }
    }
    Wall wall{city.arch(),Vec3(1,0,0),z};
    for (int s : {-1,1}) {
        wall.box(stone,5.05f*s,6.79f,0,1.02f,.131f,1.01f,limestone);
        wall.box(stone,5.05f*s,1.07f,0,1.10f,.123f,1.05f,granite);
    }
    wall.box(stone,0,15.42f,0,6.26f,.127f,1.04f,limestone);

    // Concentric courses instead of overlapping square rim blocks.
    auto ring = [&](float inner,float outer,float bottom,float top,Vec3 tint) {
        for (int i=0; i<48; ++i) {
            auto rim = [&](int k,float radius,float h) {
                float a=TWO_PI*float(k%48)/48;
                return city.fountain()+Vec3(std::sin(a)*radius,h,std::cos(a)*radius);
            };
            Vec3 a=rim(i,outer,top), b=rim(i+1,outer,top);
            Vec3 c=rim(i+1,inner,top), d=rim(i,inner,top);
            quad(stone,a,b,c,d,tint);
            quad(stone,rim(i,outer,bottom),rim(i+1,outer,bottom),b,a,tint);
            quad(stone,rim(i+1,inner,bottom),rim(i,inner,bottom),d,c,tint);
        }
    };
    ring(3.03f,3.65f,0,.63f,granite);
    ring(2.98f,3.71f,.63f,.72f,limestone);
    ring(1.93f,2.37f,.05f,.38f,limestone);
}

} // namespace

void CityRender::bakeFacade(CityBatches& out, const CityFacade& f, int id, Part part) {
    t_only = part==Part::Glass ? &out.glass : nullptr;
    t_skip = part==Part::Relief ? &out.glass : nullptr;
    facade(out,f,id);
    t_only = t_skip = nullptr;
}
void CityRender::bakeFixture(CityBatches& out, const CityFixture& f) { streetFurniture(out,f); }
void CityRender::bakeLantern(CityBatches& out, const CityLamp& l) { lantern(out,l); }

bool CityRender::create(Renderer& gfx, const City& city, const std::vector<CityLamp>& lamps,
                        const SurfaceTexture& stone, const SurfaceTexture& windows,
                        const SurfaceTexture& door, const SurfaceTexture& wood,
                        const SurfaceTexture& metal, const SurfaceTexture& shopSigns,
                        const SurfaceTexture& wayfinding, const Facades* houses,
                        const SurfaceTexture* awnings) {
    CityBatches data;
    int id=0;
    if (houses) data.shopfronts = houses->shopfronts();
    else for (const CityFacade& b : city.facades())
        if (b.kind != CityFacade::Church) facade(data,b,++id);
    for (const CityLamp& lamp : lamps) {                     // a post stands on its street, on a hill too
        SimpleMeshData* const all[] = { &data.masonry, &data.glass, &data.oak, &data.iron, &data.fabric, &data.timber, &data.hardware, &data.signs, &data.directions, &data.lenses };
        const float land = Land::streetAt(lamp.pos.x, lamp.pos.z);
        size_t from[10];
        for (int i = 0; i < 10; ++i) from[i] = all[i]->verts.size();
        data.own(Vec3(lamp.pos.x,0,lamp.pos.z), [&] { lantern(data,lamp); });
        if (land != 0.0f) for (int i = 0; i < 10; ++i) for (size_t v = from[i]; v < all[i]->verts.size(); ++v) all[i]->verts[v].pos.y += land;
    }
    for (const CityFixture& item : city.fixtures()) streetFurniture(data,item);
    // Follow the actual tread bounds so the illuminated nosings never
    // affect the height query or project above the steps.
    for (const CityBox& b : city.boxes()) if (b.tread) {
        Vec3 lip=b.center+Vec3(0,b.half.y-.038f,-b.half.z-.006f);
        face(data.lenses,lip,Vec3(-b.half.x,0,0),up*.018f,Vec3(1,.018f,.012f));
    }
    if (city.hasParkArch()) park(data,city);
    return upload(gfx,data,CityTiles{&stone,&windows,&door,&wood,&metal,&shopSigns,&wayfinding,awnings});
}

bool CityRender::upload(Renderer& gfx, CityBatches& data, const CityTiles& tiles) {
    release();
    auto send = [&](GpuMesh& mesh, const SimpleMeshData& src) {
        if (src.idx.empty()) return true;
        mesh=gfx.createSimpleMesh(src.verts,src.idx);
        return mesh.vb && mesh.ib;
    };
    if (!send(masonry,data.masonry) || !send(glass,data.glass) ||
        !send(oak,data.oak) || !send(iron,data.iron) || !send(fabric,data.fabric) ||
        !send(timber,data.timber) || !send(hardware,data.hardware) || !send(lenses,data.lenses) ||
        !send(signs,data.signs) || !send(directions,data.directions)) {
        release();
        return false;
    }
    auto usable = [](const SurfaceTexture* t) { return t && t->valid() ? t : nullptr; };
    stoneTile = usable(tiles.stone);
    woodTile = usable(tiles.wood);
    metalTile = usable(tiles.metal);
    signTile = usable(tiles.signs);
    directionTile = usable(tiles.directions);
    awningTile = usable(tiles.awnings);
    shopfronts.swap(data.shopfronts);
    owned.swap(data.owned);
    windowTile = usable(tiles.windows);
    doorTile = usable(tiles.door);
    return true;
}

void CityRender::addShopLight(Renderer& gfx, const Vec3& camera, float lampDim) const {
    // One local spill light near the viewer. No extra shadow pass.
    if (!windowTile || lampDim < .001f || gfx.lightCount() >= kMaxLights) return;
    float best = 18.f * 18.f;
    const Vec3* closest = nullptr;
    for (const Vec3& pos : shopfronts) {
        float d = lengthSq(camera-pos);
        if (d < best) { best = d; closest = &pos; }
    }
    if (!closest) return;
    PunctualLight lamp;
    lamp.position = *closest;
    lamp.color = Vec3(1,.57f,.30f);
    lamp.intensity = 8.f*lampDim*saturate((18.f-std::sqrt(best))*.2f);
    lamp.range = 6.8f;
    gfx.addLight(lamp);
}

void CityRender::draw(Renderer& gfx, bool depthOnly, float lampDim) const {
    const bool shadows = depthOnly && !gfx.inDepthPrepass();
    auto drawBatch = [&](const GpuMesh& mesh, Material material, const SurfaceTexture* tile) {
        if (!mesh.vb) return;
        if (!depthOnly) {
            gfx.setSurface(tile);
            gfx.setMaterial(material);
        }
        gfx.drawStatic(mesh, Mat4::identity(), Vec3(1), depthOnly);
    };
    drawBatch(masonry, Materials::stone(), stoneTile);
    Material canvas = Materials::polymer();
    canvas.detail = Detail::Cloth; canvas.roughness = .90f;      // woven, not moulded: awnings looked like hide
    drawBatch(fabric, canvas, awningTile);
    drawBatch(timber, Materials::wood(), woodTile);
    drawBatch(hardware, Materials::gunmetal(), metalTile);
    // Flat panes cannot cast a useful shadow against a solid wall.
    if (!shadows) {
        Material glazing;
        glazing.roughness=.14f;
        glazing.reflectance=.72f;
        glazing.emissive=windowTile ? lampDim : 0;
        drawBatch(glass, glazing, windowTile);
        drawBatch(oak, Materials::wood(), doorTile);
        drawBatch(iron, Materials::gunmetal(), metalTile);
        Material enamel = Materials::polymer();
        enamel.roughness=.41f;
        enamel.emissive=.14f+.53f*lampDim;
        if (signTile) drawBatch(signs,enamel,signTile);
        if (directionTile) drawBatch(directions,enamel,directionTile);
        enamel.emissive=.6f+3.3f*lampDim;
        drawBatch(lenses,enamel,nullptr);
    }
    if (!depthOnly) gfx.setSurface(nullptr);
}

void CityRender::hide(const Vec3& foot, bool on) {
    GpuMesh* const all[CityBatches::kBatches] = { &masonry, &glass, &oak, &iron, &fabric, &timber, &hardware, &signs, &directions, &lenses };
    for (const CityBatches::Own& o : owned) if (sameFoot(o.foot, foot)) all[o.batch]->gap(o.first, o.count, on);
}

void CityRender::release() {
    masonry.release();
    glass.release();
    oak.release();
    iron.release();
    fabric.release();
    timber.release();
    hardware.release();
    signs.release();
    directions.release();
    lenses.release();
    woodTile = metalTile = signTile = directionTile = nullptr;
    shopfronts.clear();
    owned.clear();
    stoneTile = windowTile = doorTile = awningTile = nullptr;
}

} // namespace pm
