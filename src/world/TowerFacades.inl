// Included in CityRender.cpp. Local X runs along the street and Z points
// outwards. Each corner belongs to the preceding straight wall.

struct Perimeter {
    Vec3 center;
    float hx, hz, radius;
    int segments;

    template<class F> void visit(F segment) const {
        for (Vec3 n : {Vec3(0,0,1),Vec3(1,0,0),Vec3(0,0,-1),Vec3(-1,0,0)}) {
            Vec3 x=cross(up,n);
            float w=(n.x ? hz : hx)-radius, d=n.x ? hx : hz;
            const Vec3 mid=center+n*d, pivot=mid+x*w-n*radius;
            segment(mid-x*w,mid+x*w,n,n,false);
            Vec3 last=n;
            for (int i=1;i<=segments;++i) {
                float a=.5f*PI*float(i)/segments;
                Vec3 next=i==segments ? x : n*std::cos(a)+x*std::sin(a);
                segment(pivot+last*radius,pivot+next*radius,last,next,true);
                last=next;
            }
        }
    }

    // Extrude around both flat and curved sections, with a roof or ledge.
    void course(SimpleMeshData& mesh, float low,float high,float projection,
                Vec3 tint,bool roof=false) const {
        visit([&](Vec3 a,Vec3 b,Vec3 n,Vec3 q,bool bend) {
            Vec3 p=a+n*projection, r=b+q*projection;
            Vec3 l=p+up*low, h=r+up*low, t=p+up*high, u=r+up*high;
            quad(mesh,l,h,u,t,tint);
            if (bend && segments>2) {
                auto* v=&mesh.verts[mesh.verts.size()-4];
                v[0].nrm=v[3].nrm=n;
                v[1].nrm=v[2].nrm=q;
            }
            if (projection>0) {
                quad(mesh,a+up*low,b+up*low,h,l,tint*.64f);
                if (!roof) quad(mesh,t,u,b+up*high,a+up*high,tint);
            }
            if (roof) {
                const auto start=uint32_t(mesh.verts.size());
                for (Vec3 point : {t,u,center+up*high}) {
                    SimpleVertex v{};
                    v.pos=point; v.nrm=up; v.col=tint*.72f;
                    v.uv[0]=point.x; v.uv[1]=-point.z;
                    v.tan[0]=v.tan[3]=127;
                    mesh.verts.push_back(v);
                }
                mesh.idx.insert(mesh.idx.end(),{start,start+1,start+2});
            }
        });
    }
};

// The two bevels turn a narrow highlight along the edge of a pier. The
// back is buried in the wall, so it needs no triangles.
void pier(SimpleMeshData& m,const Wall& wall,float x,float bottom,float top,
          float w,float d,Vec3 color) {
    const float bevel=std::min(w*.42f,d*.48f);
    const float xs[]={-w,-w,-w+bevel,w-bevel,w,w};
    const float zs[]={0,d-bevel,d,d,d-bevel,0};
    for (int j=0;j<5;++j) {
        Vec3 a=wall.at(x+xs[j],bottom,zs[j]), b=wall.at(x+xs[j+1],bottom,zs[j+1]);
        quad(m,a,b,b+up*(top-bottom),a+up*(top-bottom),color);
    }
    face(m,wall.at(x,top,d*.45f),wall.right*w,-wall.out*(d*.45f),color);
}

