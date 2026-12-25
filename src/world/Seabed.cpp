// Reusable patches of coastal rock and eelgrass. The tile is placed and
// rotated in world space before its vertices sample the sea floor.
#include "Seabed.h"
#include "../render/MeshBuilder.h"
#include <cmath>

namespace pm::seabed {

namespace {
struct Patch : Random {
    SimpleMeshData& mesh;
    Patch(SimpleMeshData& data,unsigned key) : Random{key}, mesh(data) {}
    void add(Vec3 p, Vec3 n, Vec3 colour, float u, float v) {
        SimpleVertex a;
        a.pos=p;
        a.nrm=n;
        a.col=colour;
        a.uv[0]=u;
        a.uv[1]=v;
        mesh.verts.push_back(a);
    }

    // Irregular rings, with a buried foot and a flattened, tilted crown.
    void rock(const Rock& stone) {
        const Vec3 at=stone.centre;
        const float radius=stone.radius;
        const bool gravel=radius<.16f;
        const unsigned sides=gravel ? 8u : 11u;
        const Vec3 x=stone.axis, z(-x.z,0,x.x);
        const float h=stone.height, r=stone.width;
        const float tilt=(unit()-.5f)*.36f;
        const Vec3 pivot=x*(radius*(unit()-.5f)*.38f);
        const float fleck=unit();
        const Vec3 tint=lerp(Vec3(.105f,.105f,.093f),Vec3(.56f,.42f,.263f),fleck*fleck);
        const unsigned start=unsigned(mesh.verts.size());
        const int rings=gravel ? 2 : 4;
        float factor[11];
        for (unsigned k=0; k<sides; ++k) factor[k]=.82f+.30f*unit();
        for (int j=0; j<rings; ++j) {
            const float t=float(j)/float(rings-1);
            const float theta=-.36f+t*(gravel ? 1.23f : 1.59f);
            const float y=std::sin(theta), f=std::cos(theta);
            for (unsigned k=0; k<sides; ++k) {
                const float a=TWO_PI*(float(k)+.16f*unit())/float(sides);
                const float u=f*std::cos(a), v=f*std::sin(a);
                const float scale=factor[k]*(.93f+.14f*unit());
                Vec3 p=at+(x*(radius*u)+z*(r*v))*scale+pivot*t;
                p.y=h*(y+u*tilt+.12f*(unit()-.5f))-.012f;
                const Vec3 n=normalize(x*((u-tilt*y)/radius)+z*(v/r)+Vec3(0,y/h,0));
                add(p,n,tint*((.55f+.45f*t)*(.91f+.18f*unit())),-1,t);
                if (j>0) {
                    const unsigned lo=start+unsigned(j-1)*sides;
                    const unsigned a0=lo+k, b0=lo+(k+1)%sides;
                    mesh.idx.insert(mesh.idx.end(),{a0,a0+sides,b0, b0,a0+sides,b0+sides});
                }
            }
        }
        const unsigned cap=unsigned(mesh.verts.size());
        add(at+pivot+Vec3(0,h-.012f,0),normalize(Vec3(0,1,0)-x*tilt),tint,-1,1);
        for (unsigned k=0; k<sides; ++k)
            mesh.idx.insert(mesh.idx.end(),{cap,cap-sides+(k+1)%sides,cap-sides+k});
    }

