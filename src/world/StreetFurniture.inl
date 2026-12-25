// Included in CityRender's private mesh builder. Each prop is authored in
// metres facing +Z, then transformed once into the district's static batches.
void signPanel(SimpleMeshData& mesh, Vec3 p, Vec3 normal, float width, float height,
               int row, int rows) {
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

#include "StreetProfiles.inl"
#include "CornerSurfaces.inl"

void parasol(Batches& m, const Wall& w, float radius, Vec3 tint) {
    tube(m.hardware,w.at(0,.14f,0),w.at(0,2.92f,0),.028f,silver);
    // Slightly bowed ribs and a hem which dips between their tips.
    const int panels=12, folds=5;
    for (int i=0;i<panels;++i) {
        auto at=[&](int j, float t) {
            const float u=float(j)/folds;
            const float a=TWO_PI*(i+u)/panels;
            const float r=lerpf(.033f,radius,t);
            const float sag=std::sin(PI*u)*t;
            const float y=2.83f-.56f*t+.078f*std::sin(PI*t)-.032f*sag;
            return w.at(std::sin(a)*r,y,std::cos(a)*r);
        };
        const Vec3 col=(i&1) ? cream : tint;
        for (int j=0;j<folds;++j) {
            for (int k=0;k<3;++k) {
                const float r0=k/3.f,r1=(k+1)/3.f;
                const Vec3 a=at(j,r1), b=at(j+1,r1), c=at(j+1,r0), d=at(j,r0);
                CornerSkin::panel(m,a,b,c,d,col,j,folds,i&1,20+818*r0,20+818*r1);
                if (!j) tube(m.hardware,a-up*.013f,d-up*.013f,.009f,rail,5);
            }
            const Vec3 a=at(j,1), b=at(j+1,1);
            const Vec3 c=b-up*(.104f+.067f*std::sin(PI*(j+1)/folds));
            const Vec3 d=a-up*(.104f+.067f*std::sin(PI*j/folds));
            CornerSkin::panel(m,d,c,b,a,col,j,folds,i&1,838,1006);
            tube(m.fabric,d,c,.008f,cream,4);
        }
        tube(m.hardware,w.at(0,2.12f,0),at(0,.5f)-up*.014f,.009f,silver,5);
    }
    turned(m.hardware,w.origin,rail,{{2.78f,.069f},{2.853f,.078f},{2.9f,.029f}},12);
}

void cafe(Batches& m,const Wall& w,int variant) {
    const Vec3 tints[]={safetyRed,Vec3(.015f,.32f,.26f),Vec3(.94f,.37f,.025f),Vec3(.03f,.24f,.64f)};
    const Vec3 tint=tints[variant%4];
    parasol(m,w,1.54f,tint);
    tube(m.hardware,w.at(0,0,0),w.at(0,.086f,0),.315f,rail,12);
    tube(m.hardware,w.at(0,.06f,0),w.at(0,.77f,0),.063f,rail);
    tube(m.fabric,w.at(0,.742f,0),w.at(0,.782f,0),.505f,tint,40);
    FixtureSkin::roundTop(m,m.fabric,40,w,.505f,2048);
    turned(m.hardware,w.origin,silver,{{.735f,.494f},{.742f,.51f},{.776f,.51f},{.781f,.505f}},40);
    tube(m.hardware,w.at(0,.782f,0),w.at(0,.797f,0),.063f,silver,16);
    for (int s : {-1,1}) {
        Wall chair{w.at(.87f*s,0,0),w.out*float(s),w.right*float(-s)};
        for (int k : {-1,1}) {
            const float x=k*.195f;
            tube(m.hardware,chair.at(x,0,.22f),chair.at(x,.85f,-.25f),.018f,rail);
            tube(m.hardware,chair.at(x,0,-.22f),chair.at(x,.455f,.20f),.018f,rail);
            const Vec3 pivot=chair.at(x,.293f,.058f);
            tube(m.hardware,pivot,pivot+chair.right*(.027f*k),.026f,silver,8);
            tube(m.hardware,chair.at(-.195f,.105f,k>0?.162f:-.123f),
                            chair.at( .195f,.105f,k>0?.162f:-.123f),.012f,rail,6);
        }
        for (int j=0;j<4;++j)
            chair.box(m.fabric,0,.461f,.112f*j-.17f,.226f,.017f,.05f,tint);
        for (int j=0;j<2;++j)
            chair.box(m.fabric,0,.72f+.11f*j,-.204f-.052f*j,.22f,.046f,.019f,tint);
        const Vec3 p=w.at(.287f*s,.782f,-.12f*s);
        if(m.hasCornerSkin) CornerSkin::coffee(m,w,p);
        else {
            turned(m.fabric,p,cream,{{0,.042f},{.137f,.057f},{.142f,.059f}});
            turned(m.fabric,p,Vec3(.36f,.17f,.058f),{{.034f,.048f},{.095f,.055f}});
            turned(m.fabric,p,rail,{{.133f,.06f},{.145f,.062f},{.151f,.055f},{.158f,.052f}});
            tube(m.fabric,p+up*.151f,p+up*.158f,.052f,rail,16);
        }
        const Vec3 dish=w.at(.198f*s,.782f,.153f*s);
        w.box(m.fabric,.198f*s,.784f,.153f*s,.123f,.002f,.114f,Vec3(.79f,.71f,.57f));
        tube(m.fabric,dish+up*.004f,dish+up*.013f,.086f,cream,18);
        turned(m.fabric,dish,cream,{{.004f,.079f},{.024f,.119f},{.026f,.115f},{.013f,.077f}},18);
        if(m.hasCornerSkin){
            CornerSkin::biscuit(m,w,dish,variant*1.76f+s*1.12f);
            continue;
        }
        tube(m.fabric,dish+up*.013f,dish+up*.033f,.068f,Vec3(.56f,.253f,.066f),12);
        for(int j=0;j<6;++j) {
            const Vec3 chip=dish+w.right*(.033f*std::cos(j*2.4f))+w.out*(.045f*std::sin(j*2.4f));
            tube(m.fabric,chip+up*.033f,chip+up*.037f,.008f,Vec3(.084f,.031f,.011f),5);
        }
    }
}

void foodCart(Batches& m, const Wall& w, int brand) {
    const bool hot=brand==3;
    parasol(m,w,1.65f,hot?brass:darkGreen);
    w.box(m.hardware,0,.655f,0,1.13f,.393f,.51f,silver);
    w.box(m.hardware,0,1.057f,0,1.18f,.042f,.59f,Vec3(.69f));
    w.box(m.hardware,0,.32f,0,1.165f,.045f,.537f,rail);
    w.box(m.fabric,0,.69f,.524f,1.1f,.243f,.026f,hot?brass:darkGreen);
    signPanel(m.signs,w.at(0,.69f,.558f),w.out,2.14f,.39f,brand,6);
    w.box(m.hardware,0,.408f,.537f,1.14f,.019f,.035f,silver);
    w.box(m.hardware,0,.965f,.537f,1.14f,.019f,.035f,silver);
    for (float s : {-1.f,1.f}) {
        Wall end{w.at(1.134f*s,0,0),w.out*(-s),w.right*s};
        end.box(m.hardware,0,.673f,0,.398f,.253f,.009f,rail);
        for(int j=0;j<7;++j)
            end.box(m.hardware,0,.486f+.062f*j,.018f,.373f,.024f,.017f,silver);
        for (float z : {-.454f,.454f})
            tube(m.hardware,w.at(1.137f*s,.348f,z),w.at(1.137f*s,1.04f,z),.029f,rail);
    }
    for (int s : {-1,1}) {
        const Vec3 p=w.at(s*.84f,.217f,0);
        for (int side : {-1,1}) {
            const Vec3 z=w.out*float(side);
            tube(m.fabric,p+z*.39f,p+z*.526f,.214f,Vec3(.018f),14);
            tube(m.hardware,p+z*.523f,p+z*.543f,.121f,silver,12);
            tube(m.hardware,p+z*.543f,p+z*.561f,.058f,rail,10);
            tube(m.hardware,p+z*.561f,p+z*.573f,.024f,silver,6);
        }
        w.box(m.hardware,.94f*s,1.31f,-.39f,.023f,.25f,.023f,rail);
    }
    w.box(m.hardware,0,1.56f,-.29f,1.04f,.029f,.23f,silver);
    w.box(m.hardware,-.425f,1.121f,.243f,.58f,.025f,.224f,rail);
    if (hot) for (int j=0;j<10;++j) {
        const Vec3 r=w.at(-.933f+j*.113f,1.15f,.24f);
        tube(m.hardware,r-w.out*.211f,r+w.out*.211f,.031f,silver,10);
    }
    for (float s : {-1.f,1.f})
        w.box(m.hardware,-.425f+.558f*s,1.177f,.24f,.018f,.049f,.216f,silver);
    w.box(m.hardware,-.425f,1.16f,.462f,.57f,.047f,.014f,silver);
    for (int j=0;j<3;++j) {
        Vec3 p=w.at(-.877f+.148f*j,1.162f,.47f);
        tube(m.hardware,p,p+w.out*.035f,.029f,rail);
        w.box(m.fabric,-.877f+.148f*j,1.173f,.506f,.003f,.012f,.002f,cream);
    }
    for (int i=0;i<9;++i) {
        const Vec3 p=w.at(-.87f+i*.113f,1.095f,.24f);
        if (hot) {
            const Vec3 food=p+up*.104f;
            const Vec3 toasted=Vec3(.57f,.134f,.034f)*(.65f+.12f*(i%4));
            tube(m.fabric,food-w.out*.139f,food+w.out*.139f,.041f,toasted,12);
            for (int s : {-1,1})
                tube(m.fabric,food+w.out*(s*.137f),food+w.out*(s*.153f),.033f,toasted*.93f,10);
            for (int k=-2;k<=2;++k) {
                const Vec3 band=food+w.out*(k*.048f);
                tube(m.fabric,band,band+w.out*.006f,.042f,toasted*.56f,12);
            }
        } else {
            tube(m.fabric,p+up*.051f,p+up*(.19f+.023f*(i%3)),.051f,cream);
        }
    }
    for (int i=0;i<3;++i) {
        const Vec3 p=w.at(.35f+.16f*i,1.099f,.36f);
        turned(m.fabric,p,i==0?safetyRed:i==1?brass:cream,
               {{0,.048f},{.013f,.056f},{.173f,.056f},{.20f,.041f},{.218f,.025f}});
        turned(m.fabric,p,cream,{{.21f,.032f},{.234f,.032f},{.242f,.015f},{.286f,.006f}},10);
    }
    for (int i=0;i<6;++i) {
        const Vec3 p=w.at(-.81f+i*.21f,1.59f,-.26f);
        tube(m.fabric,p,p+up*.205f,.082f,(i&1)?safetyRed:Vec3(.028f,.27f,.62f));
        tube(m.hardware,p+up*.201f,p+up*.218f,.085f,silver);
        tube(m.hardware,p,p+up*.017f,.084f,silver);
        tube(m.fabric,p+up*.082f,p+up*.129f,.083f,cream,12);
    }
}

void newsstand(Batches& m,const Wall& w) {
    w.box(m.hardware,0,1.25f,-.20f,1.5f,1.25f,.58f,darkGreen);
    w.box(m.hardware,0,2.57f,0,1.65f,.08f,1.01f,rail);
    w.box(m.hardware,0,2.637f,0,1.68f,.024f,1.036f,darkGreen);
    w.box(m.hardware,0,.115f,.125f,1.519f,.115f,.748f,rail);
    for(int j=0;j<23;++j) w.box(m.hardware,(j-11)*.123f,.125f,.875f,.042f,.052f,.008f,darkGreen);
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
        tube(m.hardware,w.at(-1.4f,y+.076f,z+.084f),w.at(1.4f,y+.076f,z+.084f),.009f,silver);
        for (int i=0;i<10;++i) {
            const float x=(i-4.5f)*.27f;
            const int k=(i*7+j*3+i/3)%5;
            const float height=.291f+.014f*(k%4);
            const float mid=y+.029f+height*.5f;
            w.box(m.fabric,x,mid,z,.121f,height*.5f,.047f,cream);
            w.box(m.fabric,x,mid,z+.049f,.123f,height*.5f,.004f,covers[k]);
            const int id=(i*5+j*7+(i/3)*2)%CityScreen::posters;
            auto& print=m.covers[id/4];
            const auto first=print.verts.size();
            face(print,w.at(x,mid+.016f,z+.054f),w.right*.115f,up*(height*.5f-.023f),Vec3(1));
            for (int n=0;n<4;++n) {
                auto& v=print.verts[first+n];
                v.uv[0]=.5f*(id%2)+(n==1||n==2?.013f:.487f);
                v.uv[1]=.5f*((id/2)%2)+(n>=2?.013f:.487f);
            }
            w.box(m.fabric,x,y+.055f,z+.056f,.105f,.009f,.002f,cream);
        }
    }
}

