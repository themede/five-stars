// All meshes are built once in plant space. Use a local sequence for
// shape and colour so changing the meshes never changes world placement.
struct ShapeNoise {
    uint32_t state;
    float next() {
        state = state * 1664525u + 1013904223u;
        return float(state >> 8) / 16777216.f;
    }
};

Vec3 radial(float angle) { return Vec3(std::sin(angle), 0, std::cos(angle)); }

void vertex(SimpleMeshData& m, Vec3 p, Vec3 n, Vec3 t, Vec3 c, float u, float v) {
    SimpleVertex a;
    a.pos = p;
    a.nrm = n;
    a.col = c;
    a.uv[0] = u;
    a.uv[1] = v;
    a.tan[0] = (int8_t)std::round(127.f * t.x);
    a.tan[1] = (int8_t)std::round(127.f * t.y);
    a.tan[2] = (int8_t)std::round(127.f * t.z);
    a.tan[3] = 127;
    m.verts.push_back(a);
}

// Rings include a second copy of the seam vertex for bark UVs.
void connect(SimpleMeshData& m, uint32_t a, uint32_t b, int sides) {
    for (int i = 0; i < sides; ++i, ++a, ++b)
        m.idx.insert(m.idx.end(), {a, a+1, b, a+1, b+1, b});
}

// Plant space, with Y up. Included by VegetationRender.cpp.
const Vec3 treeUp(0,1,0);
struct Knot { Vec3 center; float radius; };

// Transport the bark around each bend instead of pinching it into the fork.
// The Bark001 photograph is twice as tall as it is wide.
void limb(SimpleMeshData& wood, int sides, std::initializer_list<Knot> path,
          float phase, bool trunk=false) {
    const Knot* first = path.begin();
    Vec3 front = radial(phase);
    const float width = TWO_PI * (trunk ? .049f : first->radius);
    float v = 0;
    for (const Knot* k=first; k!=path.end(); ++k) {
        const bool last = k+1==path.end();
        const Vec3 a = k==first ? Vec3() : normalize(k->center-(k-1)->center);
        const Vec3 b = last ? Vec3() : normalize((k+1)->center-k->center);
        const Vec3 along = normalize(a+b);
        if (std::fabs(dot(front,along))>.98f)
            front = std::fabs(along.y)<.9f ? treeUp : Vec3(0,0,1);
        const Vec3 side = normalize(cross(along,front));
        front = cross(side,along);
        const auto ring = uint32_t(wood.verts.size());
        if (k!=first) {
            v += length(k->center-(k-1)->center);
            connect(wood,ring-sides-1,ring,sides);
        }
        const float foot = trunk ? 1-saturate(k->center.y*7) : 0;
        const float slope = (first->radius-(path.end()-1)->radius) /
                            length((path.end()-1)->center-first->center);
        for (int i=0;i<=sides;++i) {
            const float u = float(i)/sides, angle = TWO_PI*u;
            const Vec3 d = radial(angle);
            const Vec3 n = side*d.x+front*d.z, tangent = side*d.z-front*d.x;
            const float ridge = std::sin(5*angle+phase+v*4)+.49f*std::sin(8*angle+v*8);
            const float relief = trunk ? .029f+.12f*foot : .025f;
            const float r = k->radius*(1+relief*ridge);
            const float light = (.91f+.087f*ridge)*(1-.46f*foot);
            const Vec3 color = lerp(Vec3(.178f,.141f,.107f),Vec3(.29f,.253f,.204f),
                                    .5f+.45f*std::cos(3*angle+phase))*light;
            vertex(wood,k->center+n*r,normalize(n+along*slope),tangent,color,
                   width*u+phase*.13f,.5f*v);
        }
    }
}

