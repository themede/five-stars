// Included in CityRender's private mesh builder. Each prop is authored in
// metres facing +Z, then transformed once into the district's static batches.
void signPanel(SimpleMeshData& mesh, Vec3 p, Vec3 normal, float width, float height,
               int row, int rows) {
    if (unwanted(mesh)) return;
    const size_t first=mesh.verts.size();
    face(mesh,p,cross(up,normal)*(width*.5f),up*(height*.5f),Vec3(1));
    // In the left-handed view the wall's positive local X is screen-left.
    // Inset for the mip footprint near the border between printed strips.
    for (int i=0;i<4;++i) {
        auto& v=mesh.verts[first+i];
        v.uv[0]=(i==1 || i==2) ? .006f : .994f;
        v.uv[1]=(row+(i>=2 ? .036f : .964f))/rows;
    }
}

// Flat caps share their vertices across the fan. The side UVs run in
// metres around the circumference, so a steel post reads like rolled metal.
void tube(SimpleMeshData& mesh, Vec3 a, Vec3 b, float radius, Vec3 color, int sides=8) {
    const Vec3 axis=normalize(b-a);
    const Vec3 x=normalize(cross(axis,std::fabs(axis.y)>.9f ? Vec3(0,0,1) : up));
    const Vec3 z=cross(x,axis);
    auto radial=[&](int i) {
        const float t=TWO_PI*(i%sides)/sides;
        return (x*std::sin(t)+z*std::cos(t))*radius;
    };
    const uint32_t start=uint32_t(mesh.verts.size());
    const float du=TWO_PI*radius/sides;
    const float h=length(b-a);
    for (int i=0;i<sides;++i) {
        const Vec3 p=radial(i), q=radial(i+1);
        quad(mesh,a+p,a+q,b+q,b+p,color);
        for (int j=0;j<4;++j) {
            SimpleVertex& v=mesh.verts[start+i*4+j];
            v.uv[0]=du*(i+(j==1||j==2));
            v.uv[1]=j<2?0:h;
        }
    }
    for (int end=0;end<=1;++end) {
        const auto base=uint32_t(mesh.verts.size());
        for (int i=0;i<sides;++i) {
            SimpleVertex v=mesh.verts[start+i*4];
            v.pos=(end?b:a)+radial(end ? i : sides-i);
            v.nrm=end?axis:-axis;
            v.tan[0]=int8_t(x.x*127); v.tan[1]=int8_t(x.y*127); v.tan[2]=int8_t(x.z*127);
            v.uv[0]=dot(v.pos,x); v.uv[1]=dot(v.pos,cross(v.nrm,x));
            mesh.verts.push_back(v);
            if (i>1) mesh.idx.insert(mesh.idx.end(),{base,base+i-1,base+i});
        }
    }
}

const Vec3 cream(.92f,.83f,.63f), safetyRed(.78f,.028f,.012f), brass(.92f,.50f,.055f);
const Vec3 silver(.46f,.52f,.55f), darkGreen(.018f,.12f,.069f);

void parasol(CityBatches& m, const Wall& w, float radius, Vec3 tint) {
    tube(m.hardware,w.at(0,.14f,0),w.at(0,2.92f,0),.028f,silver);
    const int n=12;
    for (int i=0;i<n;++i) {
        auto at=[&](int j, float r, float y) {
            float a=TWO_PI*j/n;
            return w.at(std::sin(a)*r,y,std::cos(a)*r);
        };
        const Vec3 a=at(i,radius,2.27f), b=at(i+1,radius,2.27f);
        const Vec3 c=at(i+1,.033f,2.81f), d=at(i,.033f,2.81f);
        const Vec3 col=(i&1) ? cream : tint;
        const Vec3 drop=up*.14f;
        quad(m.fabric,a,b,c,d,col);
        quad(m.fabric,b,a,d,c,col*.77f);
        quad(m.fabric,a-drop,b-drop,b,a,col);
        quad(m.fabric,b-drop,a-drop,a,b,col*.69f);
        tube(m.hardware,a-up*.013f,d-up*.018f,.008f,rail,4);
    }
}