void fanlight(Batches& m,const Wall& wall,float x,float base,float w,Vec3 stone) {
    // Shallow voussoirs with a dark glazed transom below.
    auto arc=[&](int k,float r,float z) {
        float angle=PI*(float(k)/10-.5f);
        return wall.at(x+r*std::sin(angle),base+.52f*r*std::cos(angle),z);
    };
    for (int k=0;k<10;++k) {
        Vec3 a=arc(k,w,.146f),b=arc(k+1,w,.146f);
        quad(m.masonry,a,b,arc(k+1,w+.18f,.146f),arc(k,w+.18f,.146f),stone*(k%2?.92f:1.f));
        quad(m.masonry,b,a,arc(k,w,.038f),arc(k+1,w,.038f),stone*.65f);
        const Vec3 p=wall.at(x,base-.01f,.039f);
        const Vec3 u=arc(k,w,.039f),v=arc(k+1,w,.039f);
        const uint32_t start=uint32_t(m.fabric.verts.size());
        for (Vec3 pt : {p,v,u}) {
            SimpleVertex vert{};
            vert.pos=pt; vert.nrm=wall.out; vert.col=Vec3(.033f,.060f,.071f);
            vert.tan[0]=int8_t(127*wall.right.x); vert.tan[2]=int8_t(127*wall.right.z);
            vert.tan[3]=127;
            m.fabric.verts.push_back(vert);
        }
        m.fabric.idx.insert(m.fabric.idx.end(),{start,start+1,start+2});
        if (k>0 && k%2==0) tube(m.iron,p+wall.out*.02f,u+wall.out*.02f,.018f,rail,4);
    }
}

void fireStairs(Batches& m,const Wall& wall,float pitch,int levels) {
    const Vec3 steel(.067f,.063f,.058f);
    auto& detail=m.details(wall.origin);
    for (int i=0;i<levels;++i) {
        const float y=TowerPlan::lobby+pitch*(i+.14f), s=(i%2 ? -1.f : 1.f);
        // Open metal deck, fascia and knee braces. Daylight reaches the shop below.
        for(float z : {.115f,1.223f})
            wall.box(m.hardware,0,y,z,2.09f,.07f,.062f,steel);
        for(int j=-16;j<=16;++j)
            wall.box(detail,j*.127f,y+.019f,.64f,.042f,.034f,.546f,steel);
        wall.box(m.iron,0,y+.96f,1.24f,2.09f,.034f,.034f,steel);
        for (int k=-9;k<=9;++k)
            wall.box(m.iron,k*.225f,y+.49f,1.24f,.016f,.46f,.016f,steel);
        for (int sign : {-1,1}) {
            wall.box(m.iron,sign*2.04f,y+.96f,.65f,.034f,.034f,.60f,steel);
            wall.slope(m.hardware,sign*1.64f,y-.77f,0,y-.05f,1.09f,.044f,.038f,steel);
            for (int j=0;j<4;++j)
                wall.box(detail,sign*2.04f,y+.472f,.25f+.243f*j,.015f,.458f,.015f,steel);
            wall.box(detail,sign*1.64f,y-.73f,.034f,.106f,.149f,.051f,steel);
            for(float h : {.25f,.79f})
                tube(detail,wall.at(sign*2.f,y+h,1.26f),wall.at(sign*2.f,y+h,1.30f),.027f,silver,6);
        }
        if(i==0) {
            // Sliding ladder parked above the entrance, with curved grab rails.
            for(float x : {1.31f,1.92f})
                bentRail(detail,wall,x,.034f,steel,
                    {wall.at(0,y-1.46f,1.44f),wall.at(0,y+.99f,1.44f),
                     wall.at(0,y+1.09f,1.39f),wall.at(0,y+1.13f,1.26f),
                     wall.at(0,y+1.03f,1.14f),wall.at(0,y+.83f,1.14f)});
            for(int j=0;j<9;++j)
                tube(detail,wall.at(1.31f,y-1.409f+.278f*j,1.44f),
                            wall.at(1.92f,y-1.409f+.278f*j,1.44f),.021f,steel,6);
        }
        if (i+1==levels) continue;
        Vec3 run=wall.right*(s*2.18f)+up*pitch;
        for (float z : {.29f,.94f}) {
            Vec3 a=wall.at(-s*1.09f,y,z);
            tube(m.iron,a,a+run,.052f,steel,4);
            tube(m.iron,a+up*.78f,a+up*.78f+run,.027f,steel,4);
        }
        for (int k=1;k<14;++k) {
            float t=k/14.f;
            wall.box(m.iron,s*(t-.5f)*2.18f,y+t*pitch,.62f,.096f,.028f,.338f,steel);
            if (k%2) wall.box(detail,s*(t-.5f)*2.18f,y+t*pitch+.39f,.94f,.015f,.39f,.015f,steel);
        }
    }
}

