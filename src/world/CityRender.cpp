#include "CityRender.h"
#include "TowerPlan.h"
#include "BlockFronts.h"
#include "DuffyBlock.h"
#include "TimesScreens.h"
#include "../render/MeshBuilder.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <map>
#include <thread>

namespace pm {
namespace {

const Vec3 up(0,1,0);
const Vec3 rail(.055f,.067f,.075f);
const Vec3 limestone(.425f,.375f,.30f);
const Vec3 granite(.250f,.236f,.217f);
const Vec3 walnut(.128f,.058f,.030f);

struct Batches {
    SimpleMeshData masonry, brick, glass, oak, iron, fabric, fronts;
    bool hasFronts = false;
    Facing facing = Facing::Curtain;
    SimpleMeshData timber, tankStaves, hardware, signs, directions, lenses;
    bool hasCedar = false;
    SimpleMeshData localSigns;
    bool hasLocalSigns = false;
    SimpleMeshData fixtureSkin;
    bool hasFixtureSkin = false;
    SimpleMeshData cornerSkin;
    bool hasCornerSkin = false;
    bool skyline = false;
    SimpleMeshData covers[CityScreen::sheets];
    std::vector<Vec3> shopfronts;
    std::vector<CityFixture> subwayEntrances;
    std::map<uint32_t,std::vector<Mat4>> windowPlants;
    // Small relief, fittings and railings share one draw per city block.
    static constexpr float cell=36.f;
    std::map<std::pair<int,int>, SimpleMeshData> trim;
    SimpleMeshData& details(Vec3 p) {
        return trim[{int(std::floor(p.x/cell)),int(std::floor(p.z/cell))}];
    }
};

// Corners are counter-clockwise viewed from outside. Stone uses metres.
// Glass gets one full panel and integer repeat offsets for the room hash.
void quad(SimpleMeshData& m, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 color, int room = -1) {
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

#include "StreetFurniture.inl"
#include "FlowerBeds.inl"
#include "GardenLawns.inl"

void stoop(Batches& m, const Wall& wall, bool detailed) {
    // Landing and four risers contained within the original 2.3 x 2.0 stoop.
    for (int i=0; i<4; ++i) {
        float h = .76f - .19f*i;
        float d = i==0 ? .97f : .36f;
        float z = i==0 ? .485f : .79f+.36f*i;
        wall.box(m.masonry,0,h*.5f,z,1.15f,h*.5f,d*.5f,granite);
        wall.box(m.masonry,0,h-.025f,z+.5f*d,1.16f,.026f,.041f,limestone);
    }
    face(m.oak,wall.at(0,1.79f,.055f),wall.right*.595f,up*1.03f,walnut,0);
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

void balcony(Batches& m, const Wall& wall, float x,float y) {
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

enum Room { Home=1, Office, Store, Cafe, Gallery, CurtainOffice };

void window(Batches& m, const Wall& wall, float x, float y, float w, float h, int id, Room kind) {
    // The panel albedo replaces vertex colour. Use that channel for the
    // physical aperture and room type, scaled to a muted blue fallback
    // when tile textures are disabled. See shaders/interior.hlsli.
    const Vec3 data = Vec3(2*w,2*h,float(kind)+1.f) / 16.f;
    face(m.glass,wall.at(x,y,kind>=Store ? .052f : .033f),wall.right*w,up*h,data,id);
}

#include "Frontages.inl"

void shop(Batches& m, const Wall& wall, float x, float width, int variant, int id, int brand=-1, int print=-1) {
    const Vec3 colors[] = {Vec3(.055f,.146f,.14f),Vec3(.39f,.065f,.055f),
                           Vec3(.083f,.108f,.19f),Vec3(.46f,.22f,.054f)};
    const Vec3 tradeColors[]={Vec3(.022f,.119f,.062f),Vec3(.405f,.025f,.031f),
                             Vec3(.022f,.037f,.086f),brass,Vec3(.48f,.041f,.014f),Vec3(.027f,.097f,.12f)};
    const Vec3 canvas=brand>=0 ? tradeColors[brand] : colors[variant%4];
    const Room display[] = {Cafe,Store,Gallery};
    m.shopfronts.push_back(wall.at(x,1.73f,1.38f));
    const int panes=std::max(2,int(width*1.8f));
    const float w = width/panes;
    for (int i=0; i<panes; ++i) {
        const float px = x-width+(2*i+1)*w;
        const Room kind=brand<0 ? display[variant%3] :
                        (brand==0||brand==4) ? Cafe : brand==2 ? Gallery : Store;
        window(m,wall,px,1.45f,w,1.02f,id+i,kind);
    }
    for (int i=0; i<=panes; ++i)
        wall.box(m.iron,x-width+2*w*i,1.45f,.065f,.036f,1.04f,.044f,rail);
    wall.box(m.masonry,x,.215f,.085f,width+.08f,.215f,.113f,granite);
    wall.box(m.iron,x,2.07f,.076f,width,.037f,.039f,rail);
    if (brand>=0) shopTrim(m,wall,x,width,panes,canvas,brand);
    const int stripes = (brand==0 || brand==2 || brand==5) ? 2*panes+2 : 2*panes+3;
    const float strip = (width+.10f)/stripes;
    // Cut a two-sided sheet into colour bands. Adjacent stripes have no
    // end faces, saving 16 triangles per stripe on long retail frontages.
    // Leave room for subway globes and the route panel beneath the awning.
    float reach=1.04f;
    for (const CityFixture& gate : m.subwayEntrances) {
        const Vec3 offset=gate.base-wall.at(x,0,0);
        const bool parallel=std::fabs(dot(wall.out,gate.out))>.5f;
        const float extent=parallel?2.1f:1.32f, span=parallel?1.32f:2.1f;
        const float forward=dot(offset,wall.out);
        if (forward>0 && std::fabs(dot(offset,wall.right))<width+span+.18f)
            reach=std::min(reach,forward-extent-.18f);
    }
    if (reach<.24f) return;
    if(brand>=0) shopAwning(m,wall,x,canvas,brand,reach,stripes,strip,print);
    else for(int i=0;i<stripes;++i) {
        const Vec3 color=(i&1)?cream:canvas;
        const float sx=x+(2*i+1-stripes)*strip;
        for (int side : {-1,1}) {
            face(m.fabric,wall.at(sx,2.51f,reach*.5f),wall.right*(strip*side),up*.19f-wall.out*(reach*.5f),color);
            face(m.fabric,wall.at(sx,2.24f,reach),wall.right*(strip*side),up*.08f,color);
        }
    }
}

// The Theatre District supplies the whole exterior, including the wall
// behind the glass. Village buildings retain their original solid walls.
#include "ShowDistrict.inl"
#include "RoofDetails.inl"
#include "DistrictFinish.inl"
#include "TowerFacades.inl"
#include "DuffyFacades.inl"

void facade(Batches& m, const CityFacade& b, int id) {
    if (b.kind==CityFacade::Tower) {
        towerFacade(m,b,id);
        return;
    }
    const int variant = std::abs(b.variant);
    const bool campus = b.kind==CityFacade::Campus;
    const float height = b.half.y*2;
    const float base = campus ? 3.55f : 3.20f;
    const float pitch = campus ? 3.46f : 2.73f;
    const int floors = std::max(1, int(std::round((height-base)/pitch)));
    const float step = (height-base)/floors;
    const float h = step * .312f;
    const Vec3 center = b.center-up*b.half.y;
    const Vec3 trim = (variant%3==0) ? granite : limestone;
    const Vec3 side = cross(up,b.out);
    int nextRoom = id*163;
    for (Vec3 normal : {b.out,-b.out,side,-side}) {
        const bool front = dot(normal,b.out)>.5f;
        const bool crossStreet = std::fabs(dot(normal,side))>.5f;
        const Vec3 right = cross(up,normal);
        const float across=std::fabs(dot(b.half,right));
        const Wall wall{center+normal*std::fabs(dot(b.half,normal)),right,normal};
        // The original fire escape and areaway use positive and negative
        // world axes. Mirror those along the local axis at opposite walls.
        const float sign = right.x + right.z;
        const float edge = .48f;
        const float bay = campus ? 2.50f : crossStreet ? 2.82f : 2.08f;
        const int cols=std::max(2,int(std::round((across-edge)*2/bay)));
        const float dx=(across-edge)*2/cols;
        const float w=std::min(dx*.335f, .57f+.044f*(variant%3));
        const bool balconyFront = front && b.kind==CityFacade::Brownstone &&
                                  b.detail && (variant%2==1);
        wall.box(m.masonry,0,base-.01f,.067f,across,.076f,.105f,trim);
        wall.box(m.masonry,0,height-.16f,.065f,across,.095f,.129f,trim);
        for (int s : {-1,1}) {
            // Full-height masonry piers turn the corner without meeting on
            // the same polygon. Bands project farther than their faces.
            wall.box(m.masonry,s*(across-.154f),height*.5f,.048f,
                     .150f,height*.5f,.052f,trim*.90f);
        }
        for (int row=0; row<floors; ++row) {
            const float y=base+step*(row+.5f);
            if (campus && row>0)
                wall.box(m.masonry,0,y-step*.5f,.059f,across,.07f,.09f,trim);
            for (int i=0; i<cols; ++i) {
                float x=dx*(i-(cols-1)*.5f);
                if (campus && front && row==0 && std::fabs(x)<5.15f) continue;
                window(m,wall,x,y,w,h,++nextRoom,Home);
                wall.box(m.masonry,x,y-h-.049f,.071f,w+.094f,.055f,.118f,trim);
                if (front || (b.detail && variant%3==1)) {
                    wall.box(m.masonry,x,y+h+.055f,.047f,w+.084f,.062f,.087f,trim);
                    if (variant%3==2 && front)
                        wall.box(m.masonry,x,y+h+.083f,.11f,.109f,.10f,.066f,limestone);
                }
            }
            if (balconyFront) balcony(m,wall,across*.42f*sign,y-h-.078f);
        }
        if (front && b.kind==CityFacade::Brownstone) {
            stoop(m,wall,b.detail);
            if (b.detail) {
                const float x=-across*.55f*sign;
                wall.box(m.masonry,x,.28f,.55f,.70f,.28f,.50f,granite);
                wall.box(m.masonry,x,.578f,.55f,.73f,.024f,.53f,limestone);
            }
        }
        for (int s : {-1,1}) {
            float inner = front ? (campus ? 5.28f : 1.34f) : .15f;
            const float span = across-edge-inner;
            if (span<.55f) continue;
            const float middle = s*(inner+span*.5f);
            bool shopfront = front && !campus && (variant%4==2 ||
                             (variant%3==1 && s*sign<0));
            if (shopfront && span>1.2f) {
                shop(m,wall,middle,span*.5f-.115f,variant,nextRoom+1);
                nextRoom += 13;
            } else {
                int n=std::max(1,int(std::round(span/2.08f)));
                for (int j=0; j<n; ++j) {
                    float x=middle+(j-(n-1)*.5f)*span/n;
                    float hw=std::min(w,span*.35f/n);
                    float y=base*.53f, hh=base*.29f;
                    window(m,wall,x,y,hw,hh,++nextRoom,Home);
                    wall.box(m.masonry,x,y-hh-.05f,.066f,hw+.07f,.063f,.106f,trim);
                }
            }
        }
    }
}

void lantern(Batches& m, const CityLamp& lamp) {
    // Light and emissive lens stay in main. Keep the casing out of the
    // shadow passes so a post cannot eclipse its own point light.
    Wall wall{Vec3(lamp.pos.x,0,lamp.pos.z),Vec3(1,0,0),Vec3(0,0,1)};
    const float y=lamp.pos.y;
    const float base = std::min(.55f,y*.32f);
    const Vec3 enamel(.062f,.104f,.098f), bronze(.41f,.232f,.087f);
    turned(m.iron,wall.origin,enamel,{{0,.19f},{.055f,.19f},{.087f,.155f},
        {.133f,.144f},{base-.09f,.12f},{base-.06f,.146f},{base,.146f},
        {base+.035f,.096f},{base+.084f,.077f},{y-.36f,.053f},
        {y-.28f,.069f},{y-.188f,.174f},{y-.116f,.235f},{y-.096f,.239f}},12);
    for (float h : {base,y-.265f})
        tube(m.iron,wall.origin+up*h,wall.origin+up*(h+.022f),h==base?.127f:.092f,bronze,12);
    // The light's square diffuser sits just inside the four corner rails.
    for (int x : {-1,1}) for (int z : {-1,1}) {
        const Vec3 stem=wall.at(x*.168f,y,z*.168f);
        tube(m.iron,stem-up*.115f,stem+up*.14f,.016f,enamel);
    }
    turned(m.iron,lamp.pos,enamel,{{.106f,.261f},{.137f,.271f},{.17f,.27f},
        {.197f,.205f},{.279f,.105f},{.302f,.057f}},12);
    tube(m.iron,lamp.pos+up*.29f,lamp.pos+up*.35f,.057f,bronze,12);
    turned(m.iron,lamp.pos,enamel,{{.35f,.044f},{.41f,.015f},{.422f,.002f}},12);
}

void park(Batches& m, const City& city) {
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

bool CityRender::create(Renderer& gfx, const City& city, const std::vector<CityLamp>& lamps,
                        const SurfaceTexture& stone, const SurfaceTexture& windows,
                        const SurfaceTexture& door, const SurfaceTexture& wood,
                        const SurfaceTexture& metal, const SurfaceTexture& shopSigns,
                        const SurfaceTexture& wayfinding, const SurfaceTexture& bricks,
                        const SurfaceTexture& blades, const SurfaceTexture& petals,
                        const TimesScreens& artwork, const SurfaceTexture& cedar, const SurfaceTexture& lettering,
                        const SurfaceTexture& fixtureSurface, const SurfaceTexture& cornerSurface,
                        const SurfaceTexture& frontSurface) {
    release();
    Batches data;
    data.hasCedar = cedar.valid();
    data.hasLocalSigns = lettering.valid();
    data.hasFixtureSkin = fixtureSurface.valid();
    data.hasCornerSkin = cornerSurface.valid();
    data.skyline = windows.pattern()==SurfacePattern::Skyline;
    const bool varied=frontSurface.valid() && frontSurface.pattern()==SurfacePattern::Blocks;
    data.hasFronts = varied || (frontSurface.valid() && frontSurface.pattern()==SurfacePattern::Fronts);
    // Block palettes and interior seeds depend on the neighbouring lots
    // and on their indices. Retain the original layout for this one pass
    // so that inserting the new street cannot recolour the rest of town.
    const bool surveyed=std::any_of(city.facades().begin(),city.facades().end(),
        [](const CityFacade& b){ return b.kind==CityFacade::DuffyLot; });
    City reference;
    if(surveyed) reference.buildTimesSquare(false);
    const auto& layout=surveyed ? reference.facades() : city.facades();
    const auto materials=varied ? blockFronts(layout) : std::vector<Facing>{};
    for (const CityFixture& f : city.fixtures())
        if (f.kind==FixtureKind::Subway) data.subwayEntrances.push_back(f);
    int id=0;
    DistrictFinish finish;
    for (const CityFacade& b : layout) {
        if(surveyed && b.center.z==0 && std::fabs(b.center.x)<132) { ++id; continue; }
        if(b.kind==CityFacade::Tower)
            data.facing=varied ? materials[id] : originalFacing(TowerPlan(b).style,std::abs(b.variant));
        const auto start=finish.begin(data);
        facade(data,b,++id);
        if (b.kind==CityFacade::Tower) finish.add(data,b,start);
    }
    for(const CityFacade& b:city.facades())
        if(b.kind==CityFacade::DuffyLot) mapped::building(data,b,varied);
    finish.bake();
    if (!finish.texels.empty()) {
        districtFinish=finish.upload(gfx);
        if (!districtFinish) { release(); return false; }
    }
    for (const CityScreen& screen : city.screens()) screenFrame(data,screen);
    for (const CityLamp& lamp : lamps) lantern(data,lamp);
    for (const CityFixture& item : city.fixtures()) streetFurniture(data,item);
    for (const CityPlant& tree : city.plants()) if (tree.treeGrate) {
        const Wall w{tree.pos,Vec3(1,0,0),Vec3(0,0,1)};
        const Vec3 iron(.059f,.056f,.048f);
        w.box(data.masonry,0,-.016f,0,.58f,.016f,.58f,Vec3(.079f,.045f,.019f));
        for (float s : {-1.f,1.f}) {
            w.box(data.hardware,0,0,s*.58f,.605f,.018f,.025f,iron);
            w.box(data.hardware,s*.58f,0,0,.025f,.018f,.555f,iron);
            for (int j=-8;j<=8;++j) {
                const float gap=std::sqrt(std::max(0.f,.115f-sq(j*.065f)));
                w.box(data.hardware,j*.065f,.004f,s*(.56f+gap)*.5f,.022f,.008f,
                      (.56f-gap)*.5f,iron);
            }
        }
    }
    plazaSteps(data,city.boxes());
    if (city.hasParkArch()) park(data,city);
    auto upload = [&](GpuMesh& mesh, const SimpleMeshData& src) {
        if (src.idx.empty()) return true;
        mesh=gfx.createSimpleMesh(src.verts,src.idx);
        return mesh.vb && mesh.ib;
    };
    auto bounds=[](const SimpleMeshData& mesh,Vec3& lo,Vec3& hi) {
        lo=Vec3(1e6f); hi=Vec3(-1e6f);
        for(const auto& v:mesh.verts) {lo=minV(lo,v.pos);hi=maxV(hi,v.pos);}
    };
    // Group triangles by street block, retaining full bounds for triangles
    // spanning a boundary. Draw in material order to keep bindings stable.
    auto partition=[&](Sections& dst,SimpleMeshData& src) {
        if(src.idx.empty()) return true;
        struct Cell { SimpleMeshData data; int id; };
        std::map<std::pair<int,int>,Cell> blocks;
        std::vector<int> owner(src.verts.size(),-1);
        std::vector<uint32_t> local(src.verts.size());
        for(size_t t=0;t<src.idx.size();t+=3) {
            Vec3 p=src.verts[src.idx[t]].pos;
            const int x=int(std::floor((p.x+36.f)/72.f)),z=int(std::floor((p.z+36.f)/72.f));
            auto result=blocks.try_emplace({x,z});
            Cell& cell=result.first->second;
            if(result.second) cell.id=int(blocks.size());
            for(int j=0;j<3;++j) {
                const auto k=src.idx[t+j];
                if(owner[k]!=cell.id) {
                    owner[k]=cell.id;
                    local[k]=uint32_t(cell.data.verts.size());
                    cell.data.verts.push_back(src.verts[k]);
                }
                cell.data.idx.push_back(local[k]);
            }
        }
        src=SimpleMeshData{};
        for(auto& item:blocks) {
            auto& block=dst.emplace_back();
            bounds(item.second.data,block.lo,block.hi);
            if(!upload(block.mesh,item.second.data)) return false;
        }
        return true;
    };
    for (const auto& [cell,detail] : data.trim) {
        auto& block=trimBlocks.emplace_back();
        bounds(detail,block.lo,block.hi);
        block.center=Vec3((cell.first+.5f)*Batches::cell,0,(cell.second+.5f)*Batches::cell);
        if (!upload(block.details,detail)) { release(); return false; }
    }
    for (const GardenPlot& plot : city.gardenPlots()) {
        gardenEdging(data,plot);
        SimpleMeshData bladesMesh;
        lawnBlades(bladesMesh,plot,713u+uint32_t(lawns.size())*811u);
        auto& patch=lawns.emplace_back();
        patch.center=plot.center;
        if (!upload(patch.blades,bladesMesh)) {
            release();
            return false;
        }
    }
    // Fine petals and foliage are drawn only in the planters near the viewer.
    for (const CityFixture& f : city.fixtures()) {
        if (f.kind!=FixtureKind::TreeBed && f.kind!=FixtureKind::Flowers) continue;
        FlowerGeometry g;
        g.grow(f);
        auto& bed=beds.emplace_back();
        bed.center=f.base+up*.74f;
        if (!upload(bed.stems,g.stems) || !upload(bed.leaves,g.leaves) ||
            !upload(bed.petals,g.petals) || !upload(bed.distant,g.distant)) {
            release();
            return false;
        }
    }
    // Local plant meshes are shared across all the windows of each variety.
    // Their positions and scales are identical in the depth and colour passes.
    for(auto& [seed,locations]:data.windowPlants) {
        auto& group=plantings.emplace_back();
        group.locations=std::move(locations);
        SimpleMeshData full,farMesh;
        WindowBox::model(full,seed,false);
        WindowBox::model(farMesh,seed,true);
        if(!upload(group.full,full) || !upload(group.distant,farMesh)) {
            release();
            return false;
        }
    }
    // Printed theatre programmes share the existing artwork, without LED
    // lighting or poster rotation. The solid backing remains if a sheet is absent.
    for (int i=0;i<CityScreen::sheets;++i) {
        if (!artwork.posterSheet(i).valid()) continue;
        prints[i]=&artwork.posterSheet(i);
        if (!upload(covers[i],data.covers[i])) { release(); return false; }
    }
    bladeTile = blades.valid() ? &blades : nullptr;
    petalTile = petals.valid() ? &petals : nullptr;
    if (!partition(masonry,data.masonry) || !partition(brick,data.brick) || !partition(glass,data.glass) ||
        !partition(fronts,data.fronts) ||
        !upload(oak,data.oak) || !partition(iron,data.iron) || !partition(fabric,data.fabric) ||
        !upload(timber,data.timber) || !upload(tankStaves,data.tankStaves) ||
        !upload(fixtureSkin,data.fixtureSkin) ||
        !upload(cornerSkin,data.cornerSkin) ||
        !partition(hardware,data.hardware) || !upload(lenses,data.lenses) ||
        !upload(signs,data.signs) || !upload(localSigns,data.localSigns) || !upload(directions,data.directions)) {
        release();
        return false;
    }
    stoneTile = stone.valid() ? &stone : nullptr;
    brickTile = bricks.valid() ? &bricks : nullptr;
    frontTile = data.hasFronts ? &frontSurface : nullptr;
    woodTile = wood.valid() ? &wood : nullptr;
    cedarTile = cedar.valid() ? &cedar : nullptr;
    metalTile = metal.valid() ? &metal : nullptr;
    signTile = shopSigns.valid() ? &shopSigns : nullptr;
    localSignTile = lettering.valid() ? &lettering : nullptr;
    fixtureTile = fixtureSurface.valid() ? &fixtureSurface : nullptr;
    cornerTile = cornerSurface.valid() ? &cornerSurface : nullptr;
    directionTile = wayfinding.valid() ? &wayfinding : nullptr;
    shopfronts.swap(data.shopfronts);
    windowTile = windows.valid() ? &windows : nullptr;
    doorTile = door.valid() ? &door : nullptr;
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

void CityRender::draw(Renderer& gfx, bool depthOnly, const Vec3& camera, float lampDim) const {
    const bool shadows = depthOnly && !gfx.inDepthPrepass();
    auto drawBatch = [&](const GpuMesh& mesh, Material material, const SurfaceTexture* tile) {
        if (!mesh.vb) return;
        if (!depthOnly) {
            gfx.setSurface(tile);
            gfx.setMaterial(material);
        }
        gfx.drawStatic(mesh, Mat4::identity(), Vec3(1), depthOnly);
    };
    auto drawSections=[&](const Sections& sections,Material mat,const SurfaceTexture* tile) {
        for(const auto& s:sections)
            if(gfx.visibleBounds(s.lo,s.hi,shadows)) drawBatch(s.mesh,mat,tile);
    };
    Material stone=Materials::stone(), paint=Materials::polymer();
    if (!depthOnly && districtFinish) {
        gfx.device()->setTexture(6,districtFinish->srv());
        stone.finish=paint.finish=StreetFinish::District;
    }
    drawSections(masonry, stone, stoneTile);
    drawSections(brick, stone, brickTile);
    drawSections(fronts, stone, frontTile);
    drawSections(fabric, paint, nullptr);
    if (!depthOnly && districtFinish) gfx.device()->setTexture(6,nullptr);
    drawBatch(timber, Materials::wood(), woodTile);
    drawBatch(tankStaves, Materials::wood(), cedarTile);
    drawBatch(fixtureSkin, Materials::polymer(), fixtureTile);
    drawBatch(cornerSkin, Materials::polymer(), cornerTile);
    drawSections(hardware, Materials::gunmetal(), metalTile);
    Material fittings=Materials::polymer();
    fittings.roughness=.52f;
    fittings.metallic=.23f;
    for(const auto& block : trimBlocks) {
        const float range=shadows?64.f:108.f;
        if(lengthXZ(camera-block.center)<range && gfx.visibleBounds(block.lo,block.hi,shadows))
            drawBatch(block.details,fittings,nullptr);
    }
    if (!plantings.empty()) {
        if(!depthOnly) {
            gfx.setSurface(nullptr);
            gfx.setMaterial(fittings);
        }
        for(const auto& group:plantings) for(const Mat4& pose:group.locations) {
            const Vec3 origin(pose.m[3][0],pose.m[3][1],pose.m[3][2]);
            const float range2=lengthSq(camera-origin);
            if(range2>(shadows?64.f*64.f:100.f*100.f)) continue;
            if(!gfx.visibleBounds(origin-Vec3(1.19f,.13f,1.19f),origin+Vec3(1.19f,.74f,1.19f),shadows)) continue;
            gfx.drawStatic(range2<21.f*21.f?group.full:group.distant,pose,Vec3(1),depthOnly);
        }
    }
    // Choose the same silhouette for the shadow, reflection and colour passes.
    Material plant;
    plant.roughness=.79f;
    // The blades are shorter than a shadow texel. Keep them in the colour
    // and depth passes only, leaving the lawn tile visible beyond the garden.
    if (!shadows) for (const auto& patch : lawns) {
        if (lengthSq(camera-patch.center)<28.f*28.f) drawBatch(patch.blades,plant,nullptr);
    }
    for (const FlowerBed& b : beds) {
        if (lengthSq(camera-b.center)>20.f*20.f) {
            drawBatch(b.distant,plant,nullptr);
            continue;
        }
        drawBatch(b.stems,plant,nullptr);
        drawBatch(b.petals,plant,petalTile);
        if (!depthOnly) gfx.setSurface(bladeTile);
        gfx.drawStatic(b.leaves,Mat4::identity(),bladeTile?Vec3(1):Vec3(.082f,.21f,.036f),depthOnly);
    }
    // Flat panes cannot cast a useful shadow against a solid wall.
    if (!shadows) {
        Material glazing;
        glazing.roughness=.14f;
        glazing.reflectance=.72f;
        glazing.emissive=windowTile ? lampDim : 0;
        drawSections(glass, glazing, windowTile);
        drawBatch(oak, Materials::wood(), doorTile);
        drawSections(iron, Materials::gunmetal(), metalTile);
        Material enamel = Materials::polymer();
        for (int i=0;i<CityScreen::sheets;++i) drawBatch(covers[i],enamel,prints[i]);
        enamel.roughness=.41f;
        enamel.emissive=.14f+.53f*lampDim;
        if (signTile) drawBatch(signs,enamel,signTile);
        if (localSignTile) drawBatch(localSigns,enamel,localSignTile);
        if (directionTile) drawBatch(directions,enamel,directionTile);
        enamel.emissive=.6f+3.3f*lampDim;
        drawBatch(lenses,enamel,nullptr);
    }
    if (!depthOnly) gfx.setSurface(nullptr);
}

void CityRender::release() {
    if (districtFinish) { districtFinish->release(); districtFinish=nullptr; }
    for(auto& block : trimBlocks) block.details.release();
    trimBlocks.clear();
    for(auto& group:plantings) {group.full.release();group.distant.release();}
    plantings.clear();
    for (auto& patch : lawns) patch.blades.release();
    lawns.clear();
    for (auto& b : beds) {
        b.stems.release();
        b.petals.release();
        b.leaves.release();
        b.distant.release();
    }
    beds.clear();
    bladeTile = petalTile = nullptr;
    for(auto* sections:{&masonry,&brick,&glass,&iron,&fabric,&hardware,&fronts}) {
        for(auto& block:*sections) block.mesh.release();
        sections->clear();
    }
    oak.release();
    timber.release();
    tankStaves.release();
    cedarTile=nullptr;
    signs.release();
    localSigns.release();
    localSignTile=nullptr;
    fixtureSkin.release();
    fixtureTile=nullptr;
    cornerSkin.release();
    cornerTile=nullptr;
    for (int i=0;i<CityScreen::sheets;++i) {
        covers[i].release();
        prints[i]=nullptr;
    }
    directions.release();
    lenses.release();
    woodTile = metalTile = signTile = directionTile = nullptr;
    shopfronts.clear();
    stoneTile = windowTile = doorTile = brickTile = nullptr;
    frontTile = nullptr;
}

} // namespace pm