// Fold each outline along the midrib. On trees the second half of Leaf001
// is the upper face, the first half carries the raised veins underneath.
void blade(SimpleMeshData& mesh, Vec3 root, Vec3 run, Vec3 face, Vec3 tint, bool coarse,
           TreeSpecies species=TreeSpecies::Auto, float flutterPhase=1.f) {
    using S = TreeSpecies;
    const Vec3 side=normalizeSafe(cross(run,face),normalizeSafe(cross(run,treeUp),Vec3(1,0,0)));
    const Vec3 n=normalize(cross(side,run));
    const float len=length(run);
    const auto start=uint32_t(mesh.verts.size());
    const int8_t phase=int8_t(1+int(126*flutterPhase));
    auto point = [&](float along,float across,float arch,float u,float v) {
        Vec3 p = root + run*along + (side*across+n*arch)*len;
        Vec3 normal=normalize(n+side*(across*.7f)+run*((along-.5f)*.69f/len));
        Vec3 tangent=normalize(side-normal*dot(side,normal));
        Vec3 color=tint*(.76f+.36f*along);
        float topU = u + (species==S::Auto ? 0.f : 508.f);
        vertex(mesh,p,normal,tangent,color,topU/1024.f,v/1024.f);
        mesh.verts.back().tan[3]=-phase;
        vertex(mesh,p,-normal,tangent,color*Vec3(1.14f,1.17f,1.03f),u/1024.f,v/1024.f);
        mesh.verts.back().tan[3]=phase;
    };
    auto triangle = [&](int i,int j,int k) {
        const auto a=start+i*2, b=start+j*2, c=start+k*2;
        mesh.idx.insert(mesh.idx.end(),{a,b,c,c+1,b+1,a+1});
    };
    const float width=species==S::Willow ? .34f : species==S::Birch ? .84f :
                      species==S::Elm ? .76f : species==S::HoneyLocust ? .65f :
                      species==S::Auto ? 1.f : 1.20f;
    point(0,0,0,253,779);
    if (coarse) {
        const float t=species==S::Ginkgo ? .76f : .43f;
        point(t,.34f*width,.05f,422,525);
        point(1,0,0,262,176);
        point(t,-.34f*width,.05f,93,525);
        triangle(0,1,2); triangle(0,2,3);
        return;
    }
    // Each half runs from the petiole to the apex. UV width can be
    // independent of the contour, so even deep sinuses stay inside the scan.
    struct Edge { float t, w, u; };
    static const Edge lobes[]={{.14f,.26f,101},{.34f,.48f,163},{.46f,.24f,91},
                               {.74f,.41f,96},{.67f,.113f,34}};
    static const Edge fan[]={{.26f,.061f,43},{.77f,.54f,78},{.91f,.34f,36},{1,.09f,8}};
    static const Edge round[]={{.2f,.237f,137},{.46f,.302f,172},{.72f,.167f,102}};
    const bool lobed=species==S::Maple || species==S::Plane;
    const bool ginkgo=species==S::Ginkgo;
    const Edge* edge=lobed ? lobes : ginkgo ? fan : round;
    int count=lobed ? 5 : ginkgo ? 4 : 3;
    auto rim=[&](int i,float sign) {
        const auto& e=edge[i];
        float t=e.t, w=e.w;
        if (species==S::Plane && (i==2 || i==4)) w+=.079f;
        if (!lobed && !ginkgo) {
            w*=width;
            if (species==S::Linden && i==0) t=.105f;
            if (species==S::Birch && i==0) w*=1.29f;
            if (species==S::HoneyLocust && i==2) w*=1.42f;
        }
        point(t,sign*w,.06f-.22f*sq(t-.5f),256+sign*e.u,779-614*e.t);
    };
    for (int i=0;i<count;++i) rim(i,1);
    point(ginkgo?.85f:1.f,0,0,261,ginkgo?257.f:165.f);
    for (int i=count-1;i>=0;--i) rim(i,-1);
    point(.46f,0,.106f,256,497);
    const int ring=2*count+2;
    for (int i=0;i<ring;++i) triangle(i,(i+1)%ring,ring);
}

// In plant space both the height and the full canopy diameter are one.
// The fork, crown envelope and shoot habit change independently.
struct TreeHabit {
    int boughs;
    float trunk, fork, spread, taper, lift, arch, leafSize;
};
TreeHabit treeHabit(TreeSpecies s) {
    switch (s) {
    //                          trunk  fork  span  taper lift  arch   leaf length
    case TreeSpecies::Maple:  return {12,.97f,.32f,.37f,.75f,.57f,-.032f,.041f};
    case TreeSpecies::Birch:  return {13,.68f,.35f,.26f,.78f,.56f, .034f,.035f};
    case TreeSpecies::Willow: return {14,1.12f,.29f,.38f,.69f,.74f,.082f,.061f};
    case TreeSpecies::Plane:  return {11,1.14f,.35f,.42f,.76f,.61f,-.021f,.045f};
    case TreeSpecies::Elm:    return {12,.99f,.32f,.42f,.74f,.74f,-.057f,.041f};
    case TreeSpecies::Ginkgo: return {14,.84f,.34f,.28f,.85f,.52f,-.014f,.037f};
    case TreeSpecies::HoneyLocust: return {11,.86f,.36f,.39f,.68f,.61f,.037f,.034f};
    default:                  return {14,1.f,.32f,.34f,.68f,.55f,-.009f,.04f};
    }
}

