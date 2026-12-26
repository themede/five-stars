// Cut a convex opening out of the painted skin. Positive V is the long
// direction on a bonnet, up on a grille. The half-axes can be skewed to
// follow a pressing. Keep the original surface for the bottom of the
// recess and for locating the vanes on a curved panel.
struct Insert {
    Vec3 center, u, v, out;
    float taper, depth;
    int slats;              // zero for a glass roof, negative for a side duct
    Vec3 blade;
};

static bool inset(Mesh& panel,const Insert& s,bool detail) {
    const float uu=dot(s.u,s.u),vv=dot(s.v,s.v),uv=dot(s.u,s.v);
    const float denom=uu*vv-uv*uv;
    Vec3 dualU=(s.u*vv-s.v*uv)/denom,dualV=(s.v*uu-s.u*uv)/denom;
    struct Point { Vec3 p,n; float u,v; };
    auto project=[&](const SimpleVertex& a) {
        Vec3 d=a.pos-s.center;
        return Point{a.pos,a.nrm,dot(d,dualU),dot(d,dualV)};
    };
    auto mix=[](Point a,Point b,float f) {
        return Point{lerp(a.p,b.p,f),lerp(a.n,b.n,f),lerpf(a.u,b.u,f),lerpf(a.v,b.v,f)};
    };
    struct Plane {float x,y,k;};
    // |u| <= 1 + taper*v, with four clipped corners.
    Plane planes[]={{1,-s.taper,1},{-1,-s.taper,1},{0,1,1},{0,-1,1},
        {1,1-s.taper,1.84f},{-1,1-s.taper,1.84f},{1,-1-s.taper,1.84f},{-1,-1-s.taper,1.84f}};
    auto dist=[](Plane a,Point p){return a.x*p.u+a.y*p.v-a.k;};
    struct Tri {Point a,b,c;};
    struct Edge {Point a,b;};
    std::vector<Tri> floor,skin;
    std::vector<Edge> rim;
    std::vector<size_t> remove;
    auto fan=[](std::vector<Tri>& tris,const Point* p,int count) {
        for(int j=2;j<count;++j) {
            if(lengthSq(cross(p[j-1].p-p[0].p,p[j].p-p[0].p))>1.e-16f)
                tris.push_back({p[0],p[j-1],p[j]});
        }
    };
    for(size_t t=0;t<panel.idx.size();t+=3) {
        const uint32_t* tri=panel.idx.data()+t;
        if(!enamelVertex(panel.verts[*tri])) continue;
        Point a[12],b[12],off[12];
        for(int j=0;j<3;j++) a[j]=project(panel.verts[tri[j]]);
        if(dot(a[0].n+a[1].n+a[2].n,s.out)<1.45f) continue;
        bool skip=false;
        for(auto plane:planes) if(dist(plane,a[0])>=0 && dist(plane,a[1])>=0 && dist(plane,a[2])>=0) {
            skip=true; break;
        }
        if(skip) continue;
        size_t start=skin.size();
        int count=3;
        for(auto plane:planes) {
            int inside=0,outside=0;
            for(int j=0;j<count;j++) {
                Point p=a[j],q=a[(j+1)%count];
                float l=dist(plane,p),r=dist(plane,q);
                if(l<=0) b[inside++]=p;
                if(l>=0) off[outside++]=p;
                if((l<0 && r>0) || (l>0 && r<0)) {
                    Point hit=mix(p,q,l/(l-r));
                    b[inside++]=hit;
                    off[outside++]=hit;
                }
            }
            fan(skin,off,outside);
            count=inside;
            if(count<3) break;
            std::copy(b,b+count,a);
        }
        if(count<3 || std::fabs(dot(a[0].p-s.center,s.out))>.185f) {
            skin.resize(start);
            continue;
        }
        remove.push_back(t);
        fan(floor,a,count);
        for(int j=0;j<count;++j) {
            Point p=a[j],q=a[(j+1)%count];
            for(auto plane:planes) if(std::fabs(dist(plane,p))<.00008f && std::fabs(dist(plane,q))<.00008f) {
                if(lengthSq(q.p-p.p)>1.e-12f) rim.push_back({p,q});
                break;
            }
        }
    }
    // Never cut into an empty space, multiple overlapping skins or glass
    // on a replacement mesh. Verify the projected area before committing.
    float area=0;
    for(auto& t:floor) area+=.5f*std::fabs((t.b.u-t.a.u)*(t.c.v-t.a.v)-(t.b.v-t.a.v)*(t.c.u-t.a.u));
    if(std::fabs(area-(4.f-2*.16f*.16f))>.025f || rim.empty()) return false;
    size_t write=0,cut=0;
    for(size_t i=0;i<panel.idx.size();i+=3) {
        if(cut<remove.size() && remove[cut]==i) { ++cut; continue; }
        for(int k=0;k<3;k++) panel.idx[write++]=panel.idx[i+k];
    }
    panel.idx.resize(write);
    auto at=[&](const Point& p,float scale,float depth){
        return p.p-(s.u*p.u+s.v*p.v)*(1-scale)-s.out*depth;
    };
    bool glass=s.slats==0;
    float bevel=glass?.985f:.914f;
    auto emit=[&](const Tri& t,float scale,float depth,Vec3 color) {
        for(auto& p:{t.a,t.b,t.c}) {
            SimpleVertex v{};
            v.pos=at(p,scale,depth);
            v.col=color;
            v.nrm=normalizeSafe(p.n,s.out);
            panel.idx.push_back(uint32_t(panel.verts.size()));
            panel.verts.push_back(v);
        }
    };
    for(auto& t:skin) emit(t,1,0,Vec3(1));
    for(auto& t:floor) emit(t,bevel,s.depth,glass?roofGlass:ventBlack);
    for(auto& edge:rim) {
        Vec3 normal=normalizeSafe((dualU*(edge.a.u+edge.b.u)+dualV*(edge.a.v+edge.b.v))*-1,s.out);
        patch(panel,1,detail?3:1,normal+s.out*.25f,glass?rubber:graphite,[&](float u,float v){
            return at(mix(edge.a,edge.b,u),lerpf(1.f,bevel,v),s.depth*v*v);
        });
    }
    auto sample=[&](float u,float v) {
        for(auto& t:floor) {
            float x=t.b.u-t.a.u,y=t.b.v-t.a.v,z=t.c.u-t.a.u,w=t.c.v-t.a.v;
            float det=x*w-y*z;
            if(std::fabs(det)<1.e-9f) continue;
            float l=((u-t.a.u)*w-(v-t.a.v)*z)/det,r=((v-t.a.v)*x-(u-t.a.u)*y)/det;
            if(l>=-.0001f && r>=-.0001f && l+r<=1.0001f)
                return t.a.p+(t.b.p-t.a.p)*l+(t.c.p-t.a.p)*r;
        }
        return s.center+s.u*u+s.v*v;
    };
    // Each blade has a leading edge and a sloped return. The tips are
    // embedded in the bevel, never protruding through the painted skin.
    int rows=std::abs(s.slats);
    for(int j=0;j<rows;++j) {
        float station=2*(j+1.f)/(rows+1.f)-1;
        auto blade=[&](float u,float v) {
            float x=2*u-1, y=station+(v-.5f)*.96f/(rows+1);
            if(s.slats<0) std::swap(x,y);
            float edge=std::min(1.f,1.84f-std::fabs(y))+s.taper*y;
            x*=edge;
            float lift=s.depth*(.60f-.52f*v)-.004f*std::sin(PI*v);
            return sample(x,y)-(s.u*x+s.v*y)*.057f-s.out*lift;
        };
        patch(panel,detail?12:4,detail?3:1,s.out,s.blade,blade);
        if(detail) patch(panel,12,1,s.slats<0?s.u:s.v,graphite,[&](float u,float v){
            return blade(u,1)-s.out*(.006f*v);
        });
    }
    return true;
}