    // Hollow, uneven chimneys. Continue each lip down inside the cup,
    // darkening the inner wall where the sky is no longer visible.
    void sponge(Vec3 base,float h,float r,Vec3 colour) {
        constexpr unsigned sides=11;
        const float level[]={0,.42f,.86f,1,.996f,.91f,.58f};
        const float width[]={.75f,.95f,1.05f,.94f,.68f,.58f,.28f};
        const float tone[]={.28f,.78f,1,1.32f,1.17f,.38f,.034f};
        const Vec3 lean=radial(h*.36f);
        const float spin=TWO_PI*unit();
        for (unsigned j=0;j<7;++j) {
            const unsigned start=unsigned(mesh.verts.size());
            for (unsigned k=0;k<sides;++k) {
                const float a=spin+TWO_PI*k/sides;
                const Vec3 d(std::cos(a),0,std::sin(a));
                const float t=level[j];
                const float rim=h*t*(1+.064f*std::sin(3*a)+.025f*std::cos(5*a));
                const Vec3 p=base+lean*t*t+Vec3(0,rim,0)+d*(r*width[j]*(.94f+.08f*std::sin(a*5)));
                const Vec3 n=d*(j>3 ? -1.f : 1.f)+Vec3(0,(j==3 || j==4) ? 1.8f : .08f,0);
                add(p,normalize(n),colour*tone[j],-2,t);
                if (!j) continue;
                const unsigned u=start+k, v=start+(k+1)%sides;
                mesh.idx.insert(mesh.idx.end(),{u-sides,u,v, u-sides,v,v-sides});
            }
        }
        const unsigned foot=unsigned(mesh.verts.size())-sides;
        for (unsigned k=1;k+1<sides;++k)
            mesh.idx.insert(mesh.idx.end(),{foot,foot+k+1,foot+k});
    }

    // A planar branching colony with a little out-of-plane growth. Children
    // start just inside the parent so the forks stay joined as the fan sways.
    void branch(Vec3 at, Vec3 across, float angle, float len, float radius,
                int level, Vec3 tint, float root) {
        const Vec3 normal(-across.z,0,across.x);
        const Vec3 dir=normalize(across*std::sin(angle)+Vec3(0,std::cos(angle),0)
                               +normal*((unit()-.5f)*.33f));
        const Vec3 side=normalize(cross(dir,normal)), front=cross(side,dir);
        const Vec3 end=at+dir*len;
        constexpr unsigned sides=5;
        const unsigned first=unsigned(mesh.verts.size());
        for (int row=0;row<2;++row) for (unsigned k=0;k<sides;++k) {
            const float a=TWO_PI*k/sides;
            const Vec3 n=side*std::cos(a)+front*std::sin(a);
            const Vec3 p=(row ? end : at-dir*radius)+n*radius*(row ? .75f : 1);
            const float t=saturate((p.y-root)*1.16f);
            add(p,n,tint*(.59f+.81f*t),-3,t);
            if (!row) continue;
            const unsigned u=first+k, v=first+(k+1)%sides;
            mesh.idx.insert(mesh.idx.end(),{u,u+sides,v, v,u+sides,v+sides});
        }
        if (level==0) {
            const unsigned u=first+sides;
            mesh.idx.insert(mesh.idx.end(),{u,u+2,u+1, u,u+3,u+2, u,u+4,u+3});
            return;
        }
        for (float s:{-1.f,1.f}) {
            const float spread=.22f+.41f*unit(), lengthScale=.64f+.29f*unit();
            branch(end,across,.79f*angle+s*spread,len*lengthScale,radius*.77f,level-1,tint,root);
        }
    }
    void colony(const Rock& stone,bool fan) {
        Vec3 base=stone.centre+Vec3(0,.84f*stone.height-.025f,0);
        if (fan) {
            const Vec3 axis=radial(1);
            const Vec3 dye=lerp(Vec3(.88f,.08f,.054f),Vec3(.69f,.116f,.26f),unit());
            for (int j=-1;j<=1;++j) {
                const float len=.19f+.095f*unit();
                branch(base,axis,j*.91f,len,.025f,5,dye,base.y);
            }
        } else {
            const Vec3 dye=lerp(Vec3(.97f,.29f,.033f),Vec3(1,.66f,.12f),unit());
            for (int k=0;k<8;++k) {
                const float a=2.39996f*k, f=std::sqrt(k/7.f);
                const Vec3 at=base+Vec3(std::cos(a),-.17f*f,std::sin(a))*(stone.width*.58f*f);
                const float h=(.22f+.26f*unit())*(1-.27f*f);
                sponge(at,h,.039f+.047f*unit(),dye);
            }
        }
    }