// A continuous shoot is kept at every level on weeping trees. Sparse
// compound sprays use opposite pairs along the rachis.
void shoot(SimpleMeshData& wood, SimpleMeshData& leaves, Vec3 base, Vec3 end,
           Vec3 outward, ShapeNoise noise, TreeSpecies s, int lod, float size) {
    const Vec3 axis=normalize(end-base);
    const Vec3 side=normalizeSafe(cross(treeUp,axis),outward);
    const Vec3 across=cross(axis,side);
    const float exposure=saturate((end.y-.46f)*1.50f+lengthXZ(end)*.67f);
    Vec3 color=lerp(Vec3(.43f,.55f,.61f),Vec3(1.48f,1.28f,.87f),exposure);
    color*=.83f+.38f*noise.next();
    const bool compound=s==TreeSpecies::HoneyLocust;
    const bool weeping=s==TreeSpecies::Willow;
    const float phase=noise.next()*TWO_PI;
    if (lod<2 || weeping) limb(wood,3,{{base,.00168f},{end,.00048f}},phase);
    const int count=lod==0 ? (compound ? 10 : weeping ? 9 : 7) : (lod==1 ? 5 : 3);
    const float scale=lod==0 ? 1.f : lod==1 ? 1.72f : 3.15f;
    for (int j=0;j<count;++j) {
        const float t = compound && lod==0 ? (.96f+float(j/2))/5 : (j+1.f)/count;
        const float spin=compound ? phase+j*PI : phase+2.40f*j+.53f*noise.next();
        const Vec3 dir=side*std::cos(spin)+across*std::sin(spin);
        Vec3 run=normalize(axis*(.49f+.50f*noise.next()) + dir*(weeping?.49f:1.f)
                           -treeUp*((weeping?.58f:.075f)+.48f*noise.next()));
        const Vec3 face=treeUp+outward*.58f+side*(.9f*noise.next()-.45f);
        const Vec3 tint=lerp(Vec3(.63f,.77f,.73f),Vec3(1.38f,1.22f,1.03f),noise.next());
        const float len=size*(.71f+.53f*noise.next())*scale;
        blade(leaves,lerp(base,end,t),run*len,face,color*tint,lod!=0,s,noise.next());
    }
}