void cafe(CityBatches& m,const Wall& w,int variant) {
    const Vec3 tints[]={safetyRed,Vec3(.015f,.32f,.26f),Vec3(.94f,.37f,.025f),Vec3(.03f,.24f,.64f)};
    const Vec3 tint=tints[variant%4];
    parasol(m,w,1.54f,tint);
    tube(m.hardware,w.at(0,0,0),w.at(0,.086f,0),.315f,rail,12);
    tube(m.hardware,w.at(0,.06f,0),w.at(0,.77f,0),.063f,rail);
    tube(m.fabric,w.at(0,.73f,0),w.at(0,.782f,0),.505f,tint,24);
    for (int s : {-1,1}) {
        Wall chair{w.at(.87f*s,0,0),w.out*float(s),w.right*float(-s)};
        for (int k : {-1,1}) {
            const float x=k*.195f;
            tube(m.hardware,chair.at(x,0,.22f),chair.at(x,.85f,-.25f),.018f,rail);
            tube(m.hardware,chair.at(x,0,-.22f),chair.at(x,.455f,.20f),.018f,rail);
        }
        for (int j=0;j<4;++j)
            chair.box(m.fabric,0,.461f,.112f*j-.17f,.226f,.017f,.05f,tint);
        for (int j=0;j<2;++j)
            chair.box(m.fabric,0,.72f+.11f*j,-.204f-.052f*j,.22f,.046f,.019f,tint);
        const Vec3 p=w.at(.28f*s,.782f,-.12f*s);
        tube(m.fabric,p,p+up*.126f,.048f,cream);
        tube(m.fabric,p+up*.118f,p+up*.132f,.054f,rail);
    }
}

void foodCart(CityBatches& m, const Wall& w, int brand) {
    const bool hot=brand==3;
    parasol(m,w,1.65f,hot?brass:darkGreen);
    w.box(m.hardware,0,.655f,0,1.13f,.393f,.51f,silver);
    w.box(m.hardware,0,1.057f,0,1.18f,.042f,.59f,Vec3(.69f));
    w.box(m.hardware,0,.32f,0,1.165f,.045f,.537f,rail);
    w.box(m.fabric,0,.69f,.524f,1.1f,.243f,.026f,hot?brass:darkGreen);
    signPanel(m.signs,w.at(0,.69f,.558f),w.out,2.14f,.39f,brand,6);
    for (int s : {-1,1}) {
        const Vec3 p=w.at(s*.84f,.217f,0);
        for (int side : {-1,1}) {
            const Vec3 z=w.out*float(side);
            tube(m.fabric,p+z*.39f,p+z*.526f,.214f,Vec3(.018f),14);
            tube(m.hardware,p+z*.523f,p+z*.543f,.121f,silver,12);
        }
        w.box(m.hardware,.94f*s,1.31f,-.39f,.023f,.25f,.023f,rail);
    }
    w.box(m.hardware,0,1.56f,-.29f,1.04f,.029f,.23f,silver);
    for (int i=0;i<9;++i) {
        const Vec3 p=w.at(-.87f+i*.113f,1.095f,.24f);
        if (hot) {
            tube(m.fabric,p+up*.066f-w.out*.166f,p+up*.066f+w.out*.166f,.048f,Vec3(.69f,.172f,.042f));
            tube(m.hardware,p,p+up*.019f,.07f,rail);
        } else {
            tube(m.fabric,p,p+up*(.14f+.023f*(i%3)),.051f,cream);
        }
    }
    for (int i=0;i<3;++i) {
        const Vec3 p=w.at(.35f+.16f*i,1.099f,.36f);
        tube(m.fabric,p,p+up*.205f,.058f,i==0?safetyRed:i==1?brass:cream);
        tube(m.fabric,p+up*.2f,p+up*.26f,.025f,cream);
    }
    for (int i=0;i<6;++i) {
        const Vec3 p=w.at(-.81f+i*.21f,1.59f,-.26f);
        tube(m.fabric,p,p+up*.205f,.082f,(i&1)?safetyRed:Vec3(.028f,.27f,.62f));
        tube(m.hardware,p+up*.201f,p+up*.218f,.085f,silver);
    }
}