void bikeRack(Batches& m,const Wall& w) {
    for (int i=-1;i<=1;++i) {
        const float z=i*.68f;
        for (int s : {-1,1}) {
            tube(m.hardware,w.at(.34f*s,0,z),w.at(.34f*s,.631f,z),.025f,silver);
            tube(m.hardware,w.at(.34f*s,0,z),w.at(.34f*s,.05f,z),.084f,rail);
            for (int j=0;j<5;++j) {
                auto curve=[&](int k){
                    const float a=HALF_PI*k/5;
                    return w.at(s*(.25f+.09f*std::cos(a)),.63f+.09f*std::sin(a),z);
                };
                tube(m.hardware,curve(j),curve(j+1),.025f,silver);
            }
        }
        tube(m.hardware,w.at(-.25f,.72f,z),w.at(.25f,.72f,z),.025f,silver);
        if (i==1) continue;
        const Vec3 frame=i ? brass : Vec3(.016f,.19f,.67f);
        auto p = [&](float x, float y) { return w.at(x,y,z+.17f); };
        Vec3 rear=p(-.614f,.34f),front=p(.614f,.34f);
        for (Vec3 hub : {rear,front}) {
            auto rim=[&](int j,float r){
                const float angle=TWO_PI*j/32;
                return hub+(w.right*std::cos(angle)+up*std::sin(angle))*r;
            };
            tube(m.hardware,hub-w.out*.058f,hub+w.out*.058f,.032f,silver,10);
            for (int j=0;j<32;++j) {
                tube(m.fabric,rim(j,.315f),rim(j+1,.315f),.026f,Vec3(.019f),8);
                tube(m.hardware,rim(j,.288f),rim(j+1,.288f),.011f,silver,5);
                const float s=j%2?1.f:-1.f;
                tube(m.hardware,hub+w.out*(s*.04f),rim(j,.288f),.0026f,silver,3);
                if(j>=2 && j<13) tube(m.hardware,rim(j,.366f),rim(j+1,.366f),.018f,frame);
            }
            for(int j : {3,12}) tube(m.hardware,hub,rim(j,.366f),.006f,rail,4);
        }
        const Vec3 crank=p(-.084f,.30f), saddle=p(-.22f,.86f), stem=p(.44f,.79f);
        tube(m.hardware,rear,crank,.02f,frame);
        tube(m.hardware,rear,saddle,.018f,frame);
        tube(m.hardware,crank,saddle,.035f,frame);
        tube(m.hardware,crank,stem,.036f,frame);
        tube(m.hardware,saddle,stem,.025f,frame);
        for (float s : {-1.f,1.f}) {
            tube(m.hardware,front+w.out*(s*.049f),stem,.019f,frame);
            const Vec3 handle=p(.36f,1.03f)+w.out*(s*.23f);
            tube(m.fabric,handle-w.out*(s*.095f),handle,.029f,Vec3(.027f));
            tube(m.hardware,handle-w.out*(s*.11f),handle+w.right*.06f-up*.028f,.009f,silver);
            const Vec3 end=crank+w.out*(s*.079f)-up*(s*.159f);
            tube(m.hardware,crank+w.out*(s*.055f),end,.013f,silver,6);
            w.box(m.fabric,-.084f,end.y-w.origin.y,z+.17f+s*.127f,.047f,.014f,.058f,rail);
        }
        tube(m.hardware,stem,p(.362f,1.03f),.026f,frame);
        tube(m.hardware,p(.36f,1.03f)-w.out*.24f,p(.36f,1.03f)+w.out*.24f,.021f,rail);
        tube(m.hardware,saddle,saddle+up*.064f,.024f,silver);
        w.box(m.fabric,-.255f,.931f,z+.17f,.082f,.025f,.078f,Vec3(.109f,.042f,.022f));
        w.box(m.fabric,-.143f,.921f,z+.17f,.057f,.018f,.041f,Vec3(.109f,.042f,.022f));
        tube(m.hardware,crank-w.out*.066f,crank+w.out*.066f,.035f,rail);
        const Vec3 chain=w.out*.061f;
        tube(m.hardware,crank+chain,crank+chain*1.12f,.096f,silver,16);
        tube(m.hardware,rear+chain,rear+chain*1.12f,.046f,rail,12);
        for (float s : {-1.f,1.f})
            tube(m.hardware,rear+chain+up*(s*.046f),crank+chain+up*(s*.096f),.008f,rail,5);
        const Vec3 light=p(.438f,.874f);
        tube(m.hardware,light,light+w.right*.071f,.041f,silver);
        tube(m.lenses,light+w.right*.071f,light+w.right*.078f,.034f,cream);
        w.box(m.lenses,-.264f,.81f,z+.17f,.016f,.026f,.052f,safetyRed);
    }
}