void buildTree(SimpleMeshData& wood, SimpleMeshData& leaves, int variant, int lod) {
    using S=TreeSpecies;
    const S s=S(1+variant/treeShapesPerSpecies);
    const TreeHabit habit=treeHabit(s);
    ShapeNoise noise{139u+uint32_t(variant)*3701u};
    const float phase=noise.next()*TWO_PI;
    const float thick=habit.trunk;
    const bool willow=s==S::Willow, birch=s==S::Birch;
    const Vec3 lean=radial(phase)*(.025f+.052f*noise.next());
    const Vec3 fork=treeUp*(habit.fork+.032f*noise.next())+lean*.32f;
    const Vec3 leader=treeUp*.57f+lean;
    const Vec3 top=treeUp*(willow?.83f:.804f)+lean*.42f;
    limb(wood,lod==0?24:lod==1?11:6,{
        {treeUp*-.016f,.081f*thick},{treeUp*.021f,.061f*thick},
        {treeUp*.065f-lean*.10f,.048f*thick},{treeUp*.163f-lean*.14f,.040f*thick},
        {fork-treeUp*.037f,.036f*thick},{fork,.038f*thick},{lerp(fork,leader,.35f),.028f*thick},
        {leader,.02f*thick},{top,.008f*thick}},phase,true);
    if (lod==0) for (int j=0;j<6;++j) {
        const Vec3 root=radial(phase+j*TWO_PI/6);
        limb(wood,7,{{root*.024f+treeUp*.078f,.022f*thick},
                    {root*.064f+treeUp*.012f,.021f*thick},{root*.132f-treeUp*.015f,.008f}},phase+j);
    }
    for (int i=0;i<habit.boughs;++i) {
        const float a=phase+i*2.39996f+.52f*noise.next();
        const Vec3 d=radial(a), side(d.z,0,-d.x);
        const float h=float(i)/(habit.boughs-1);
        const Vec3 source=h<.68f ? lerp(fork,leader,h/.68f) : lerp(leader,top,(h-.68f)/.32f);
        const float taper=(s==S::Ginkgo || birch) ? h : h*h;
        const float span=habit.spread*(.89f+.21f*noise.next())*(1-habit.taper*taper);
        const float lift=lerpf(habit.lift,willow?.934f:.88f,h);
        const Vec3 crown=d*span+treeUp*(lift+.078f*(noise.next()-.43f))+lean*h;
        // Short upper forks have less room for a dogleg before the collar
        // folds into itself. Scale the offset with the remaining span.
        const float room=saturate(span*6.f);
        const Vec3 bend=lerp(source,crown,s==S::Elm?.29f:.37f)+
                        (side*(.094f*noise.next()-.047f)+treeUp*habit.arch)*room;
        const Vec3 split=lerp(bend,crown,.53f)+side*((.072f*noise.next()-.036f)*room);
        const float scale=(1.f-.49f*h)*thick;
        if (lod==2) {
            limb(wood,4,{{source,.024f*scale},{bend,.014f*scale},{crown,.004f}},a);
        } else {
            const Vec3 arch=side*(.009f*std::sin(a*3))+treeUp*.008f;
            limb(wood,lod==0?10:5,{{source,.025f*scale},
                     {lerp(source,bend,.31f)+arch*.55f,.021f*scale},
                     {lerp(source,bend,.71f)+arch,.0155f*scale},{bend,.014f*scale},
                     {split,.010f*scale},{crown,.004f}},a);
        }
        for (int j=0;j<5;++j) {
            const float sign=j%2 ? -1.f : 1.f;
            Vec3 base=j<2 ? lerp(bend,split,.52f+.37f*noise.next()) : lerp(split,crown,(j-2)*.5f);
            Vec3 dir=normalize(d*(.21f+.93f*noise.next())+side*(sign*(j==4?.25f:1.f)));
            float rise=(j<2?-.031f:.013f)+.123f*noise.next()-.047f*h;
            if (s==S::Ginkgo) rise+=.047f;
            if (willow) rise-=.053f;
            const Vec3 end=base+dir*((.078f+.066f*noise.next())*(birch?.80f:1.f))+treeUp*rise;
            const Vec3 elbow=lerp(base,end,.55f)+treeUp*(willow?.033f:-.019f);
            if (lod<2) limb(wood,lod==0?5:3,{{base,.006f},{elbow,.0043f},{end,.0018f}},a+j);
            else limb(wood,3,{{base,.0055f},{end,.002f}},a+j);
            for (int k=0;k<5;++k) {
                const Vec3 start=k<2 ? lerp(base,elbow,.57f+.36f*k) : lerp(elbow,end,(k-2)*.5f);
                const Vec3 fan=radial(a+2.39996f*k+noise.next());
                const Vec3 twigEnd=start+dir*.042f+fan*.058f+treeUp*(.101f*noise.next()-.036f);
                const bool keep=lod<2 || k==1 || k==4;
                if (keep && lod<2) limb(wood,3,{{start,.0026f},{twigEnd,.0013f}},a+k);
                for (int l=0;l<2;++l) {
                    const Vec3 axis=radial(a+2.39996f*k+1.63f*l+noise.next());
                    const float reach=.052f+.041f*noise.next();
                    float y=.116f*noise.next()-.052f;
                    if (birch) y-=.043f;
                    if (willow) y=-(.115f+.148f*noise.next())*(1-.76f*h*h);
                    const Vec3 tip=twigEnd+axis*(willow ? reach*.49f : reach)+treeUp*y;
                    // Generate the same skeleton at every LOD. Leaf counts must
                    // never perturb the sequence that shapes the next branch.
                    if (keep && (lod==0 || l==k%2))
                        shoot(wood,leaves,twigEnd,tip,d,noise,s,lod,habit.leafSize);
                }
            }
        }
    }
}
