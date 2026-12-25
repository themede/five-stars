// Flowering plants in metres. Generation is local to a planter, so changing
// the planting scheme leaves the city's placement and simulation RNG alone.
struct FlowerGeometry {
    SimpleMeshData stems, leaves, petals, distant;
    uint32_t state=1;
    float pick(float low,float high) {
        state=1664525u*state+1013904223u;
        return lerpf(low,high,float(state>>8)/16777216.f);
    }
    static Vec3 dir(float a) { return Vec3(std::sin(a),0,std::cos(a)); }

    static void point(SimpleMeshData& m,Vec3 p,Vec3 n,Vec3 tangent,Vec3 color,
                      float u,float v,int sign=1) {
        SimpleVertex a{};
        a.pos=p; a.nrm=n; a.col=color;
        a.uv[0]=u; a.uv[1]=v;
        a.tan[0]=int8_t(127*tangent.x); a.tan[1]=int8_t(127*tangent.y);
        a.tan[2]=int8_t(127*tangent.z); a.tan[3]=int8_t(127*sign);
        m.verts.push_back(a);
    }

    // Two-sided curved strips with a centre ridge. Vertex normals on the
    // underside must face outwards when the renderer checks winding.
    struct Blade {
        Vec3 p[5][3], color[5][3];
        void emit(SimpleMeshData& m,bool leaf) const {
            const uint32_t start=uint32_t(m.verts.size());
            const float widths[]={.022f,.131f,.171f,.095f,.005f};
            const float heights[]={.759f,.637f,.494f,.341f,.181f};
            for (int j=0;j<5;++j) for (int i=0;i<3;++i) {
                const Vec3 tangent=normalize(p[j][i==2?2:i+1]-p[j][i==0?0:i-1]);
                const Vec3 along=p[j==4?4:j+1][i]-p[j==0?0:j-1][i];
                const Vec3 n=normalize(cross(tangent,along));
                const float u=leaf ? .249f+(i-1)*widths[j] : .055f+.445f*i;
                const float v=leaf ? heights[j] : .064f+.218f*j;
                point(m,p[j][i],n,tangent,color[j][i],u,v,leaf?-1:1);
                point(m,p[j][i],-n,tangent,color[j][i]*(leaf?1.13f:.86f),u,v,leaf?1:-1);
                if (i && j) {
                    const uint32_t a=start+2*((j-1)*3+i-1), b=a+2,c=a+6,d=c+2;
                    m.idx.insert(m.idx.end(),{a,b,c,c,b,d,c+1,b+1,a+1,d+1,b+1,c+1});
                }
            }
        }
    };

    // A closed spindle, from pointed green sepals to convex pollen disks.
    static void oval(SimpleMeshData& m,Vec3 center,Vec3 axis,float r,float h,Vec3 tint,int sides) {
        const Vec3 x=normalize(cross(axis,std::fabs(axis.y)>.93f ? Vec3(0,0,1) : up));
        const Vec3 z=cross(x,axis);
        const auto base=uint32_t(m.verts.size());
        point(m,center-axis*h,-axis,x,tint*.55f,0,0);
        for (int j=0;j<2;++j) for (int i=0;i<sides;++i) {
            float a=TWO_PI*i/sides;
            Vec3 d=x*std::sin(a)+z*std::cos(a);
            float y=j?.45f:-.34f;
            point(m,center+axis*(y*h)+d*(r*(j?.85f:.96f)),normalize(d*h+axis*(y*r)),
                  cross(axis,d),tint*(j?1.f:.74f),0,0);
        }
        uint32_t tip=uint32_t(m.verts.size());
        point(m,center+axis*h,axis,x,tint*1.13f,0,0);
        for (int i=0;i<sides;++i) {
            uint32_t a=base+1+i,b=base+1+(i+1)%sides,c=a+sides,d=b+sides;
            m.idx.insert(m.idx.end(),{base,b,a,a,b,c,c,b,d,c,d,tip});
        }
    }