#include "WindowBoxes.inl"

// Deep jambs, cast stone and small mechanical equipment on loft windows.
void loftBay(Batches& m,const Wall& w,float x,float y,float width,float height,
             bool arch,int seed,Vec3 stone) {
    auto& d=m.details(w.origin);
    const Vec3 frame(.042f,.074f,.067f);
    for(float s : {-1.f,1.f}) {
        w.box(d,x+s*(width+.028f),y,.065f,.041f,height,.069f,frame);
        face(d,w.at(x+s*(width+.086f),y,.031f),w.right*.021f,up*height,stone*.64f);
    }
    for(float k : {-.38f,.70f})
        face(d,w.at(x,y+k*height,.082f),w.right*width,up*.014f,frame);
    w.box(d,x,y-height+.024f,.089f,width,.023f,.039f,frame);
    if (arch) {
        // Projecting keystone with tapered sides.
        const float top=y+height+width*.52f;
        quad(d,w.at(x-.079f,top-.033f,.19f),w.at(x+.079f,top-.033f,.19f),
               w.at(x+.139f,top+.166f,.19f),w.at(x-.139f,top+.166f,.19f),stone*1.17f);
        for (float s : {-1.f,1.f})
            w.box(d,x+s*width,y+height,.112f,.13f,.053f,.087f,stone*.94f);
    }
    if (seed%7==0 && width>.57f) {
        const float h=y-height+.20f;
        const Vec3 casing(.405f,.392f,.343f);
        w.box(d,x,h,.266f,.404f,.185f,.198f,casing);
        w.box(d,x,h,.465f,.364f,.153f,.012f,rail);
        for(int j=-3;j<=3;++j)
            face(d,w.at(x+.067f,h+j*.038f,.479f),w.right*.275f,up*.009f,casing);
        for(int j=0;j<3;++j)
            face(d,w.at(x-.315f+j*.036f,h,.479f),w.right*.009f,up*.119f,casing);
        for(float s : {-1.f,1.f}) w.slope(d,x+s*.29f,h-.443f,.024f,h-.176f,.387f,.023f,.022f,frame);
    } else if(seed%11==2 && width>.58f) {
        WindowBox planter{d,{w.at(x,y-height+.005f,.229f),w.right,w.out},uint32_t(seed)*7993u+17u};
        planter.build(m,width*.81f);
    }
}

void loftCornice(Batches& m,const Wall& w,float half,float top,float bottom,Vec3 trim) {
    auto& d=m.details(w.origin);
    const int count=std::max(3,int(half*2/.68f));
    w.box(d,0,top-.32f,.162f,half,.026f,.154f,trim*.84f);
    for(int i=0;i<count;++i) {
        float x=half*((2*i+1.f)/count-1);
        w.slope(d,x,top-.594f,.073f,top-.345f,.273f,.083f,.069f,trim*.79f);
        w.box(d,x,top-.372f,.163f,.119f,.046f,.144f,trim);
    }
    for(float s : {-1.f,1.f}) {
        const float x=s*(half-.177f);
        const Vec3 greenCopper(.099f,.161f,.136f);
        tube(d,w.at(x,bottom,.192f),w.at(x,top-.38f,.192f),.067f,greenCopper);
        for(float h=bottom+.21f;h<top-.64f;h+=3.12f) {
            tube(d,w.at(x,h,.192f),w.at(x,h+.085f,.192f),.085f,greenCopper*1.48f);
            w.box(d,x,h,.071f,.122f,.035f,.074f,rail);
        }
    }
}