void subway(Batches& m,const Wall& w) {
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
            turned(m.hardware,p,darkGreen,{{.21f,.156f},{.247f,.156f},{.278f,.123f},
                    {.407f,.12f},{.443f,.092f},{.458f,.08f}},12);
            tube(m.hardware,p+up*1.133f,p+up*1.226f,.098f,darkGreen,12);
            if (j==1) {
                turned(m.hardware,p,darkGreen,{{2.745f,.082f},{2.786f,.115f},
                       {2.875f,.099f},{2.913f,.128f},{2.948f,.128f}});
                tube(m.hardware,p+up*2.876f,p+up*2.89f,.113f,brass,16);
                // Opaque enamel seam between the opal bowl and the green glass.
                turned(m.lenses,p,cream,{{2.931f,.091f},{2.966f,.137f},
                       {3.01f,.169f},{3.065f,.184f},{3.09f,.185f}},24);
                tube(m.hardware,p+up*3.087f,p+up*3.10f,.188f,darkGreen,24);
                turned(m.lenses,p,Vec3(.017f,.51f,.14f),{{3.10f,.185f},{3.153f,.176f},
                       {3.208f,.146f},{3.249f,.101f},{3.274f,.045f},{3.28f,.001f}},24);
            }
        }
        w.box(m.hardware,0,1.18f,2.f*s,1.22f,.047f,.047f,darkGreen);
        for (int i=-7;i<=7;++i)
            w.box(m.hardware,i*.15f,.70f,2.f*s,.019f,.49f,.017f,darkGreen);
    }
    // Split security gate with a centre latch and raised diagonal braces.
    for (float s : {-1.f,1.f}) {
        w.box(m.hardware,.043f*s,.702f,2.024f,.033f,.482f,.036f,darkGreen);
        w.box(m.hardware,.61f*s,.319f,2.024f,.596f,.044f,.036f,darkGreen);
        tube(m.hardware,w.at(1.17f*s,.34f,2.029f),w.at(.071f*s,1.141f,2.029f),.018f,darkGreen,6);
        for (float y : {.44f,1.04f}) {
            const Vec3 p=w.at(1.151f*s,y,2.046f);
            tube(m.hardware,p-up*.065f,p+up*.065f,.032f,rail,10);
            w.box(m.hardware,s*1.098f,y,2.042f,.078f,.025f,.016f,rail);
        }
    }
    w.box(m.hardware,0,.823f,2.076f,.144f,.044f,.018f,rail);
    w.box(m.hardware,0,.763f,2.104f,.04f,.048f,.027f,brass);
    for (int i=0;i<18;++i)
        w.box(m.hardware,0,.234f+i*.025f,-1.91f+i*.219f,1.19f,.027f,.083f,rail);
    w.box(m.hardware,0,2.52f,2,1.24f,.208f,.044f,rail);
    for(float y : {2.326f,2.715f})
        w.box(m.hardware,0,y,2,1.24f,.019f,.069f,darkGreen);
    signPanel(m.directions,w.at(0,2.52f,2.052f),w.out,2.33f,.35f,6,8);
    signPanel(m.directions,w.at(0,2.52f,1.948f),-w.out,2.33f,.35f,7,8);
    for (int s : {-1,1}) {
        w.box(m.hardware,s*1.24f,.875f,0,.036f,.231f,1.82f,rail);
        signPanel(m.directions,w.at(s*1.282f,.875f,0),w.right*float(s),3.55f,.42f,7,8);
    }
}