    void leaf(Vec3 root,Vec3 heading,float length,float rise,float width) {
        const Vec3 side=normalize(cross(heading,up));
        const float bend=pick(-.18f,.18f), roll=pick(-.44f,.44f);
        const Vec3 tint=lerp(Vec3(.51f,.71f,.69f),Vec3(1.02f,1.09f,.74f),pick(0,1));
        const float outline[]={.085f,.77f,1,.61f,.024f};
        Blade b;
        for (int j=0;j<5;++j) {
            float t=.25f*j;
            Vec3 mid=root+heading*(length*t)+side*(bend*length*t*t)
                   +up*(rise*t+length*t*(1-t)*.92f);
            for (int i=0;i<3;++i) {
                float edge=float(i-1), half=outline[j]*width;
                b.p[j][i]=mid+(side+up*roll)*(half*edge)-up*(.27f*half*std::fabs(edge));
                b.color[j][i]=tint*((.45f+.64f*t)*(i==1?1.11f:.96f));
            }
        }
        b.emit(leaves,true);
        // Broad flashes of the same colour remain when veins are subpixel.
        Vec3 c=tint*Vec3(.081f,.19f,.032f);
        quad(distant,root,b.p[2][2],b.p[4][1],b.p[2][0],c);
        quad(distant,root,b.p[2][0],b.p[4][1],b.p[2][2],c);
    }

    // Pink coneflowers, ivory daisies and black-eyed Susans share a ray
    // structure. Their profiles, tip widths and cone sizes differ.
    void bloom(Vec3 head,Vec3 axis,int kind,float scale,float phase) {
        const bool pink=kind==0, white=kind==1;
        const int rays=pink?10:white?15:11;
        const float radius=(pink?.067f:white?.052f:.057f)*scale;
        const float disk=radius*(pink?.244f:white?.218f:.266f);
        const float cone=disk*(pink?.84f:white?.44f:.62f);
        Vec3 hue=pink ? lerp(Vec3(.76f,.018f,.114f),Vec3(1,.215f,.435f),pick(0,1))
                      : white ? Vec3(1,.948f,.859f) : Vec3(1,.478f,.022f);
        const Vec3 core=pink?Vec3(.50f,.126f,.017f):white?Vec3(1,.52f,.027f):Vec3(.084f,.025f,.013f);
        const Vec3 x=normalize(cross(axis,Vec3(0,0,1))), z=cross(x,axis);
        oval(stems,head-axis*.005f,axis,disk*1.04f,.011f,Vec3(.063f,.158f,.027f),7);
        for (int k=0;k<rays;++k) {
            float a=phase+(k+pick(-.086f,.086f))*TWO_PI/rays;
            Vec3 d=x*std::sin(a)+z*std::cos(a), side=cross(d,axis);
            float len=radius*pick(.88f,1.09f), half=len*(white?.135f:pink?.195f:.21f);
            float curl=pick(-.13f,.16f)+(pink?-.32f:white?.02f:.10f);
            float twist=pick(-.29f,.29f);
            Vec3 dye=hue*pick(.83f,1.09f);
            const float shape[]={.24f,.70f,1.f,.94f,.56f};
            Blade b;
            for (int j=0;j<5;++j) {
                const float t=j*.25f, f=shape[j]*half;
                const float arc=(.44f*t*(1-t)+curl*t*t)*len;
                Vec3 mid=head+d*lerpf(disk*.52f,len,t)+axis*(arc+.0019f*(k%2));
                for (int i=0;i<3;++i) {
                    float s=float(i-1);
                    float scallop=j==4 ? (i==1 && pink?.044f:.081f*std::fabs(s)) : 0;
                    b.p[j][i]=mid+side*(s*f)+axis*(f*(twist*s+.255f*s*s))-d*(len*scallop);
                    Vec3 tip=lerp(dye,Vec3(1,.87f,.79f),pink?.27f*t*t:.044f*t);
                    Vec3 throat=white?Vec3(.88f,.56f,.151f):dye*Vec3(.46f,.164f,.31f);
                    b.color[j][i]=lerp(throat,tip,smoothstep01(t*2.8f))*(i==1?.93f:1.07f);
                }
            }
            b.emit(petals,false);
        }
        oval(stems,head+axis*.004f,axis,disk,cone,core,12);
        // Pollen follows a spiral over the dome. The darker eye stays open.
        for (int i=0;i<27;++i) {
            float a=phase+i*2.39996f, t=std::sqrt((i+.55f)/27);
            Vec3 radial=x*std::cos(a)+z*std::sin(a);
            Vec3 p=head+radial*(t*disk*.92f)+axis*(.004f+cone*(1-.61f*t));
            Vec3 n=normalize(axis+radial*t), dx=cross(n,radial)*(disk*.114f), dy=cross(n,dx);
            Vec3 pollen=t>.67f ? (kind==2?Vec3(.49f,.193f,.025f):Vec3(1,.65f,.073f)) : core;
            face(stems,p,dx,dy,pollen*pick(.69f,1.22f));
        }
        oval(distant,head,axis,radius*.89f,.014f,hue*.86f,5);
    }