void spandrel(Batches& m,const Wall& wall,float x,float y,float w) {
    // Paired folds in a pressed bronze panel, with two tones on each rib.
    auto& d=m.details(wall.origin);
    const Vec3 bronze(.49f,.285f,.101f);
    for (int i=-3;i<=3;++i) {
        const float offset=i*w*.24f, h=.341f-.066f*std::abs(i);
        const Vec3 l=wall.at(x+offset*.33f,y,.057f);
        const Vec3 u=wall.at(x+offset,y+h,.048f);
        const Vec3 p=wall.right*(.054f*w);
        quad(d,l-p*.48f,l+wall.out*.033f,u+wall.out*.039f,u-p,bronze*.76f);
        quad(d,l+wall.out*.033f,l+p*.48f,u+p,u+wall.out*.039f,bronze*1.22f);
    }
    face(d,wall.at(x,y-.008f,.082f),wall.right*(w*.79f),up*.016f,bronze);
}

void towerLobby(Batches& m,const Wall& wall,float half,bool front,bool corner,
                TowerPlan::Style style,int variant,int& room) {
    bool theatre=style==TowerPlan::Theatre;
    const Vec3 frame=style==TowerPlan::Curtain ? silver*.63f : limestone;
    if (front) {
        if (theatre) theatreEntrance(m,wall,half+.9f,variant);
        for (int s : {-1,1}) {
            face(m.oak,wall.at(s*.62f,1.44f,.067f),wall.right*.62f,up*1.44f,walnut,0);
            pier(m.masonry,wall,s*1.44f,.015f,4.03f,.19f,.31f,frame);
        }
        wall.box(m.hardware,0,3.08f,.80f,1.76f,.098f,.80f,rail);
        wall.box(m.hardware,0,3.11f,1.61f,1.77f,.038f,.028f,brass);
        entrance(m,wall,variant,style,room);
    }
    const float inner=front ? 1.85f : .18f;
    const float span=half-inner-.21f;
    if (span<.55f) return;
    for (int s : {-1,1}) {
        const float middle=s*(inner+span*.5f);
        if ((front || corner) && span>1.4f) {
            const int shops[]={0,1,2,4,5};
            const int brand=shops[(variant+(s>0?2:0)+(corner?1:0))%5];
            const Vec3 signCentre=wall.at(middle,3.34f,.30f);
            const int print=shopPrint(m,signCentre,brand);
            shop(m,wall,middle,span*.5f-.115f,variant+(corner ? 1 : 0),room+1,brand,print);
            room+=24;
            wall.box(m.masonry,middle,3.34f,.065f,span*.5f,.57f,.088f,frame);
            const float width=std::min(6.1f,span-.32f);
            if (width>2.3f) {
                const float h=width/6.f;
                wall.box(m.hardware,middle,3.34f,.22f,width*.5f+.065f,h*.5f+.055f,.072f,rail);
                if (print>=0) paintedSign(m,signCentre,wall.out,width,h,print,false);
                else signPanel(m.signs,signCentre,wall.out,width,h,brand,6);
                signLights(m,wall,middle,width);
            }
        } else {
            const int count=std::max(1,int(std::round(span/2.35f)));
            const float pitch=span/count;
            for (int j=0;j<count;++j) {
                float x=middle+(j-(count-1)*.5f)*pitch;
                window(m,wall,x,1.86f,pitch*.37f,1.21f,++room,Office);
                wall.box(m.masonry,x,.58f,.113f,pitch*.39f,.073f,.132f,frame);
                face(m.iron,wall.at(x,2.58f,.079f),wall.right*(pitch*.37f),up*.032f,rail);
            }
        }
    }
}