void newsstand(CityBatches& m,const Wall& w) {
    w.box(m.hardware,0,1.25f,-.20f,1.5f,1.25f,.58f,darkGreen);
    w.box(m.hardware,0,2.57f,0,1.65f,.08f,1.01f,rail);
    w.box(m.hardware,0,2.23f,.65f,1.55f,.28f,.28f,darkGreen);
    signPanel(m.signs,w.at(0,2.23f,.94f),w.out,3.f,.475f,5,6);
    signPanel(m.signs,w.at(0,2.19f,-.79f),-w.out,2.92f,.48f,5,6);
    w.box(m.lenses,0,1.945f,.714f,1.4f,.013f,.055f,cream);
    for (int s : {-1,1}) {
        w.box(m.hardware,s*1.446f,1.13f,.56f,.056f,1.13f,.3f,rail);
        w.box(m.hardware,s*1.50f,.56f,-.17f,.031f,.53f,.54f,rail);
    }
    const Vec3 covers[] = {cream,safetyRed,Vec3(.04f,.18f,.37f),brass,Vec3(.4f,.023f,.11f)};
    for (int j=0;j<4;++j) {
        const float y=.26f+.407f*j, z=.765f-j*.063f;
        w.box(m.hardware,0,y,z-.12f,1.41f,.028f,.217f,rail);
        for (int i=0;i<10;++i) {
            const float x=(i-4.5f)*.27f;
            const int k=(i*7+j*3+i/3)%5;
            w.box(m.fabric,x,y+.192f,z,.123f,.163f,.051f,covers[k]);
            w.box(m.fabric,x,y+.305f,z+.056f,.104f,.023f,.006f,covers[(k+1)%5]);
            w.box(m.fabric,x-.037f,y+.179f,z+.057f,.058f,.067f,.006f,covers[(k+3)%5]);
            for (int l=0;l<3;++l)
                w.box(m.fabric,x+.064f,y+.153f+l*.033f,z+.057f,.034f,.007f,.006f,k?cream:rail);
        }
    }
}

void bikeRack(CityBatches& m,const Wall& w) {
    for (int i=-1;i<=1;++i) {
        const float z=i*.68f;
        for (int s : {-1,1}) {
            tube(m.hardware,w.at(.34f*s,0,z),w.at(.34f*s,.72f,z),.025f,silver);
            tube(m.hardware,w.at(.34f*s,0,z),w.at(.34f*s,.05f,z),.084f,rail);
        }
        tube(m.hardware,w.at(-.34f,.72f,z),w.at(.34f,.72f,z),.027f,silver);
        if (i==1) continue;
        const Vec3 frame=i ? brass : Vec3(.016f,.19f,.67f);
        auto p = [&](float x, float y) { return w.at(x,y,z+.17f); };
        Vec3 rear=p(-.614f,.34f),front=p(.614f,.34f);
        for (Vec3 hub : {rear,front}) {
            auto rim=[&](int j){
                const float angle=TWO_PI*j/20;
                return hub+(w.right*std::cos(angle)+up*std::sin(angle))*.315f;
            };
            for (int j=0;j<20;++j) {
                tube(m.fabric,rim(j),rim(j+1),.027f,Vec3(.013f),6);
                if (!(j%2)) tube(m.hardware,hub,rim(j),.005f,silver,3);
            }
        }
        const Vec3 crank=p(-.084f,.30f), saddle=p(-.22f,.86f), stem=p(.44f,.79f);
        tube(m.hardware,rear,crank,.02f,frame);
        tube(m.hardware,rear,saddle,.018f,frame);
        tube(m.hardware,crank,saddle,.035f,frame);
        tube(m.hardware,crank,stem,.036f,frame);
        tube(m.hardware,saddle,stem,.025f,frame);
        tube(m.hardware,front,p(.362f,1.03f),.026f,frame);
        tube(m.hardware,p(.36f,1.03f)-w.out*.24f,p(.36f,1.03f)+w.out*.24f,.021f,rail);
        w.box(m.fabric,-.22f,.88f,z+.17f,.12f,.034f,.077f,rail);
        tube(m.hardware,crank,crank+w.out*.048f,.102f,silver,12);
    }
}

