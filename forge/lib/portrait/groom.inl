// Scalp and temple guides generate tapered ribbons with a common strand
// atlas. They stay attached in bind space through all poses.
inline void groom(bool f) {
    With scope;
    G.shade = kShadeStrand;
    G.dens = .42f;
    G.paint = [f](const S& s, M& m) {
        float fibre = noise(Vec3(s.u*638, s.v*8, .572f));
        float tuft = noise(Vec3(s.u*176,s.v*4,.16f));
        m.c = (f ? Vec3(.465f,.226f,.115f) : Vec3(.252f,.161f,.106f))*
              (.94f+.52f*fibre+.56f*tuft);
        m.h = .000063f * fibre;
        m.r = .78f + .05f*tuft;
    };
    Piece locks;
    locks.W=.70f; locks.H=.60f;
    const int segments = lodDiv(15,5);
    const int count = lodDiv(930,150);
    auto ribbon = [&](int i, auto at, float width, Vec3 axis) {
        const uint32_t first = (uint32_t)locks.v.size();
        Vec3 prev = at(0);
        // Fixed UV cells, also when distant levels omit individual locks.
        const bool longHair = i>=930 && i<1042;
        int cell = longHair ? i-930 : (i>=1042 ? i-112 : i);
        const float u = float(cell%160)/160.f, v = longHair ? .675f : float(cell/160)*.095f;
        for (int j=0; j<=segments; ++j) {
            float t = float(j)/segments;
            Vec3 p=at(t);
            Vec3 along = normalizeSafe(at(std::min(1.f,t+.008f))-prev,Vec3(0,1,0));
            Vec3 n = normalizeSafe(cross(axis,along),Vec3(0,0,1));
            Vec3 side = normalizeSafe(cross(along,n),axis);
            axis = side;
            float r = width*(.04f+std::sqrt(std::max(0.f,1-t*t)))*(.60f+.4f*sst(0,.34f,t));
            for (int k=0;k<2;++k) {
                Vtx q;
                q.rootToTip=t;
                q.lockLength=longHair ? 1.f : .18f;
                q.p=world(p+side*(k ? r:-r),f);
                q.n=normalizeSafe(n+side*(k ? .2f:-.2f),n);
                q.u=u+(.02f+k*.46f)/160.f;
                q.v=v+.004f+t*(longHair ? .318f:.087f); q.a=q.u*locks.W; q.b=q.v*locks.H;
                locks.v.push_back(q);
            }
            if (j) {
                uint32_t a = first+2*j-2;
                locks.ix.insert(locks.ix.end(),{a,a+1,a+3,a,a+3,a+2});
            }
            prev=p;
        }
    };
    for (int i=0;i<count;++i) {
        // Short, loosely grouped locks sweep from the temple over the crown.
        float angle = (hf(i,71,3)-.5f)*5.9f, sign = angle>0 ? 1.f:-1.f;
        float az = std::abs(angle);
        float start = .864f - .027f*sst(.4f,1.04f,az) - .111f*sst(.9f,1.37f,az)
                    - .33f*sst(1.68f,2.66f,az);
        if (!f) start=std::max(start,.838f-.136f*sst(1.77f,2.8f,az));
        float v0 = lerpf(start,.941f,hf(i,18,20));
        float span = std::min(.026f+.069f*hf(i,17,50),.983f-v0);
        float bend = (f ? sign*.36f:.37f) + (hf(i,3,49)-.5f)*.33f;
        float height = lerpf(2.f,6.5f,hf(i,45,1)) * (f ? 1.20f:1.f);
        float wave = hf(i,51,38)*2*kPi;
        auto strand = [=](float t) {
            float a = angle+bend*t;
            float v = std::min(.994f,v0+span*t);
            Vec3 p = local(point(fr(.5f+a/(2*kPi)),v,f),f);
            Vec3 n = normalizeSafe(p-Vec3(0,24,-12),Vec3(0,1,0));
            float crest = std::sin(t*kPi);
            return p + n*(-2+height*crest + 1.1f*std::sin(8*t+wave)*crest);
        };
        Vec3 tangent(std::cos(angle),.04f,-std::sin(angle));
        // An interpolated guide keeps the ribbon from doubling back
        // where a sampled curl travels across the crown.
        Vec3 p0=strand(0), p3=strand(1);
        Vec3 p1=strand(.32f), p2=strand(.68f);
        ribbon(i,[=](float t) {
            float s=1-t;
            return p0*(s*s*s)+p1*(3*s*s*t)+p2*(3*s*t*t)+p3*(t*t*t);
        },.14f+.42f*hf(i,12,51),tangent);
    }
    if (f) {
        // A few loose locks gathered near the temple, curling outside the cheek.
        for (int i=0; i<lodDiv(112,18); ++i) {
            float sign = (i&1)?1.f:-1.f;
            float u=hf(i,18,3), a=hf(i,17,9), b=hf(i,10,82);
            ribbon(i+930,[=](float t) {
                float y=63.f-(125+56*a+7*sign)*t;
                float splay = std::sin(kPi*t);
                float x=54+14*sst(0,.35f,t)+5*std::sin(10*t+sign+2.4f*b)+4*u + splay*(a-.4f)*8;
                float z=49-22*t+10*std::cos(11*t+2.4f*u+sign)+10*b;
                return Vec3(x*sign,y,z);
            },.075f+.112f*u,Vec3(-1,0,.18f*sign));
        }
    }
    // Fine short wisps irregularly follow the parting at the hairline.
    for (int i=0; i<lodDiv(125,22); ++i) {
        float side = (i&1) ? 1.f:-1.f;
        float radius = hf(i,21,4), curl = hf(i,19,7);
        float a = (f ? .16f*side : -.34f) + .52f*radius;
        ribbon(i+1042,[=](float t) {
            float az = a + side*.42f*t + .11f*std::sin(t*4 + curl);
            float v = .883f - (.033f+.032f*curl)*t;
            Vec3 p=local(point(fr(.5f+az/(2*kPi)),v,f),f);
            return p + normalizeSafe(p, Vec3(0,0,1))*(-2 + 6*std::sin(kPi*t) + 3*t);
        },.112f+.155f*radius,Vec3(1,0,0));
    }
    // Two sides share the same pigment, with separate normals for back faces.
    const int vertices = (int)locks.v.size();
    size_t indices = locks.ix.size();
    for (int i=0;i<vertices;++i) {
        Vtx v = locks.v[i]; v.n=v.n*-1.f; v.p=v.p+v.n*.000024f; v.u+=.5f/160.f; v.a=v.u*locks.W; locks.v.push_back(v);
    }
    for (size_t i=0;i<indices;i+=3) {
        for (int j=2;j>=0;--j) locks.ix.push_back(locks.ix[i+j]+vertices);
    }
    finalizePiece(locks);
}