void Design::bodyInserts() {
    Mesh& hood=m.panel[PanelHood];
    for(float side:{-1.f,1.f}) {
        auto extractor=[&](float x,float y,float z,float w,float l,float rake,float taper,int n,Vec3 material) {
            inset(hood,{{side*x,g+y,z},X*w,{side*rake,0,l},Y,taper,.032f,n,material},close);
        };
        if(kind==CarKind::Hatchback)
            inset(m.panel[PanelTrunk],{{side*.186f,g+.975f,-2.022f},X*.144f,Z*.088f,Y,-.08f,.025f,5,paint},close);
        if(hot) extractor(.385f,.84f,1.320f,.084f,.193f,-.054f,-.18f,4,carbon);
        if(muscle) extractor(.479f,.943f,1.462f,.089f,.243f,-.016f,-.052f,6,graphite);
        if(rally) extractor(.473f,.887f,1.392f,.105f,.184f,-.029f,.057f,5,paint);
        if(sport) {
            extractor(.285f,.722f,1.559f,.106f,.236f,-.074f,-.256f,3,carbon);
            auto& door=m.panel[side<0?PanelDoorL:PanelDoorR];
            inset(door,{{side*.915f,g+.512f,-.180f},{0,-.061f,.231f},{0,.103f,-.034f},
                        X*side,-.30f,.033f,-2,graphite},close);
        }
    }
    if(ev || sedan || wagon) {
        float z=ev?-.587f:wagon?-.790f:-.490f;
        float y=ev?1.396f:wagon?1.498f:1.448f;
        float span=ev?.483f:wagon?.417f:.447f;
        float length=ev?.531f:wagon?.592f:.313f;
        inset(m.shell,{{0,g+y,z},X*span,Z*length,Y,.012f,.004f,0,smokedLens},close);
    }
    if(kind==CarKind::CityBus) {
        inset(m.shell,{{0,g+1.259f,-3.279f},X*.700f,Y*.181f,Z*-1,0,.048f,6,graphite},close);
        inset(m.shell,{{-1.156f,g+1.168f,-2.632f},Z*.298f,Y*.198f,X*-1,0,.037f,7,paint},close);
    }
}