void subway(CityBatches& m,const Wall& w) {
    // A closed stair enclosure with a louvred security gate. The street
    // surface underneath stays intact and there is no underground level.
    w.box(m.masonry,0,.105f,0,1.32f,.105f,2.1f,granite);
    w.box(m.fabric,0,.216f,0,1.2f,.009f,2.f,Vec3(.009f));
    for (int s : {-1,1}) {
        const float x=s*1.23f;
        for (int i=0;i<27;++i)
            w.box(m.hardware,x,.70f,-1.95f+i*.15f,.016f,.49f,.018f,darkGreen);
        w.box(m.hardware,x,1.18f,0,.052f,.053f,2.f,darkGreen);
        w.box(m.hardware,x,.41f,0,.042f,.038f,2.f,darkGreen);
        for (int j : {-1,1}) {
            const Vec3 p=w.at(x,0,j*2.f);
            tube(m.hardware,p,p+up*(j==1?2.92f:1.29f),.079f,darkGreen);
            tube(m.hardware,p,p+up*.39f,.105f,darkGreen);
            if (j==1) {
                tube(m.hardware,p+up*2.85f,p+up*2.94f,.15f,darkGreen);
                tube(m.lenses,p+up*2.94f,p+up*3.055f,.156f,cream,12);
                tube(m.lenses,p+up*3.055f,p+up*3.20f,.148f,Vec3(.025f,.53f,.18f),12);
                tube(m.lenses,p+up*3.2f,p+up*3.24f,.098f,Vec3(.025f,.53f,.18f),12);
            }
        }
        w.box(m.hardware,0,1.18f,2.f*s,1.22f,.047f,.047f,darkGreen);
        for (int i=-7;i<=7;++i)
            w.box(m.hardware,i*.15f,.70f,2.f*s,.019f,.49f,.017f,darkGreen);
    }
    for (int i=0;i<18;++i)
        w.box(m.hardware,0,.234f+i*.025f,-1.91f+i*.219f,1.19f,.027f,.083f,rail);
    w.box(m.hardware,0,2.52f,2,1.24f,.208f,.044f,rail);
    signPanel(m.directions,w.at(0,2.52f,2.052f),w.out,2.33f,.35f,6,8);
    signPanel(m.directions,w.at(0,2.52f,1.948f),-w.out,2.33f,.35f,7,8);
    for (int s : {-1,1}) {
        w.box(m.hardware,s*1.24f,.875f,0,.036f,.231f,1.82f,rail);
        signPanel(m.directions,w.at(s*1.282f,.875f,0),w.right*float(s),3.55f,.42f,7,8);
    }
}

void flowers(CityBatches& m,const Wall& w,bool bed,int variant) {
    const float width=bed?.78f:1.12f, depth=bed?.78f:.40f;
    const float h=bed?.57f:.49f;
    w.box(m.masonry,0,h*.5f,0,width,h*.5f,depth,bed?granite:limestone);
    w.box(m.fabric,0,h,0,width-.064f,.01f,depth-.064f,Vec3(.07f,.034f,.016f));
    for (int s : {-1,1}) {
        w.box(m.masonry,s*(width-.036f),h,0,.047f,.039f,depth,limestone);
        w.box(m.masonry,0,h,s*(depth-.036f),width,.04f,.047f,limestone);
    }
    const Vec3 blossom[]={Vec3(1,.071f,.29f),brass,cream,Vec3(.59f,.065f,.76f)};
    for (int i=0;i<30;++i) {
        const float a=i*2.4f;
        const float x=bed?.551f*std::sin(a):(i%10-4.5f)*.20f;
        const float z=bed?.551f*std::cos(a):(i/10-1)*.22f;
        const Vec3 p=w.at(x,h,z), bud=p+Vec3(.045f*std::sin(a),.23f+.081f*std::cos(a*7),.048f*std::cos(a));
        const Vec3 green(.071f,.31f+.08f*std::sin(a),.032f);
        tube(m.fabric,p,bud,.014f,green,3);
        for (int j : {-1,1}) {
            const Vec3 dir(.14f*std::cos(a)*j,.13f,.16f*std::sin(a)*j);
            const Vec3 side=normalize(cross(dir,up))*.055f;
            const Vec3 mid=p+up*.098f;
            quad(m.fabric,p,mid+side,mid+dir,mid-side,green);
            quad(m.fabric,p,mid-side,mid+dir,mid+side,green);
        }
        const Vec3 tint=blossom[(i%3?variant:i)%4];
        for (int j=0;j<5;++j) {
            float t=a+j*TWO_PI/5;
            Vec3 dir(std::sin(t),0,std::cos(t)), side=cross(up,dir)*.031f;
            Vec3 end=bud+dir*.066f+up*(.04f+.021f*std::cos(t));
            quad(m.fabric,bud+side*.22f,bud-side*.22f,end-side,end+side,tint);
            quad(m.fabric,bud-side*.22f,bud+side*.22f,end+side,end-side,tint);
        }
        tube(m.fabric,bud,bud+up*.039f,.024f,brass,5);
    }
}