void planter(Batches& m,const Wall& w,bool bed) {
    const float width=bed?.78f:1.12f, depth=bed?.78f:.40f;
    const float h=bed?.57f:.49f;
    w.box(m.masonry,0,.043f,0,width-.04f,.043f,depth-.04f,granite*.61f);
    w.box(m.masonry,0,(h+.053f)*.5f,0,width,(h-.119f)*.5f,depth,bed?granite:limestone);
    // A recessed stone foot and a band of individual oiled cedar battens.
    for (Vec3 n : {w.out,-w.out,w.right,-w.right}) {
        const bool front=std::fabs(dot(n,w.out))>.5f;
        const float run=front?width:depth;
        Wall rim{w.origin+n*(front?depth:width),cross(up,n),n};
        rim.box(m.hardware,0,.098f,0,run,.016f,.016f,rail);
        rim.box(m.hardware,0,h-.058f,0,run,.022f,.014f,rail);
        const int count=int(2*run/.116f);
        const float half=(run-.042f)/count;
        for (int i=0;i<count;++i) {
            const float x=(2*i+1-count)*half;
            const Vec3 wood=Vec3(.27f,.109f,.037f)*(.84f+.055f*((7*i+count)%6));
            rim.box(m.timber,x,h*.5f+.017f,.011f,half-.005f,(h-.20f)*.5f,.015f,wood);
        }
        for (float sign : {-1.f,1.f}) {
            rim.box(m.hardware,(run-.019f)*sign,h*.5f+.02f,.011f,.021f,(h-.122f)*.5f,.019f,rail);
            const Vec3 p=rim.at((run-.019f)*sign,h-.114f,.029f);
            tube(m.hardware,p,p+n*.006f,.011f,silver,6);
        }
    }
    // A recessed soil surface and a continuous chamfered stone coping.
    const float offsets[]={.009f,.009f,-.002f,-.066f,-.077f,-.077f};
    const float heights[]={-.033f,.029f,.04f,.04f,.029f,-.033f};
    auto corner=[&](int j,int i) {
        float x=width+offsets[i], z=depth+offsets[i];
        return w.at((j==0||j==3)?-x:x,h+heights[i],j<2?z:-z);
    };
    for (int j=0;j<4;++j) for (int i=0;i<5;++i) {
        const int k=(j+1)%4;
        quad(m.masonry,corner(j,i),corner(k,i),corner(k,i+1),corner(j,i+1),limestone);
    }
    face(m.fabric,w.at(0,h-.018f,0),w.right*(width-.076f),-w.out*(depth-.076f),
         Vec3(.054f,.028f,.014f));
}