    // A closed flower shows only the folded tips between overlapping sepals.
    void bud(Vec3 head,Vec3 axis,Vec3 green,int kind) {
        Vec3 tip=kind==0?Vec3(.71f,.028f,.14f):kind==1?cream:Vec3(.94f,.39f,.032f);
        Vec3 side=normalize(cross(axis,Vec3(0,0,1))), out=cross(side,axis);
        oval(stems,head,axis,.012f,.014f,green,9);
        oval(stems,head+axis*.012f,axis,.009f,.013f,tip,9);
        for (int i=0;i<7;++i) {
            float a=TWO_PI*i/7, h=.012f+.008f*std::sin(i*7.f);
            Vec3 d=side*std::sin(a)+out*std::cos(a), s=cross(axis,d)*.0056f;
            Vec3 base=head-axis*.012f+d*.004f, mid=head+d*.013f, end=head+axis*h+d*.008f;
            quad(stems,base,mid+s,end,mid-s,green*(.85f+.15f*std::sin(a)));
            quad(stems,base,mid-s,end,mid+s,green*.68f);
        }
        oval(distant,head,axis,.012f,.021f,green,4);
    }

    // Low, spreading alyssum. Each group follows the outside of the planter
    // and hangs just over the lip, leaving patches of soil between groups.
    void borderFlowers(Vec3 root,Vec3 out) {
        Vec3 side=cross(up,out);
        float phase=pick(0,TWO_PI);
        Vec3 tint=lerp(Vec3(.40f,.23f,.76f),Vec3(.94f,.825f,1),pick(0,1));
        for (int j=-1;j<=1;++j) {
            Vec3 start=root+side*(j*.036f);
            Vec3 spray=start+out*pick(.023f,.131f)+side*(.043f*j)+up*pick(.094f,.169f);
            Vec3 elbow=lerp(start,spray,.55f)+up*.022f;
            Vec3 stalk(.064f,.172f,.037f);
            tube(stems,start,elbow,.003f,stalk,3);
            tube(stems,elbow,spray,.0022f,stalk,3);
            for (int k=0;k<5;++k) {
                Vec3 p=lerp(start,elbow,.48f+.125f*k);
                float length=pick(.066f,.113f);
                leaf(p,dir(phase+2.4f*k+j),length,pick(.013f,.050f),length*.244f);
            }
            for (int i=0;i<9;++i) {
                Vec3 d=dir(phase+i*2.4f), n=normalize(up+d*(i*.135f));
                float t=std::sqrt(i*.125f);
                Vec3 center=spray+d*(.036f*t)+up*(.025f-.019f*t*t);
                Vec3 x=normalize(cross(n,d)),z=cross(x,n);
                Vec3 filament=x*.0012f;
                face(stems,(spray+center)*.5f,filament,(center-spray)*.5f,stalk);
                face(stems,(spray+center)*.5f,-filament,(center-spray)*.5f,stalk);
                Vec3 c=lerp(tint,Vec3(1,.94f,.98f),pick(0,.5f));
                for (int k=0;k<4;++k) {
                    float a=phase+i+k*PI*.5f+.115f*std::sin(i+3.f*k);
                    Vec3 along=x*std::sin(a)+z*std::cos(a);
                    Vec3 edge=cross(along,n);
                    const float r=.0129f+.002f*std::cos(a*3+i);
                    const float run[]={0,.49f,.88f,1,.88f,.49f};
                    const float span[]={0,.39f,.29f,0,-.29f,-.39f};
                    const auto first=uint32_t(stems.verts.size());
                    for (int p=0;p<6;++p) {
                        float u=run[p], v=span[p];
                        Vec3 pos=center+(along*u+edge*v+n*(.29f*u*u+.22f*v*v))*r;
                        Vec3 normal=normalize(n-along*(.58f*u)-edge*(.44f*v));
                        Vec3 tangent=normalize(edge-normal*dot(edge,normal));
                        Vec3 color=c*(.46f+.58f*u);
                        point(stems,pos,normal,tangent,color,0,0);
                        point(stems,pos,-normal,tangent,color*.79f,0,0,-1);
                        if (p>1) {
                            uint32_t b=first+p*2;
                            stems.idx.insert(stems.idx.end(),{first,b-2,b,b+1,b-1,first+1});
                        }
                    }
                }
                face(stems,center+n*.0013f,x*.0018f,-z*.0018f,Vec3(.94f,.57f,.045f));
            }
            oval(distant,spray,up,.045f,.024f,tint*.77f,5);
        }
    }