void waterTower(CityBatches& m,const Wall& w) {
    for (int s : {-1,1}) {
        for (int t : {-1,1}) {
            const float x=s*1.28f, z=t*1.28f;
            w.box(m.hardware,x,1.55f,z,.09f,1.55f,.09f,rail);
            tube(m.hardware,w.at(x,0,z),w.at(-x,2.94f,z),.046f,rail,5);
            tube(m.hardware,w.at(x,0,z),w.at(x,2.94f,-z),.046f,rail,5);
        }
    }
    w.box(m.hardware,0,2.93f,0,1.8f,.11f,1.8f,rail);
    tube(m.timber,w.at(0,3,0),w.at(0,7,0),1.85f,Vec3(.246f,.14f,.064f),24);
    for (int i=0;i<7;++i)
        tube(m.hardware,w.at(0,3.18f+i*.593f,0),w.at(0,3.24f+i*.593f,0),1.881f,rail,24);
    for (int i=0;i<24;++i) {
        auto roof=[&](int k,float r,float h) {
            float a=TWO_PI*k/24; return w.at(r*std::sin(a),h,r*std::cos(a));
        };
        quad(m.hardware,roof(i,2.05f,7),roof(i+1,2.05f,7),roof(i+1,.024f,8.1f),roof(i,.024f,8.1f),silver);
    }
    for (int s : {-1,1}) w.box(m.hardware,.255f*s,3.66f,1.925f,.028f,3.66f,.032f,rail);
    for (int i=0;i<22;++i) w.box(m.hardware,0,.32f*(i+1),1.93f,.25f,.021f,.031f,rail);
}