void waterTower(Batches& m,const Wall& w) {
    for (int s : {-1,1}) {
        for (int t : {-1,1}) {
            const float x=s*1.28f, z=t*1.28f;
            w.box(m.hardware,x,1.55f,z,.09f,1.55f,.09f,rail);
            tube(m.hardware,w.at(x,0,z),w.at(-x,2.94f,z),.046f,rail,5);
            tube(m.hardware,w.at(x,0,z),w.at(x,2.94f,-z),.046f,rail,5);
        }
    }
    w.box(m.hardware,0,2.93f,0,1.8f,.11f,1.8f,rail);
    // The dark inner shell is visible in the gaps. One full-height grain
    // pattern per stave, with the repeat on the opposite side of the tank.
    tube(m.timber,w.at(0,3,0),w.at(0,7,0),1.829f,walnut*.51f,32);
    SimpleMeshData& sides=m.hasCedar ? m.tankStaves : m.timber;
    const unsigned offset=unsigned(int(w.origin.x*16))*17u+unsigned(int(w.origin.z*16))*7u;
    for (int i=0;i<64;++i) {
        auto point=[&](float j,float h){
            float a=TWO_PI*j/64;
            return w.at(1.85f*std::sin(a),h,1.85f*std::cos(a));
        };
        const size_t first=sides.verts.size();
        quad(sides,point(i+.02f,3),point(i+.98f,3),point(i+.98f,7),point(i+.02f,7),
             Vec3(.315f,.179f,.084f)*(.66f+.059f*((i*17+i*i*5)%11)));
        // Each 96 px chart has a 4 px guard band on either side. The seven
        // bands in the material line up with the hoops below in world metres.
        const unsigned chart=(i+offset)%32;
        for (int j=0;j<4;++j) {
            auto& v=sides.verts[first+j];
            const bool right=j==1 || j==2;
            if (m.hasCedar) {
                v.uv[0]=(chart*96+(right?91.5f:4.5f))/3072.f;
                v.uv[1]=(j>=2?2043.5f:4.5f)/2048.f;
            } else {
                // Preserve the original tiled wood in classic mode.
                v.uv[0]=i*.189f+(right?.182f:0);
                v.uv[1]=(j>=2?4.f:0.f)+.37f*(i%5);
            }
        }
    }
    for (int i=0;i<7;++i)
        tube(m.hardware,w.at(0,3.18f+i*.593f,0),w.at(0,3.24f+i*.593f,0),1.881f,rail,24);
    for (int i=0;i<24;++i) {
        auto roof=[&](int k,float r,float h) {
            float a=TWO_PI*k/24; return w.at(r*std::sin(a),h,r*std::cos(a));
        };
        quad(m.hardware,roof(i,2.05f,7),roof(i+1,2.05f,7),roof(i+1,.024f,8.1f),roof(i,.024f,8.1f),silver);
        tube(m.details(w.origin),roof(i,2.06f,7.014f),roof(i,.073f,8.081f),.023f,rail,5);
    }
    tube(m.hardware,w.at(0,8,0),w.at(0,8.14f,0),.159f,rail,12);
    auto& d=m.details(w.origin);
    // Maintenance platform faces the ladder. Leave its opening unobstructed.
    for(float side : {-1.f,1.f}) {
        for(int i=0;i<8;++i)
            w.box(d,side*1.151f,2.969f,1.88f+i*.097f,.804f,.047f,.039f,rail);
        for(float x : {.359f,1.13f,1.927f}) {
            w.box(d,side*x,3.489f,2.57f,.023f,.537f,.023f,rail);
            w.slope(d,side*x,2.172f,1.32f,2.94f,2.561f,.041f,.042f,rail);
        }
        for(float h : {3.454f,3.989f}) {
            w.box(d,side*1.15f,h,2.57f,.806f,.021f,.023f,rail);
            w.box(d,side*1.927f,h,2.17f,.021f,.021f,.42f,rail);
        }
    }
    bentRail(d,w,.63f,.105f,Vec3(.171f,.234f,.191f),
             {w.at(0,.04f,2.21f),w.at(0,1.31f,2.21f),w.at(0,1.48f,2.15f),
              w.at(0,1.56f,2.01f),w.at(0,1.56f,.523f),w.at(0,1.72f,.32f),w.at(0,3,.32f)});
    for(float y : {.506f,.782f}) tube(d,w.at(.63f,y,2.21f),w.at(.63f,y+.078f,2.21f),.165f,rail);
    for (int s : {-1,1}) w.box(m.hardware,.255f*s,3.66f,1.925f,.028f,3.66f,.032f,rail);
    for (int i=0;i<22;++i) w.box(m.hardware,0,.32f*(i+1),1.93f,.25f,.021f,.031f,rail);
}