void towerFacade(Batches& m,const CityFacade& b,int id) {
    const TowerPlan plan(b);
    const int v=std::abs(b.variant);
    const Vec3 center(b.center.x,0,b.center.z);
    const bool glass=plan.style==TowerPlan::Curtain;
    const bool deco=plan.style==TowerPlan::Deco;
    const bool theatre=plan.style==TowerPlan::Theatre;
    const bool loft=plan.style==TowerPlan::Loft;
    const bool nearby=std::fabs(center.x)<98 && std::fabs(center.z)<154;
    const Vec3 bricks[]={{.265f,.091f,.049f},{.185f,.078f,.051f},{.359f,.168f,.090f},
                         {.213f,.113f,.076f},{.34f,.246f,.17f}};
    const auto facing=m.facing;
    const bool faced=m.hasFronts && facing!=Facing::Curtain;
    const bool castIron=faced && facing==Facing::CastIron;
    const bool factory=faced && facing==Facing::Factory;
    const bool blackStone=faced && facing==Facing::Granite;
    const bool aluminium=faced && facing==Facing::Aluminium;
    // Colour holds the finish, bay and storey. Keep the original UV
    // channel for the building-specific weather map in DistrictFinish.
    const int chart=theatre && facing==Facing::Limestone ? 11 : int(facing);
    const float code=(chart+.1f+.8f*((v*37)%97)/96.f)/8.f;
    Vec3 trim=glass ? Vec3(.18f,.24f,.27f) : (v%2 ? Vec3(.52f,.437f,.322f) : Vec3(.42f,.392f,.34f));
    if(faced) {
        const Vec3 stone[]={{.62f,.48f,.32f},{.436f,.295f,.186f},{.33f,.443f,.395f},
                            {.69f,.583f,.382f},{.332f,.164f,.097f},{},
                            {.565f,.428f,.288f},{.531f,.503f,.424f},{.69f,.625f,.493f},
                            {.079f,.064f,.054f},{.464f,.419f,.336f}};
        trim=stone[int(facing)];
    }
    const Vec3 skin=glass ? Vec3(.028f,.070f,.094f) : loft ? bricks[v%5] : trim*.71f;
    const Vec3 metal=aluminium ? Vec3(.51f,.419f,.292f) :
                     glass ? Vec3(.29f,.35f,.39f) : Vec3(.115f,.092f,.076f);
    int room=id*967;
    for (int k=0;k<plan.count;++k) {
        const auto& t=plan.tiers[k];
        const float bottom=k ? t.bottom : TowerPlan::lobby;
        const float step=(t.top-bottom)/t.floors;
        const float radius=std::min(.34f*std::min(t.hx,t.hz),glass ? 2.65f : deco ? 1.34f : theatre ? .9f : .44f);
        const Perimeter shape{center,t.hx,t.hz,radius,glass?5:deco?3:2};
        if(!faced) shape.course(glass ? m.fabric : loft ? m.brick : m.masonry,t.bottom,t.top,0,skin);
        if (!k) {
            shape.course(m.masonry,0,TowerPlan::lobby,.012f,trim*.61f);
            shape.course(m.masonry,.06f,.29f,.15f,granite);
            shape.course(m.masonry,bottom-.21f,bottom-.065f,.19f,trim);
            shape.course(m.masonry,bottom-.065f,bottom+.065f,.31f,trim*1.11f);
        }
        // Cornice and parapet continue around the curved corner and the return.
        shape.course(m.masonry,t.top-.31f,t.top-.155f,.14f,trim*.74f);
        shape.course(m.masonry,t.top-.155f,t.top+TowerPlan::parapet,glass?.18f:.34f,trim,true);
        if (!glass) shape.course(m.masonry,t.top-.46f,t.top-.39f,.21f,trim);
        if (deco || theatre)
            shape.course(m.lenses,t.top-.37f,t.top-.313f,.162f,Vec3(.95f,.53f,.17f));
        shape.visit([&](Vec3 a,Vec3 c,Vec3 n,Vec3 q,bool bend) {
            const Vec3 x=normalize(c-a), out=cross(x,up);
            const Wall wall{(a+c)*.5f,x,out};
            const float half=length(c-a)*.5f;
            const bool front=dot(out,b.out)>.98f;
            const float spacing=windowSpacing(plan.style,facing);
            const float edge=bend ? 0 : glass ? .035f : deco ? .39f : .32f;
            const int cols=bend ? 1 : std::max(2,int(std::round((half-edge)*2/spacing)));
            const float dx=(half-edge)*2/cols;
            auto align=[&](size_t first) {
                for(size_t i=first;i<m.fronts.verts.size();++i) {
                    auto& p=m.fronts.verts[i];
                    const float along=dot(p.pos-wall.origin,x);
                    // Keep window heads off rounded corners. End the bay
                    // at the outside edge of the last pilaster.
                    const float column=bend && !glass ? .135f*along/half : along/dx+.5f*cols;
                    p.col=Vec3(code,column,(p.pos.y-bottom)/step);
                }
            };
            if(faced) {
                auto first=m.fronts.verts.size();
                quad(m.fronts,a+up*t.bottom,c+up*t.bottom,c+up*t.top,a+up*t.top,Vec3(1));
                if(bend && shape.segments>2) {
                    auto* p=&m.fronts.verts[first];
                    p[0].nrm=p[3].nrm=n;
                    p[1].nrm=p[2].nrm=q;
                }
                align(first);
            }
            if (bend && !glass) return;
            if (bend && glass && !k) {
                window(m,wall,0,2.14f,half*.98f,1.56f,++room,CurtainOffice);
                face(m.iron,wall.at(0,2.89f,.075f),x*half,up*.044f,metal);
            }
            if (!bend && !k) {
                const bool corner=b.detail && !theatre && std::fabs(dot(out,b.out))<.01f;
                towerLobby(m,wall,half,front,corner,plan.style,v,room);
            }
            const bool prominent=nearby && !bend && (front || std::fabs(out.z)>.9f || b.detail);
            if(nearby && !bend && k+1<plan.count) {
                const auto& next=plan.tiers[k+1];
                setback(m,wall,half,t.top+TowerPlan::parapet,
                        std::fabs(out.x)>.5f?t.hx-next.hx:t.hz-next.hz,v);
            }
            if(prominent && loft) loftCornice(m,wall,half,t.top,bottom,trim);
            if (glass || deco || theatre || castIron || factory) {
                for (int j=0;j<=cols;++j) {
                    const float u=(j-cols*.5f)*dx;
                    if (glass) {
                        if (j<cols) wall.box(m.iron,u,(t.top+bottom)*.5f,.068f,.032f,
                                               (t.top-bottom)*.5f-.095f,.065f,metal);
                        if(aluminium && j<cols && !bend && j%2==0) {
                            const auto first=m.fronts.verts.size();
                            pier(m.fronts,wall,u,bottom,t.top-.235f,.067f,.235f,trim);
                            align(first);
                        } else if (!aluminium && prominent && j>0 && j<cols && (j%3==1 || j==cols-1)) {
                            const float h=(t.top-bottom)*.5f-.29f;
                            wall.box(m.hardware,u,(t.top+bottom)*.5f,.239f,.028f,h,.111f,silver*.79f);
                            for(int f=1;f<t.floors;f+=2)
                                wall.box(m.details(center),u,bottom+step*f,.213f,.082f,.061f,.154f,rail);
                        }
                    } else {
                        bool accent=(j%3==0 || j==cols);
                        const float tip=t.top-(accent?.16f:.48f);
                        if(faced) {
                            auto first=m.fronts.verts.size();
                            float width=factory ? dx*.094f : castIron ? dx*.104f : accent?.25f:.17f;
                            const float depth=factory ? (j%2?.143f:.246f) : castIron?.144f:accent?.29f:.18f;
                            pier(m.fronts,wall,u,bottom,tip,width,depth,trim);
                            align(first);
                        } else pier(m.masonry,wall,u,bottom,tip,accent?.25f:.17f,accent?.29f:.18f,trim);
                        if(castIron || factory) continue;
                        if (accent)
                            face(m.iron,wall.at(u,(tip+bottom)*.5f,.293f),x*.042f,up*((tip-bottom)*.48f),
                                 brass*(blackStone?.98f:.57f));
                        if (deco && accent && prominent) {
                            for(float s : {-1.f,1.f})
                                face(m.iron,wall.at(u+s*.096f,(tip+bottom)*.5f,.294f),
                                     x*.013f,up*((tip-bottom)*.455f),metal);
                            for (int i=0;i<3;++i)
                                wall.box(m.masonry,u,tip-.289f-i*.20f,.257f,
                                         .35f-.05f*i,.087f,.157f-.029f*i,trim*(1.11f-.08f*i));
                        }
                    }
                }
            }
            for (int row=0;row<t.floors;++row) {
                float y=bottom+(row+.5f)*step;
                const bool arch=!glass && prominent && (theatre || (loft && row==t.floors-1));
                float h=step*(aluminium?.391f:glass?.404f:deco?.325f:arch?.258f:.314f);
                if (glass && row==t.floors-1) h=std::min(h,step*.5f-.32f);
                if (arch) y-=.21f;
                if (glass) {
                    if (row>0) {
                        const float joint=y-step*.5f;
                        const Vec3 enamel=v%4 ? Vec3(.027f,.094f,.121f) : Vec3(.045f,.099f,.103f);
                        if(aluminium) {
                            const auto first=m.fronts.verts.size();
                            face(m.fronts,wall.at(0,joint,.036f),x*half,up*(step*.108f),trim);
                            align(first);
                        } else {
                            face(m.fabric,wall.at(0,joint,.036f),x*half,up*(step*.095f),enamel);
                            face(m.iron,wall.at(0,joint,.089f),x*half,up*.066f,metal);
                        }
                        for(float s : {-1.f,1.f})
                            face(m.iron,wall.at(0,joint+s*step*.083f,.083f),x*half,up*.021f,silver*.75f);
                    }
                } else if(factory && row>0) {
                    wall.box(m.masonry,0,bottom+row*step,.075f,half,.049f,.101f,trim);
                } else if (row>0 && (row==2 || row==t.floors-1)) {
                    wall.box(m.masonry,0,y+ (arch?.21f:0)-step*.5f,.076f,half,.087f,.117f,trim);
                }
                for (int j=0;j<cols;++j) {
                    const float u=(j-(cols-1)*.5f)*dx;
                    float w=glass ? dx*.495f : (deco ? .352f : .33f)*dx;
                    if (deco && j%3==1) w*=.83f;
                    window(m,wall,u,y,w,h,++room,glass?CurtainOffice:loft?Home:Office);
                    if (loft && prominent && (row<7 || arch) && !(front && b.detail && y>4.6f && y<33.f))
                        loftBay(m,wall,u,y,w,h,arch,v+row*17+j*5,trim);
                    if (glass) continue;
                    if (deco) {
                        face(m.fabric,wall.at(u,y,.021f),x*(w+.071f),up*(step*.495f),Vec3(.054f,.070f,.078f));
                        face(m.iron,wall.at(u,y-h-.084f,.052f),x*w,up*.038f,brass*.6f);
                        if(row && row!=2 && row!=t.floors-1) {
                            // The opaque bronze shares the window pass. Code 8
                            // keeps it out of the room and transmission shader.
                            if(m.skyline)
                                face(m.glass,wall.at(u,y-step*.5f,.038f),x*(w+.056f),
                                     up*(step*.175f-.012f),Vec3(0,0,.5f),1);
                            if(prominent) spandrel(m,wall,u,y-step*.5f-.165f,w);
                        }
                    }
                    if (prominent || row<2) {
                        // A pale reveal and dark frame sit at different depths.
                        if (prominent && row<7)
                            wall.box(m.masonry,u,y-h-.053f,.097f,w+.105f,.058f,.117f,trim);
                        else
                            face(m.masonry,wall.at(u,y-h-.053f,.096f),x*(w+.105f),up*.058f,trim);
                        face(m.iron,wall.at(u,y,.076f),x*.023f,up*h,rail);
                        face(m.iron,wall.at(u,y+.33f*h,.078f),x*w,up*.025f,rail);
                        if (arch) fanlight(m,wall,u,y+h,w,trim);
                        else if(loft && faced) {
                            // The lintel terminates below the brick arch.
                            wall.box(m.masonry,u,y+h+.026f,.057f,w+.09f,.028f,.065f,trim);
                        } else if (loft) face(m.masonry,wall.at(u,y+h+.095f,.074f),x*(w+.11f),up*.093f,trim*.82f);
                    }
                }
            }
            // Where possible, keep the escape on the service side, clear of signs.
            bool serviceSide = v%3==0 ? !front : front;
            if (prominent && loft && !k && std::fabs(out.z)>.98f && serviceSide && !b.detail && half>5)
                fireStairs(m,wall,step,std::min(6,t.floors));
        });
    }
    const auto& top=plan.tiers[plan.count-1];
    if (nearby) roofServices(m,center,plan,v);
    if (plan.plantHeight>0) {
        const float h=plan.plantHeight;
        Perimeter plant{center,top.hx*.66f,top.hz*.68f,.36f,2};
        plant.course(m.masonry,top.top,top.top+h,0,trim*.62f);
        plant.course(m.masonry,top.top+h-.13f,top.top+h+.055f,.12f,trim,true);
        for (int i=0;i<4;++i)
            plant.course(m.iron,top.top+h-1.4f+i*.265f,top.top+h-1.27f+i*.265f,.048f,rail);
    }
    if (deco) {
        if (plan.lanternRise>0) {
            // A lantern in the centre of the clear roofs, between the fins.
            float lift=top.top+TowerPlan::parapet;
            for (int j=0;j<TowerPlan::lanternSteps;++j) {
                float scale=TowerPlan::lanternScale(j);
                Perimeter lantern{center,top.hx*scale,top.hz*scale,.36f,2};
                float r=plan.lanternRise;
                lantern.course(m.masonry,lift,lift+r,0,trim*.74f);
                lantern.course(m.lenses,lift+r-.49f,lift+r-.22f,.024f,Vec3(1,.59f,.24f));
                lantern.course(m.masonry,lift+r-.22f,lift+r,.095f,trim,true);
                lift+=r;
            }
            if(top.top>58) {
                const Vec3 a=center+up*lift;
                turned(m.hardware,a,brass*.68f,{{0,1.06f},{.56f,.91f},{.63f,.69f},
                       {2.42f,.59f},{2.56f,.73f},{3.13f,.34f},{5.1f,.17f},{9.2f,.045f}},16);
                tube(m.lenses,a+up*.69f,a+up*2.41f,.706f,Vec3(.98f,.67f,.31f),16);
                for(int i=0;i<8;++i) {
                    const Vec3 p=a+Vec3(std::sin(i*PI/4),0,std::cos(i*PI/4))*.711f;
                    tube(m.hardware,p+up*.55f,p+up*2.56f,.064f,rail,5);
                }
                tube(m.lenses,a+up*9.17f,a+up*9.40f,.112f,safetyRed);
            }
        }
        // The outer fins rise in pairs, with a gold-lit cap on the centre pair.
        for (Vec3 n : {b.out,-b.out,cross(up,b.out),-cross(up,b.out)}) {
            const float d=n.x ? top.hx : top.hz, half=n.x ? top.hz : top.hx;
            Wall wall{center+n*(d-.45f),cross(up,n),n};
            for (int i=-2;i<=2;++i) {
                float lift=1.2f+(2-std::abs(i))*.91f;
                const float u=half*.218f*i;
                pier(m.masonry,wall,u,top.top,top.top+lift,.28f,.40f,trim);
                face(m.masonry,wall.at(u,top.top+.5f*lift,0),-wall.right*.28f,up*(.5f*lift),trim*.77f);
                face(m.lenses,wall.at(u,top.top+lift*.54f,.407f),wall.right*.056f,up*(.4f*lift),Vec3(.97f,.56f,.17f));
            }
        }
    }
}