    void leaf(Vec3 base, float height, Vec3 tint) {
        const Vec3 d=radial(1.f), side(-d.z,0,d.x);
        const float bend=.16f+.59f*unit();
        const float width=(.011f+.016f*unit())*(.56f+height);
        const float twist=(unit()-.5f)*2.6f;
        // Separate normals keep the blade translucent from both sides.
        for (int face=0; face<2; ++face) {
            for (int j=0; j<=5; ++j) {
                const float t=j*.2f;
                const float w=width*(1-.94f*t*t*t);
                const Vec3 axis=side*std::cos(t*twist)+d*std::sin(t*twist);
                const Vec3 centre=base+Vec3(0,t*height-.034f,0)+d*(height*bend*t*t);
                const Vec3 tangent=Vec3(0,1,0)+d*(2*t*bend);
                const Vec3 n=normalize(cross(axis,tangent))*(face ? -1.f : 1.f);
                const Vec3 dye=tint*(.16f+.84f*std::sqrt(t));
                const unsigned k=unsigned(mesh.verts.size());
                add(centre-axis*w,normalize(n-axis*.24f),dye,t,-1);
                add(centre+axis*w,normalize(n+axis*.24f),dye,t, 1);
                if (!j) continue;
                if (face) mesh.idx.insert(mesh.idx.end(),{k-2,k,k-1, k,k+1,k-1});
                else mesh.idx.insert(mesh.idx.end(),{k-2,k-1,k, k,k-1,k+1});
            }
        }
    }

    void tuft(Vec3 centre, float height) {
        const Vec3 dye=lerp(Vec3(.056f,.22f,.068f),Vec3(.42f,.45f,.079f),unit());
        for (int k=0; k<8; ++k) {
            const Vec3 root=centre+radial(unit()*.09f);
            const float h=height*(.47f+.61f*unit());
            leaf(root,h,dye*(.60f+.68f*unit()));
        }
    }