    void grow(const CityFixture& fixture) {
        const bool tree=fixture.kind==FixtureKind::TreeBed;
        const int v=fixture.variant;
        state=2873u+173u*uint32_t(v)+uint32_t(std::fabs(fixture.base.x*171+fixture.base.z*79));
        const Wall w{fixture.base,cross(up,fixture.out),fixture.out};
        const float ground=(tree?.57f:.49f)-.018f;
        const float width=tree?.692f:1.033f, depth=tree?.692f:.313f;
        // Scatter small chips on the soil. They sit below the rim.
        for (int i=0;i<270;++i) {
            const float x=pick(-width,width), z=pick(-depth,depth);
            Vec3 p=w.at(x,ground+.0021f+.0014f*std::sin(i*2.4f),z);
            Vec3 grain=dir(pick(0,TWO_PI));
            Vec3 c=lerp(Vec3(.024f,.011f,.004f),Vec3(.19f,.101f,.041f),pick(0,1));
            float halfLength=pick(.006f,.024f), halfWidth=pick(.003f,.010f);
            face(stems,p,grain*halfLength,cross(up,grain)*halfWidth+up*.00084f,c);
        }
        // Stagger drifts of colour along the bed, with a clear trunk opening.
        const int rows=tree?2:3, count=tree?25:14;
        for (int row=0;row<rows;++row) for (int i=0;i<count;++i) {
            const float u=(i+.5f+.39f*(row%2)+pick(-.18f,.18f))/count;
            float x,z;
            if (tree) {
                float a=TWO_PI*u;
                const float r=(row?.62f:.434f)+pick(-.039f,.039f);
                float scale=r/std::pow(std::pow(std::fabs(std::cos(a)),5.f)+
                                       std::pow(std::fabs(std::sin(a)),5.f),.2f);
                x=std::sin(a)*scale; z=std::cos(a)*scale;
            } else {
                x=(u-.5f)*2.036f;
                z=.216f*(row-1)+pick(-.051f,.051f);
            }
            Vec3 root=w.at(x,ground-.004f,z);
            const float phase=pick(0,TWO_PI);
            const bool border=tree ? row==1 : row!=1;
            const float height=pick(.21f,.333f)+(border?-.022f:.072f);
            Vec3 bend=root+dir(phase)*.028f+up*(height*.57f);
            Vec3 head=root+dir(phase+pick(-.7f,.7f))*pick(.028f,.095f)+up*height;
            Vec3 green=Vec3(.061f,.174f,.023f)*pick(.74f,1.16f);
            tube(stems,root,bend,.0047f,green*.69f,5);
            tube(stems,bend,head,.0036f,green,5);
            tube(distant,root,head,.006f,green,3);
            for (int j=0;j<7;++j) {
                Vec3 s=j<5?lerp(root,bend,.13f+j*.168f):lerp(bend,head,j==5?.10f:.43f);
                float len=pick(.107f,.183f)*(1-.074f*j);
                leaf(s,dir(phase+j*2.4f+pick(-.36f,.36f)),len,pick(.041f,.121f)*(1-.064f*j),len*.279f);
            }
            int kind=(int(u*7)+v)%3;
            if (pick(0,1)<.22f) kind=(kind+1)%3;
            Vec3 axis=normalize(up+dir(phase)*pick(.31f,.89f));
            if (pick(0,1)<.12f) bud(head,axis,green,kind);
            else bloom(head,axis,kind,pick(.79f,1.15f),phase);
        }
        for (int j=0;j<4;++j) {
            int count=tree?3:j%2?1:4;
            Vec3 out=j%2?w.right:w.out;
            if (j>=2) out=-out;
            float span=j%2?depth:width;
            for (int k=0;k<count;++k) {
                float u=(k+pick(.29f,.71f))/count*2-1;
                Vec3 p=w.at(0,ground-.003f,0)+out*((j%2?width:depth)-.063f)
                      +cross(up,out)*((span-.052f)*u);
                borderFlowers(p,out);
            }
        }
    }
};