void streetFurniture(Batches& m,const CityFixture& f) {
    // Keep the fitted outer rim above the lane paint at road level.
    const float lift=m.hasFixtureSkin && f.kind==FixtureKind::Manhole ? .006f : 0.f;
    const Wall w{f.base+up*lift,cross(up,f.out),f.out};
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
    case K::TreeBed: case K::Flowers: planter(m,w,f.kind==K::TreeBed); break;
    case K::WaterTower: waterTower(m,w); break;
    case K::Bench: parkBench(m,w); break;
    case K::Bollard: {
        // Brushed steel with a recessed reflective sleeve and a spun cap.
        turned(metal,w.origin,silver,{{.054f,.105f},{.078f,.101f},{.591f,.101f},
            {.605f,.098f},{.773f,.098f},{.787f,.101f},{.846f,.101f},
            {.865f,.097f},{.882f,.078f},{.891f,.042f},{.894f,.001f}},20);
        post(0,.048f,.133f,rail);
        post(.046f,.067f,.113f,silver*.56f);
        // Match the shaft's twenty sides so it cannot cut through a thin band.
        for (float y : {.116f,.612f,.758f,.808f})
            turned(metal,w.origin,rail,{{y,.103f},{y+.009f,.103f}},20);
        for (float y : {.629f,.715f})
            turned(m.fabric,w.origin,brass,{{y,.1f},{y+.035f,.1f}},20);
        turned(m.lenses,w.origin,cream*.44f,{{.67f,.1f},{.709f,.1f}},20);
        for (int j=0;j<4;++j) {
            const Vec3 bolt=w.at(.083f*(j&1?1:-1),.048f,.083f*(j&2?1:-1));
            tube(metal,bolt,bolt+up*.011f,.011f,silver,6);
        }
        break;
    }
    case K::Hydrant: {
        const Vec3 enamel(.61f,.034f,.013f), cap(.055f,.073f,.08f);
        FixtureSkin::barrel(m,w,enamel,{{0,.141f},{.072f,.149f},{.128f,.127f},
            {.36f,.127f},{.39f,.136f},{.533f,.136f},{.595f,.128f},{.629f,.149f}});
        post(.044f,.089f,.175f,cap);
        post(.618f,.665f,.165f,cap);
        FixtureSkin::barrel(m,w,enamel,{{.665f,.152f},{.696f,.149f},{.731f,.136f},
            {.766f,.108f},{.788f,.075f},{.799f,.022f}});
        auto castTube=[&](Vec3 a,Vec3 b,float radius,Vec3 c,int sides,float band){
            auto& mesh=m.hasFixtureSkin?m.fixtureSkin:metal;
            const size_t start=mesh.verts.size();
            tube(mesh,a,b,radius,c,sides);
            if(m.hasFixtureSkin)FixtureSkin::casting(mesh,start,sides,band);
        };
        post(.788f,.811f,.058f,cap);
        tube(metal,w.at(0,.81f,0),w.at(0,.863f,0),.038f,silver,5);
        for (int i=0;i<9;++i) {
            const float a=TWO_PI*i/9;
            const Vec3 r=w.right*std::sin(a)+w.out*std::cos(a);
            const Vec3 fluting=w.origin+r*.127f;
            castTube(fluting+up*.129f,fluting+up*.334f,.009f,enamel*.89f,5,1914);
            for (float y : {.089f,.665f}) {
                const Vec3 bolt=w.origin+r*.155f+up*y;
                tube(metal,bolt,bolt+up*.019f,.016f,silver*.59f,6);
            }
        }
        for (Vec3 d : {w.out,w.right,-w.right}) {
            const Vec3 p=w.at(0,.455f,0);
            const float r=dot(d,w.out)>.5f?.109f:.084f;
            castTube(p,p+d*.185f,r,enamel,14,1532);
            castTube(p+d*.157f,p+d*.183f,r*1.17f,enamel,16,1238);
            tube(metal,p+d*.183f,p+d*.225f,r*1.08f,cap,16);
            FixtureSkin::roundTop(m,metal,16,Wall{p+d*.225f,cross(up,d),d},r*1.08f,1024,true);
            tube(metal,p+d*.225f,p+d*.249f,.039f,silver,6);
            const Vec3 side=cross(up,d);
            for(int i=0;i<10;++i) {
                const float a=TWO_PI*i/10;
                const Vec3 lug=p+(up*std::sin(a)+side*std::cos(a))*(r*1.06f);
                tube(metal,lug+d*.186f,lug+d*.221f,.009f,cap*1.6f,5);
            }
        }
        // A retaining chain hangs between each side cap and the front port.
        for(float s : {-1.f,1.f}) {
            auto link=[&](int i) {
                const float t=i/16.f;
                return w.at(s*(.207f-.142f*t),.375f-.58f*t*(1-t),.04f+.167f*t);
            };
            for (int i=0;i<16;++i)
                tube(metal,link(i),link(i+1),i%2?.005f:.008f,i%2?rail:silver*.48f,5);
        }
        break;
    }
    case K::Mailbox: {
        const Vec3 blue(.023f,.108f,.31f);
        for (float s : {-1.f,1.f}) for (float t : {-1.f,1.f}) {
            w.box(metal,s*.261f,.255f,t*.207f,.033f,.25f,.038f,blue);
            w.box(metal,s*.261f,.016f,t*.207f,.054f,.016f,.057f,rail);
        }
        auto& body=m.hasFixtureSkin?m.fixtureSkin:metal;
        size_t start=body.verts.size();
        w.box(body,0,.637f,0,.314f,.291f,.266f,blue);
        tube(body,w.at(-.315f,.92f,0),w.at(.315f,.92f,0),.264f,blue,32);
        for (float s : {-1.f,1.f}) {
            const Vec3 p=w.at(.298f*s,.92f,0);
            tube(body,p,p+w.right*(s*.021f),.272f,blue*.71f,32);
            w.box(body,.309f*s,.635f,0,.011f,.287f,.273f,blue*.71f);
            const Vec3 h=w.at(.207f*s,1.01f,.249f);
            tube(metal,h,h+w.out*.085f,.014f,silver);
        }
        w.box(metal,0,.943f,.274f,.254f,.059f,.013f,Vec3(.006f));
        w.slope(metal,0,.985f,.312f,1.051f,.198f,.275f,.012f,blue);
        tube(metal,w.at(-.221f,1.01f,.334f),w.at(.221f,1.01f,.334f),.016f,silver);
        w.box(metal,0,.621f,.269f,.263f,.227f,.012f,rail);
        const size_t door=body.verts.size();
        w.box(body,0,.621f,.282f,.251f,.214f,.009f,blue);
        if(m.hasFixtureSkin)FixtureSkin::mailbox(body,start,w,door);
        for (float y : {.487f,.768f})
            tube(metal,w.at(-.247f,y-.043f,.292f),w.at(-.247f,y+.043f,.292f),.015f,silver);
        tube(metal,w.at(.204f,.632f,.29f),w.at(.204f,.632f,.307f),.023f,silver,12);
        w.box(metal,.204f,.631f,.308f,.003f,.011f,.002f,rail);
        if(m.hasFixtureSkin)break;
        // Folded envelope in white enamel above the collection stripe.
        w.box(m.fabric,0,.654f,.294f,.135f,.079f,.004f,cream);
        for(float s : {-1.f,1.f}) {
            tube(m.fabric,w.at(.132f*s,.728f,.298f),w.at(0,.626f,.298f),.006f,blue,6);
            tube(m.fabric,w.at(.132f*s,.58f,.298f),w.at(.044f*s,.657f,.298f),.004f,blue,6);
        }
        w.box(m.fabric,0,.534f,.293f,.168f,.012f,.004f,safetyRed);
        break;
    }
    case K::Bin: {
        const Vec3 liner(.009f,.012f,.011f);
        post(.015f,.758f,.245f,liner);
        if(m.hasCornerSkin) CornerSkin::bin(m,w);
        else turned(metal,w.origin,darkGreen,{{0,.264f},{.018f,.291f},{.088f,.291f},
               {.114f,.266f},{.135f,.266f}},24);
        for (int j=0;j<22;++j) {
            const float a=TWO_PI*j/22;
            const Vec3 n=w.right*std::sin(a)+w.out*std::cos(a);
            const Wall slat{w.origin+n*.265f,cross(up,n),n};
            if(m.hasCornerSkin) CornerSkin::stave(m,slat,j);
            else slat.box(metal,0,.457f,0,.027f,.352f,.014f,darkGreen);
            if (!(j%2)) {
                Vec3 p=slat.at(0,.744f,.013f);
                tube(metal,p,p+n*.006f,.009f,silver,6);
            }
        }
        for (float y : {.149f,.675f}) post(y,y+.028f,.285f,darkGreen);
        // Rolled lip with an actual recess and a visible dark inner wall.
        if(!m.hasCornerSkin) turned(metal,w.origin,darkGreen,{{.77f,.267f},{.789f,.302f},{.822f,.306f},
               {.858f,.296f},{.91f,.264f},{.943f,.219f},{.953f,.182f},
               {.943f,.168f},{.917f,.164f}},28);
        turned(metal,w.origin,liner,{{.918f,.164f},{.783f,.171f},{.754f,.19f}},24);
        post(.789f,.801f,.307f,silver*.63f);
        break;
    }
    case K::Signpost:
        post(0,3.48f,.051f,rail);
        turned(metal,w.origin,rail,{{0,.134f},{.05f,.134f},{.077f,.096f},
                {.36f,.083f},{.395f,.094f},{.425f,.052f}});
        turned(metal,w.origin,darkGreen,{{3.41f,.064f},{3.45f,.096f},{3.473f,.096f},
                {3.53f,.05f},{3.545f,.002f}});
        for (int i=0;i<2;++i) {
            const Vec3 normal=i?w.right:w.out;
            const Wall sign{w.at(0,3.205f-.366f*i,0),cross(up,normal),normal};
            sign.box(metal,0,0,0,1.15f,.162f,.036f,darkGreen);
            for (float s : {-1.f,1.f}) {
                sign.box(metal,0,s*.163f,0,1.157f,.009f,.048f,silver);
                sign.box(metal,1.151f*s,0,0,.008f,.162f,.048f,silver);
                sign.box(metal,0,s*.178f,0,.113f,.013f,.066f,rail);
            }
            for (int side : {-1,1}) {
                signPanel(m.directions,sign.at(0,0,.047f*side),normal*float(side),
                          2.28f,.305f,i?f.variant:(w.out.x?1:0),8);
                for (float x : {-1.11f,1.11f}) {
                    const Vec3 pin=sign.at(x,0,.046f*side);
                    tube(metal,pin,pin+normal*(.009f*side),.012f,silver,6);
                }
            }
        }
        break;
    case K::Grate: {
        const Vec3 casting(.095f,.093f,.079f), wear(.178f,.157f,.129f);
        w.box(m.fabric,0,0,0,.489f,.003f,.291f,Vec3(.005f));
        for (float s : {-1.f,1.f}) {
            CornerSkin::iron(m,w,0,.008f,s*.269f,.492f,.007f,.025f,casting);
            CornerSkin::iron(m,w,s*.467f,.008f,0,.025f,.007f,.244f,casting);
            CornerSkin::iron(m,w,0,.011f,s*.092f,.447f,.004f,.014f,casting);
            for(float t : {-1.f,1.f}) {
                const Vec3 p=w.at(s*.466f,.015f,t*.265f);
                tube(metal,p,p+up*.002f,.017f,rail);
                tube(metal,p+up*.002f,p+up*.005f,.012f,wear,6);
            }
        }
        for (int j=-7;j<=7;++j) {
            const float x=j*.059f;
            CornerSkin::iron(m,w,x,.009f,0,.013f,.006f,.246f,casting);
            CornerSkin::iron(m,w,x,.016f,0,.01f,.001f,.246f,wear*(.79f+.08f*((j+7)%4)));
        }
        // A few fallen leaves caught against the bars.
        for (int j=0;j<5;++j) {
            const float a=2.4f*j+w.origin.z;
            const Vec3 d=w.right*std::sin(a)+w.out*std::cos(a), t=cross(up,d);
            Vec3 p=w.at(-.32f+.137f*j,.02f,-.16f+.044f*std::cos(a));
            if(m.hasCornerSkin){
                CornerSkin::leaf(m,p,d,j%3,.993f+.19f*std::sin(a*2.7f));
                continue;
            }
            const Vec3 tint=lerp(Vec3(.11f,.047f,.019f),Vec3(.42f,.235f,.037f),.5f+.46f*std::sin(a));
            const Vec3 mid=p+up*.006f;
            for (float s : {-1.f,1.f})
                quad(m.fabric,mid-d*(s*.05f),mid+d*(s*.048f),
                     p+d*(s*.009f)+t*(s*.021f),p-d*(s*.018f)+t*(s*.025f),tint);
        }
        break;
    }
    case K::Manhole: {
        const Vec3 iron(.095f,.091f,.079f), steel(.194f,.184f,.155f);
        tube(metal,w.at(0,-.006f,0),w.at(0,.005f,0),.439f,rail,48);
        turned(metal,w.origin,iron,{{.003f,.439f},{.011f,.429f},{.011f,.391f},{.004f,.386f}},48);
        tube(metal,w.at(0,.005f,0),w.at(0,.01f,0),.38f,iron,48);
        FixtureSkin::roundTop(m,metal,48,w,.38f,1024);
        turned(metal,w.origin,steel,{{.01f,.379f},{.014f,.369f},{.014f,.359f},{.01f,.351f}},48);
        // The bespoke casting has its own lettering, lifting holes and tread.
        // Retain the former relief in classic mode.
        for(int i=0;!m.hasFixtureSkin && i<4;++i) {
            const int count=14+6*i;
            const float r=.142f+i*.058f;
            for(int j=0;j<count;++j) {
                const float a=TWO_PI*(j+(i%2)*.5f)/count;
                const Vec3 n=w.right*std::sin(a)+w.out*std::cos(a);
                const Vec3 p=w.origin+n*r;
                if(i==3 && (j==0 || j==count/2)) {
                    tube(m.fabric,p+up*.01f,p+up*.011f,.023f,Vec3(.004f),10);
                    continue;
                }
                const Wall rib{p,cross(up,n),n};
                rib.box(metal,0,.012f,0,.017f,.002f,.019f,steel*.75f);
                rib.box(metal,0,.015f,0,.014f,.001f,.016f,steel);
            }
        }
        if(!m.hasFixtureSkin){
            tube(metal,w.at(0,.01f,0),w.at(0,.013f,0),.102f,rail,24);
            turned(metal,w.origin,steel,{{.01f,.109f},{.016f,.104f},{.016f,.096f},{.013f,.092f}},32);
        }
        for(int i=0;i<8;++i) {
            const float a=TWO_PI*i/8;
            const Vec3 p=w.at(.408f*std::sin(a),.011f,.408f*std::cos(a));
            tube(metal,p,p+up*.003f,.011f,steel,6);
        }
        break;
    }
    }
}