void streetFurniture(CityBatches& m,const CityFixture& f) {
    const Wall w{f.base,cross(up,f.out),f.out};
    auto& metal=m.hardware;
    auto post=[&](float bottom,float top,float r,Vec3 color) {
        tube(metal,w.at(0,bottom,0),w.at(0,top,0),r,color,12);
    };
    using K=FixtureKind;
    switch (f.kind) {
    case K::Cart: foodCart(m,w,f.variant); break;
    case K::Cafe: cafe(m,w,f.variant); break;
    case K::Newsstand: newsstand(m,w); break;
    case K::Subway: subway(m,w); break;
    case K::BikeRack: bikeRack(m,w); break;
    case K::TreeBed: case K::Flowers: flowers(m,w,f.kind==K::TreeBed,f.variant); break;
    case K::WaterTower: waterTower(m,w); break;
    case K::Bench: {
        const Vec3 oak(.355f,.139f,.045f);
        for (int j=0;j<5;++j)
            w.box(m.timber,0,.447f,-.205f+j*.115f,1.27f,.029f,.052f,oak*(1-.035f*j));
        for (int j=0;j<3;++j)
            w.box(m.timber,0,.56f+j*.125f,-.234f-j*.024f,1.27f,.053f,.029f,oak);
        for (int s : {-1,1}) {
            float x=s*.99f;
            for (int t : {-1,1}) w.box(metal,x,.22f,.197f*t,.053f,.22f,.046f,rail);
            w.box(metal,x,.397f,0,.059f,.034f,.315f,rail);
            tube(metal,w.at(x,.3f,-.23f),w.at(x,.864f,-.33f),.035f,rail);
            tube(metal,w.at(x,.397f,.225f),w.at(x,.654f,.225f),.027f,rail);
            tube(metal,w.at(x,.654f,.225f),w.at(x,.654f,-.26f),.028f,rail);
        }
        break;
    }
    case K::Bollard:
        post(0,.875f,.102f,silver); post(0,.096f,.126f,rail);
        post(.635f,.74f,.106f,brass); post(.785f,.807f,.107f,rail);
        post(.87f,.894f,.089f,silver);
        break;
    case K::Hydrant:
        post(0,.101f,.175f,rail); post(.08f,.759f,.126f,safetyRed);
        post(.62f,.689f,.163f,rail); post(.692f,.765f,.148f,safetyRed);
        post(.756f,.81f,.106f,safetyRed); post(.81f,.864f,.048f,silver);
        for (Vec3 d : {w.out,w.right,-w.right}) {
            Vec3 p=w.at(0,.455f,0);
            tube(metal,p,p+d*.211f,.082f,safetyRed);
            tube(metal,p+d*.176f,p+d*.221f,.103f,rail);
            tube(metal,p+d*.218f,p+d*.249f,.044f,silver,6);
        }
        break;
    case K::Mailbox: {
        Vec3 blue(.022f,.115f,.405f);
        for (int s : {-1,1}) for (int t : {-1,1})
            w.box(metal,s*.261f,.255f,t*.207f,.033f,.25f,.038f,blue);
        w.box(metal,0,.642f,0,.314f,.286f,.266f,blue);
        tube(metal,w.at(-.315f,.92f,0),w.at(.315f,.92f,0),.264f,blue,16);
        w.box(metal,0,.95f,.274f,.249f,.043f,.014f,Vec3(.008f));
        w.box(metal,0,1.003f,.305f,.259f,.014f,.063f,silver);
        w.box(m.fabric,0,.701f,.27f,.162f,.082f,.009f,cream);
        w.box(m.fabric,0,.584f,.27f,.162f,.016f,.009f,safetyRed);
        break;
    }
    case K::Bin:
        post(.015f,.85f,.263f,Vec3(.012f)); post(0,.11f,.291f,darkGreen);
        for (int j=0;j<14;++j) {
            const float a=TWO_PI*j/14;
            Vec3 p=w.at(.27f*std::sin(a),0,.27f*std::cos(a));
            tube(metal,p,p+up*.84f,.018f,darkGreen,4);
        }
        post(.79f,.89f,.305f,darkGreen); post(.89f,.954f,.26f,darkGreen);
        post(.954f,.96f,.192f,Vec3(.006f));
        break;
    case K::Signpost:
        post(0,3.48f,.051f,rail); post(0,.21f,.093f,rail);
        for (int i=0;i<2;++i) {
            const Vec3 normal=i?w.right:w.out;
            const Wall sign{w.at(0,3.205f-.366f*i,0),cross(up,normal),normal};
            sign.box(metal,0,0,0,1.15f,.162f,.036f,darkGreen);
            for (int side : {-1,1})
                signPanel(m.directions,sign.at(0,0,.047f*side),normal*float(side),
                          2.28f,.305f,i?f.variant:(w.out.x?1:0),8);
        }
        break;
    case K::Grate:
        w.box(metal,0,0,0,.492f,.004f,.292f,rail);
        for (int j=-6;j<=6;++j)
            w.box(metal,j*.070f,.006f,0,.014f,.004f,.274f,Vec3(.19f));
        break;
    case K::Manhole:
        post(-.006f,.004f,.436f,rail); post(.004f,.008f,.39f,Vec3(.125f));
        for (int s : {-1,1}) for (int i=-4;i<=4;++i) {
            const float x=.078f*i;
            const float width=std::sqrt(.35f*.35f-x*x);
            w.box(metal,s==1?x:0,.009f,s==1?0:x,s==1?.008f:width,.0015f,s==1?width:.008f,rail);
        }
        break;
    }
}