    // Long sugar kelp blades. The restrained centre rib and corrugated
    // edges belong to the same ribbon, with a separate back for lighting.
    void kelp(Vec3 base, float h, Vec3 dye) {
        const Vec3 d=radial(1), side(-d.z,0,d.x);
        const float width=.057f+.073f*unit(), twist=4.f*(unit()-.5f);
        const float lean=.20f+.41f*unit(), phase=TWO_PI*unit();
        for (int face=0; face<2; ++face) {
            for (int j=0; j<=22; ++j) {
                const float t=float(j)/22;
                const float a=t*twist+.41f*std::sin(t*9+phase);
                const Vec3 across=side*std::cos(a)+d*std::sin(a);
                const Vec3 spine=base+Vec3(0,h*(t-.17f*t*t*t)-.056f,0)
                    +d*(h*lean*t*t)+side*(h*.06f*t*std::sin(t*7+phase));
                const Vec3 normal=normalize(cross(across,Vec3(0,1-.51f*t*t,0)+d*(2*lean*t)));
                for (int k=-1; k<=1; ++k) {
                    const float wave=std::sin(t*40+phase+1.8f*k);
                    const float w=width*(.065f+.94f*std::sin(PI*t))*(1+.18f*wave);
                    const Vec3 p=spine+across*(w*k)+normal*(w*k*k*(wave*.39f+.19f));
                    Vec3 n=normalize(normal-across*(k*(wave*.56f+.29f)));
                    const unsigned i=unsigned(mesh.verts.size());
                    add(p,face ? -n : n,dye*(.28f+.72f*t),4+t,float(k));
                    if (!j || k<0) continue;
                    if (face) mesh.idx.insert(mesh.idx.end(),{i-4,i-1,i-3, i-3,i-1,i});
                    else mesh.idx.insert(mesh.idx.end(),{i-4,i-3,i-1, i-3,i,i-1});
                }
            }
        }
    }
};
} // namespace

void buildTile(unsigned variant, SimpleMeshData& out, bool vegetation,bool fauna) {
    out.verts.clear();
    out.idx.clear();
    Patch b{out,tileKey(int(variant),-171)};
    const auto& field=rocks(variant);
    for (const auto& stone:field) b.rock(stone);
    for (int j=0; j<138; ++j) {
        const Vec3 pos=b.point();
        b.rock(formRock(b,pos,.048f+.12f*b.unit()));
    }
    if (fauna) {
        Patch reef{out,tileKey(int(variant),-419)};
        unsigned group=0;
        for (const auto& stone:field) {
            if (stone.radius<.5f) continue;
            if (group<3) reef.colony(stone,((group+variant)&1u)!=0);
            ++group;
        }
    }
    if (!vegetation) return;
    for (int j=0; j<11; ++j) {
        const Vec3 centre=b.point();
        const float h=.38f+.68f*b.unit();
        const Vec3 axis=b.radial(1);
        for (int k=0; k<9; ++k) {
            const float a=(b.unit()-.5f)*2;
            const Vec3 pos=centre+axis*a+b.radial(.53f*b.unit());
            b.tuft(pos,h*(1-.39f*std::fabs(a)));
        }
    }
    for (const auto& stone:field) {
        if (stone.radius<.56f) continue;
        const Vec3 base=stone.centre+b.radial(stone.radius*.92f);
        const Vec3 dye=lerp(Vec3(.21f,.36f,.042f),Vec3(.61f,.34f,.044f),b.unit());
        const float height=1.65f+1.20f*b.unit();
        for (int j=0; j<12; ++j) {
            const Vec3 p=base+b.radial(.29f*b.unit());
            const float h=height*(.35f+.66f*b.unit());
            b.kelp(p,h,dye*(.62f+.62f*b.unit()));
        }
    }
}

// One draw per shoal. The head faces local +Z. Both fins and eyes share
// the deformation of the corresponding section of the body.
void buildShoal(SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    Patch b{out,0xaf291u};
    constexpr unsigned segments=12;
    constexpr float stations[]={0,.095f,.20f,.34f,.50f,.66f,.78f,.84f};
    constexpr float radii[]={.008f,.075f,.111f,.126f,.108f,.061f,.024f,.021f};
    for (int j=0; j<kFishPerShoal; ++j) {
        const float size=.31f+.18f*b.unit();
        auto vertex=[&](float x,float y,float u,Vec3 normal,Vec3 colour) {
            b.add(Vec3(x,y,.46f-u)*size,normal,colour,2.f+u,float(j));
        };
        const Vec3 back(.044f,.117f,.146f), side(.43f,.59f,.61f), belly(.78f,.82f,.71f);
        const Vec3 gold(.87f,.48f,.043f);
        for (int row=0; row<8; ++row) {
            const unsigned first=unsigned(out.verts.size());
            const int l=std::max(row-1,0), r=std::min(row+1,7);
            const float slope=(radii[r]-radii[l])/(stations[r]-stations[l]);
            for (unsigned k=0; k<segments; ++k) {
                const float a=TWO_PI*k/segments, x=std::cos(a), y=std::sin(a);
                Vec3 dye=y>0 ? lerp(side,back,smoothstep01(y)) : lerp(side,belly,-y);
                if (k==0 || k==segments/2) dye=lerp(dye,gold,.54f);
                vertex(.54f*radii[row]*x,radii[row]*y,stations[row],
                       normalize(Vec3(1.85f*x,y,slope)),dye);
                if (!row) continue;
                const unsigned a0=first+k, b0=first+(k+1)%segments;
                out.idx.insert(out.idx.end(),{a0-segments,a0,b0, a0-segments,b0,b0-segments});
            }
        }
        auto fin=[&](Vec3 a,Vec3 m,Vec3 c,Vec3 dye) {
            const Vec3 n=normalize(cross(Vec3(m.x-a.x,m.y-a.y,a.z-m.z),
                                         Vec3(c.x-a.x,c.y-a.y,a.z-c.z)));
            for (int face=0; face<2; ++face) {
                const unsigned k=unsigned(out.verts.size());
                for (Vec3 v : {a,m,c}) vertex(v.x,v.y,v.z,face ? -n : n,dye);
                out.idx.insert(out.idx.end(),{k,k+1,k+2});
            }
        };
        for (float s : {-1.f,1.f}) {
            fin({0,0,.756f},{0,s*.136f,1},{0,0,.922f},gold);
            fin({s*.056f,0,.26f},{s*.171f,-.062f,.45f},{s*.05f,-.038f,.37f},side);
            const unsigned eye=unsigned(out.verts.size());
            const Vec3 axis(s,0,0);
            vertex(s*.059f,.024f,.14f,axis,Vec3(.002f));
            for (unsigned k=0; k<8; ++k) {
                const float a=TWO_PI*k/8;
                vertex(s*.058f,.024f+.021f*std::cos(a),.14f+.021f*std::sin(a),axis,Vec3(.035f));
                out.idx.insert(out.idx.end(),{eye,eye+1+k,eye+1+(k+1)%8});
            }
        }
        fin({0,.108f,.26f},{0,.19f,.47f},{0,.071f,.64f},back);
        fin({0,-.092f,.43f},{0,-.15f,.64f},{0,-.04f,.7f},side);
    }
}

// Spotted eagle ray. Loft closed oval sections from wingtip to wingtip,
// widening the central sections into a high head and a blunt rostrum.
void buildRay(SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    Patch b{out,0};
    const Vec3 back(.042f,.084f,.112f), belly(.78f,.74f,.60f);
    auto vertex=[&](Vec3 p,Vec3 n,Vec3 dye) {
        b.add(p,normalize(n),dye,7.f+p.x,p.z);
    };
    auto join=[&](unsigned k,unsigned sides) {
        for (unsigned j=0; j<sides; ++j) {
            const unsigned a=k+j, c=k+(j+1)%sides;
            out.idx.insert(out.idx.end(),{a-sides,a,c,c,c-sides,a-sides});
        }
    };
    auto disc=[](float x,float angle) {
        const float u=std::fabs(x);
        const float head=std::exp(-sq(x/.135f));
        const float trunk=std::exp(-sq(x/.215f));
        const float front=.35f-.47f*u+.275f*head;
        const float rear=-.42f+.271f*u-.14f*trunk+.059f*std::sin(PI*u);
        const float height=.008f+.038f*(1-u)+.101f*trunk;
        const float t=.5f+.5f*std::cos(angle);
        const float camber=.025f*std::sin(PI*t)+.045f*head*t+.046f*u*u;
        return Vec3(x,camber+height*std::sin(angle)*(.68f+.52f*t),lerpf(rear,front,t));
    };
    constexpr int sections=72, sides=36;
    for (int k=0; k<=sections; ++k) {
        const float x=2.f*k/sections-1.f;
        const unsigned first=unsigned(out.verts.size());
        for (int j=0; j<sides; ++j) {
            const float a=TWO_PI*j/sides;
            const Vec3 p=disc(x,a);
            const Vec3 dx=disc(x+.001f,a)-disc(x-.001f,a);
            const Vec3 da=disc(x,a+.001f)-disc(x,a-.001f);
            const Vec3 n=normalize(cross(dx,da));
            const float pale=smoothstep01((-.02f-std::sin(a))/.32f);
            vertex(p,n,lerp(back*(.82f+.40f*std::fabs(x)),belly,pale));
        }
        if (k) join(first,sides);
        if (k==0 || k==sections) {
            for (int j=1; j<sides-1; ++j)
                out.idx.insert(out.idx.end(),{first,first+j,first+j+1});
        }
    }
    // Tapered whip, rooted well inside the body.
    for (int k=0; k<=42; ++k) {
        const float t=float(k)/42;
        const float radius=.004f+.015f*(1-t)+.034f*std::exp(-t*18);
        const unsigned first=unsigned(out.verts.size());
        for (int j=0; j<10; ++j) {
            const float a=TWO_PI*j/10;
            const Vec3 n(std::cos(a),std::sin(a),0);
            vertex(Vec3(0,.025f-.12f*t,-.36f-t*1.57f)+n*radius,n,back);
        }
        if (k) join(first,10);
    }
    // Each eye is a raised socket with a dark pupil on its outer face.
    for (float s:{-1.f,1.f}) {
        const Vec3 origin(s*.103f,.131f,.357f);
        for (int j=0; j<=12; ++j) {
            const float a=.028f+(PI-.056f)*float(j)/12;
            const unsigned first=unsigned(out.verts.size());
            for (int k=0; k<16; ++k) {
                const float t=TWO_PI*k/16;
                const Vec3 n(s*std::cos(a),std::sin(a)*std::cos(t),std::sin(a)*std::sin(t));
                const Vec3 colour=j<3 ? Vec3(.003f) : j<5 ? Vec3(.70f,.48f,.11f) : back;
                vertex(origin+n*Vec3(.036f,.038f,.056f),n,colour);
            }
            if (j) join(first,16);
        }
    }
}
} // namespace pm::seabed
