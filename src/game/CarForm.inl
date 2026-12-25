// Body shaping in fitted chassis coordinates. All dimensions are metres.
// Included inside cityCar after the import and surface helpers.
struct BodyForm {
    float frontFlare,rearFlare,waist,crown;   // shoulder width, side inset, bonnet rise
    float sillY,sillX,threshold;              // rocker section, depth
    float chin,lip,corner;                    // leading edge Z, height, corner setback
};
static BodyForm bodyForm(CarKind kind) {
    static constexpr BodyForm forms[]={
        {.034f,.024f,.008f,.008f, .254f,.866f,.017f, 0,0,0},                  // compact
        {.026f,.035f,.019f,.014f, .175f,.895f,.043f, 1.911f,.181f,.42f},     // hot hatch
        {.019f,.041f,.032f,.017f, .143f,.933f,.045f, 2.195f,.146f,.333f},    // coupe
        {.041f,.047f,.015f,.041f, .188f,.921f,.042f, 2.212f,.199f,.240f},    // V8
        {.037f,.042f,.013f,.012f, .207f,.895f,.053f, 2.116f,.213f,.268f},    // rally
        {.014f,.011f,.000f,.006f, .265f,.992f,.070f, 0,0,0},                  // van
        {.013f,.023f,.019f,.010f, .157f,.912f,.055f, 2.326f,.185f,.321f},    // EV
        {.026f,.029f,.013f,.013f, .163f,.875f,.047f, 1.953f,.179f,.287f},    // saloon
        {.035f,.044f,.019f,.017f, .168f,.902f,.058f, 2.197f,.174f,.325f},    // estate
        {.009f,.006f,.000f,.010f, .367f,.986f,.074f, 0,0,0},                  // utility
        {.046f,.000f,.004f,.023f, .407f,.942f,.074f, 0,0,0},                  // delivery
        {.008f,.008f,.000f,.000f, .411f,1.128f,.064f, 0,0,0}                   // transit
    };
    static_assert(sizeof(forms)/sizeof(forms[0])==kOriginalCars);
    return forms[int(kind)];
}

// A shared deformation avoids steps where the wing meets the bonnet, door,
// lens or bumper. The wheel centre and the parts bolted to it never move.
Vec3 Design::formPoint(Vec3 p,const BodyForm& f) const {
    const float x=std::fabs(p.x), y=p.y-g, R=s.tyre.radius;
    bool ahead=p.z>0;
    float dz=p.z-axle(ahead),dy=y-R;
    float weight=smooth((x/W-.48f)/.37f);
    float dist=std::sqrt(dz*dz+dy*dy);
    if (weight>0 && dist<R+.49f && dist>.13f) {
        float edge=weight*smooth((dist-.12f)/.16f)*(1-smooth((dist-R-.09f)/.26f));
        float up=dy/dist,along=dz/dist;
        // Re-centre the four openings individually. A tall cut-out on a
        // ladder frame needs a different correction from a round car arch.
        float change=0;
        switch(kind) {
        case CarKind::Hatchback: change=(ahead?.024f:.030f)*sq(saturate(up)); break;
        case CarKind::HotHatch: change=ahead?-.012f*sq(up):.008f; break;
        case CarKind::Sports: change=ahead?.008f:0; break;
        case CarKind::Muscle: change=(ahead?-.013f:.004f)*sq(up); break;
        case CarKind::Rally: change=ahead?-.008f*sq(up):.012f; break;
        case CarKind::EV: change=.011f*sq(along); break;
        case CarKind::Sedan: change=ahead?.048f*sq(saturate(along)):.012f*sq(along); break;
        case CarKind::Wagon: change=(ahead?-.017f:-.027f)*sq(saturate(up)); break;
        case CarKind::SUV: change=.030f*(1-smooth((up-.10f)*2.f)); break;
        case CarKind::BoxTruck:
            change=ahead?.053f-.157f*smooth((up-.35f)*1.71f):.042f*sq(along);
            break;
        case CarKind::CityBus: change=ahead?.017f:.042f; break;
        default: break;
        }
        p.y+=up*change*edge;
        p.z+=along*change*edge;
        float band=1-smooth((dist-R-.082f)/.302f);
        float flare=(ahead?f.frontFlare:f.rearFlare)*band;
        if(sport || muscle || wagon || ev)
            flare+=.012f*bell((dy-.43f)*3.2f)*bell(dz*1.9f);
        p.x+=signf(p.x)*weight*flare*smooth((dist-.15f)/.18f);
    }
    if(f.waist>0 && weight>0) {
        // Shallow concave door section that rolls back out at the rocker.
        float u=smooth((p.z-axle(false)-R*.7f)/.53f)*smooth((axle(true)-p.z-R*.74f)/.52f);
        float crease=bell((y-(.398f-.047f*p.z))*5.1f);
        p.x-=signf(p.x)*weight*f.waist*u*(crease-.46f*bell((y-.706f+.034f*p.z)*9.f));
    }
    if(p.z>0 && y>.47f && f.crown>0) {
        float span=smooth((p.z-axle(true)+.48f)/.46f)*smooth((axle(true)+.684f-p.z)/.396f);
        float ridge=1-smooth((x/W-.276f)/.29f);
        if(sport || hot || wagon) ridge=bell((x/W-.425f+.094f*dz)*8.4f)-.24f*ridge;
        p.y+=f.crown*span*ridge*smooth((y-.47f)/.25f)*(1-smooth((y-d.nose-.18f)/.3f));
    }
    return p;
}

void Design::coachwork() {
    const BodyForm f=bodyForm(kind);
    finishSurfaces(m,close);
    auto shape=[&](Mesh& mesh) {
        for(auto& v:mesh.verts) {
            Vec3 p=v.pos;
            if(p.y>g+1.48f || p.y<g+.065f) continue;
            Vec3 next=formPoint(p,f);
            if(lengthSq(next-p)<1.e-13f) continue;
            // Inverse transpose of the local Jacobian. Preserve hard edges
            // in the donor normals rather than averaging over panel seams.
            const float e=.00075f;
            Vec3 dx=(formPoint(p+X*e,f)-next)/e;
            Vec3 dy=(formPoint(p+Y*e,f)-next)/e;
            Vec3 dz=(formPoint(p+Z*e,f)-next)/e;
            Vec3 n=v.nrm;
            v.nrm=normalizeSafe(cross(dy,dz)*n.x+cross(dz,dx)*n.y+cross(dx,dy)*n.z,n);
            v.pos=next;
        }
    };
    shape(m.shell); shape(m.metal); shape(m.fixedGlass);
    for(auto& p:m.panel) shape(p);
    for(auto& p:m.lamp) shape(p);
    for(auto& p:m.glass) shape(p);
    bodyInserts();
    wingsAndSills(f);
    lowerBumpers(f);
    if(suv || wagon) roofRails();
    if(commercialCab(kind)) commercialBody();
    equipment();
    plates();
}

void Design::wingsAndSills(const BodyForm& f) {
    Mesh& body=m.shell;
    const bool truck=kind==CarKind::BoxTruck, bus=kind==CarKind::CityBus;
    const bool classic=kind==CarKind::Hatchback;
    const float R=s.tyre.radius;
    const int steps=close?36:12;
    // Continuous sections with rounded returns. Keep the split between
    // lower panels and the doors, so the threshold stays put on entry.
    for(float side:{-1.f,1.f}) {
        const Vec3 out=X*side;
        float z0=axle(false)+R+(suv?.123f:classic?.121f:.096f);
        float z1=axle(true)-R-(suv?.11f:classic?.116f:.099f);
        const bool step=kind==CarKind::Van||suv;
        if(!truck && !bus) {
            auto rail=[&](float t,float u) {
                float end=std::pow(std::fabs(2*t-1),6.f);
                float kick=sq(1-t)*(sport?.118f:rally?.033f:hot?.058f:.016f);
                float top=f.sillY+f.threshold+kick;
                float x=f.sillX+(sport?.025f:.014f)*end;
                float y=lerpf(top,f.sillY-.021f+.015f*end,u);
                return out*(x+.009f*std::sin(u*PI)-.024f*(1-u))+Y*(g+y)+Z*lerpf(z0,z1,t);
            };
            Vec3 cover=classic?polished:sedan||wagon?graphite:step?rubber:carbon;
            patch(body,steps,close?5:2,out,cover,rail);
            for(float edge:{0.f,1.f}) {
                patch(body,steps,1,Y*(1-2*edge),cover,[&](float t,float u){
                    return rail(t,edge)-out*(.153f*u)+Y*((1-2*edge)*.013f*u);
                });
                patch(body,1,1,Z*(2*edge-1),cover,[&](float u,float v){
                    return rail(edge,u)-out*(.153f*v);
                });
            }
            if(close || classic || sedan) {
                Vec3 pin=classic || sedan || wagon?polished:hot || rally?paint:graphite;
                patch(body,steps,1,out,pin,[&](float t,float u){
                    return rail(t,.68f+.13f*u)+out*.0022f;
                });
            }
            if(step) {
                float x=W+.012f,y=g+f.sillY-.055f;
                Vec3 mid(x*side,y,(z1+z0)*.5f);
                for(float t:{.135f,.5f,.865f})
                    addBox(body,{side*(x-.125f),y+.024f,lerpf(z0,z1,t)},{.138f,.035f,.038f},flat,graphite);
                pad(body,mid,{.104f,.031f,(z1-z0)*.5f},.026f,rubber);
                trimTube(body,mid+out*.10f+Z*(z0-mid.z+.03f),mid+out*.10f+Z*(z1-mid.z-.03f),.021f,polished);
                if(close) for(float z=z0+.12f;z<z1-.08f;z+=.083f)
                    addBox(body,{side*x,y+.032f,z},{.071f,.003f,.012f},flat,graphite);
            }
        }
        // Deep wheel tubs behind the tread. The commercial axle also has
        // to hide the daylight between the two rear tyres.
        if(truck || bus) {
            for(bool frontWheel:{false,true}) {
                float span=frontWheel?.28f:.54f;
                float outer=(frontWheel?s.trackFront:s.trackRear)*.5f+.060f;
                float r=R+(truck && frontWheel?.102f:.073f);
                Vec3 hub=out*outer+Y*(g+R)+Z*axle(frontWheel);
                patch(m.cabin,steps,1,out,ink,[&](float u,float v){
                    Vec3 p=hub-out*span;
                    return lerp(p-Y*.091f,p+(Y*std::sin(u*PI)+Z*std::cos(u*PI))*r,v);
                });
                patch(m.cabin,steps,1,Y*-1,ink,[&](float u,float v){
                    return hub+(Y*std::sin(u*PI)+Z*std::cos(u*PI))*r-out*(span*v);
                });
            }
        }
        // Rolled arch lips and arch extensions on the utility bodies.
        if(classic || rally || suv || truck || kind==CarKind::Van || bus) {
            for(bool frontWheel:{false,true}) {
                if(truck && !frontWheel) continue;
                Vec3 center=Y*(g+R)+Z*axle(frontWheel);
                float start=truck?.24f:suv?.375f:bus?.293f:classic?.156f:.08f;
                float stop=PI-start;
                auto contour=[&](float t,float u) {
                    float a=lerpf(start,stop,t),c=std::cos(a),h=std::sin(a);
                    float radial=.042f;
                    float x=W;
                    if(classic) {
                        radial=.033f+.027f*sq(c)+.023f*sq(c*c*c);
                        x=frontWheel?.911f-.028f*c-.016f*sq(c):.914f+.017f*c;
                    } else if(rally) {
                        radial=frontWheel?.054f+.014f*sq(h):.042f+.005f*sq(h);
                        x=.929f+.016f*h;
                    } else if(suv) {
                        radial=.052f+.037f*sq(h);
                        x=1.035f+.009f*h;
                    } else if(truck) {
                        radial=.042f+.019f*h;
                        x=.936f+.052f*h;
                    } else if(bus) {
                        radial=.032f+.006f*h;
                        x=frontWheel?1.164f-.088f*smooth(c):1.176f;
                    } else {
                        radial=.038f+.009f*h;
                        x=frontWheel?.979f+.025f*h-.021f*c:1.004f;
                    }
                    float breadth=suv?.074f:truck?.083f:bus?.054f:classic?.024f:.045f;
                    return center+(Y*h+Z*c)*(R+radial+u*breadth)+out*(x+.009f*std::sin(PI*u)-u*u*(truck?.047f:suv?.045f:.018f));
                };
                const Vec3 color=classic||rally||truck?paint:rubber;
                patch(body,steps,close?5:2,out,color,contour);
                if(classic && close) patch(body,steps,1,out,polished,[&](float t,float u){
                    return contour(t,.33f+u*.26f)+out*.0014f;
                });
                for (float edge:{0.f,1.f}) {
                    patch(body,steps,1,Y*(2*edge-1),edge?color:ink,[&](float t,float u){
                        return contour(t,edge)-out*(u*(edge?.072f:.122f));
                    });
                    patch(body,1,1,Z*(1-2*edge),color,[&](float u,float v){
                        return contour(edge,u)-out*(v*.094f);
                    });
                }
                if(rally || truck || suv) {
                    float x=frontWheel?s.trackFront*.5f:s.trackRear*.5f;
                    Vec3 flap=out*x+Y*(g+R*.738f)+Z*(axle(frontWheel)-R-.103f);
                    addBox(body,flap,{s.tyre.width*.485f,.137f,.009f},Quat::rotX(.108f),rubber);
                    if(close) for(float le:{-.082f,.082f})
                        disc(body,flap+Vec3(le,.078f,-.007f),Z*-1,.008f,aluminium,8);
                }
            }
        }
    }
}

void Design::lowerBumpers(const BodyForm& f) {
    Mesh& nose=m.panel[PanelFrontBumper];
    Mesh& tail=m.panel[PanelRearBumper];
    const bool classic=kind==CarKind::Hatchback;
    const int steps=close?36:12;
    // Splitter with an underside, curved leading face and returned corners,
    // mounted on the moving bumper instead of the chassis.
    if(f.chin>0) {
        const float hw=W*(muscle?.91f:sedan?.88f:ev?.902f:.937f);
        const float thickness=sedan || ev?.017f:sport || wagon?.024f:.028f;
        auto blade=[&](float t,float v,float edge) {
            float u=t*2-1, a=std::fabs(u), corner=std::pow(a,sport?2.16f:ev || muscle || sedan?2.48f:3.6f);
            float r=sport?.047f*bell((a-.53f)*5.1f):hot?.052f*bell((a-.64f)*5.f):0;
            float z=f.chin-f.corner*corner-r-v*(.204f+(hot || wagon?.068f:.018f));
            float y=g+f.lip+.023f*v+.025f*corner-edge*thickness;
            float fillet=smooth((a-.86f)/.14f)*sq(1-v);
            return Vec3(u*hw*(1-.083f*v-.028f*fillet),y+.017f*fillet,z-.042f*fillet);
        };
        Vec3 lip=sedan?polished:carbon;
        for(float edge:{0.f,1.f}) {
            patch(nose,steps,2,Y*(1-2*edge),carbon,[&](float t,float u){return blade(t,u,edge);});
            patch(nose,steps,1,Z*(1-2*edge),lip,[&](float t,float u){return blade(t,edge,u);});
            patch(nose,3,1,X*(2*edge-1),carbon,[&](float t,float u){return blade(edge,t,u);});
            if(sport || hot || rally || wagon) {
                const Vec3 out=X*(2*edge-1);
                patch(nose,close?14:5,2,out,carbon,[&](float t,float u){
                    Vec3 p=blade(edge,t,0);
                    return p+Y*(u*(.011f+.077f*sq(t)))-out*(.039f*u);
                });
            }
        }
        if(close && (sport || hot || wagon)) {
            for(float side:{-1.f,1.f})
                patch(nose,18,1,Z,hot?paint:graphite,[&](float u,float v){
                    return blade(.5f+side*(.287f+u*.212f),0,.39f+.15f*v)+Z*.002f;
                });
        }
    }
    if(classic) {
        // Chrome bumper overriders with separate rubber strips, front and rear.
        for(float side:{-1.f,1.f}) for(bool frontEnd:{false,true}) {
            Vec3 p(side*.466f,g+(frontEnd?.430f:.439f),frontEnd?1.695f:-2.395f);
            Mesh& panel=frontEnd?nose:tail;
            pad(panel,p,{.029f,.106f,.044f},.021f,polished);
            pad(panel,p+Z*(frontEnd?.042f:-.042f),{.017f,.091f,.014f},.011f,rubber);
        }
    }
    if(hot || sport || muscle || rally || ev || wagon) {
        // Undertray expands into the lower bumper opening. Use a closed
        // rear valance on the hatch; keep the centre outlets of the coupe.
        const float z=hot?-2.377f:sport?-2.098f:muscle?-2.568f:rally?-2.339f:ev?-2.297f:-2.589f;
        float width=hot?.698f:sport?.728f:rally?.432f:.540f;
        float y=g+(hot?.181f:sport?.134f:rally?.227f:muscle?.207f:ev?.168f:.181f);
        auto tray=[&](float t,float u){
            float x=2*t-1;
            return Vec3(x*width*(.81f+.19f*u),y+.046f*sq(u)+.028f*sq(x),z+.512f*(1-u)+.126f*sq(x));
        };
        patch(tail,steps,4,Y*-1,carbon,tray);
        patch(tail,steps,close?5:2,Z*-1,graphite,[&](float t,float v){
            Vec3 p=tray(t,1);
            float h=hot?.265f-.033f*sq(2*t-1):sport?.042f:.084f;
            return p+Y*(h*v)+Z*(.017f*std::sin(v*PI)-.013f*v);
        });
        if(hot) {
            pad(tail,{0,g+.390f,z+.132f},{.596f,.129f,.080f},.044f,shadow);
            if(close) for(int j=0;j<3;++j) {
                float y0=g+.284f+.040f*j;
                patch(tail,26,2,Z*-1,carbon,[&](float u,float v){
                    float x=.362f*(2*u-1);
                    return Vec3(x,y0+.018f*v,z+.208f*x*x-.006f*std::sin(PI*v));
                });
            }
            for(float side:{-1.f,1.f}) {
                Vec3 tip(.480f*side,g+.305f,z+.004f);
                trimTube(tail,tip+Z*.14f,tip,.064f,graphite);
                disc(tail,tip-Z*.001f,Z*-1,.058f,ink,24);
                sweepArc(tip-Z*.005f,Z,X,Y,.0605f,0,TWO_PI,close?32:12,.010f,.005f,aluminium,tail);
            }
        }
        // Round the ends of the vanes into the tray. The EV has a smooth
        // floor, with just two short fences along the outboard edges.
        int pairs=ev || wagon?1:2;
        float depth=sport?.054f:hot?.044f:rally?.038f:muscle?.032f:.018f;
        for(float side:{-1.f,1.f}) for(int j=1;j<=pairs;++j) {
            float t=.5f+side*(pairs==1?.403f:sport?.048f+.168f*j:hot?.138f*j:.188f*j);
            auto vane=[&](float u,float v,float sign){
                float h=depth*smooth(u*1.9f)*(1-smooth((u-.76f)*4.17f));
                return tray(t,.12f+.88f*u)+Vec3(sign*.006f,.004f-v*h,0);
            };
            for(float sign:{-1.f,1.f}) {
                patch(tail,close?14:5,1,X*sign,carbon,[&](float u,float v) {
                    return vane(u,v,sign);
                });
            }
            patch(tail,close?14:5,1,Y*-1,carbon,[&](float u,float v){
                return vane(u,1,2*v-1);
            });
        }
    }
}

void Design::roofRails() {
    Mesh& body=m.shell;
    Mesh& nose=m.panel[PanelFrontBumper];
    const int steps=close?36:12;
    // Two aluminium extrusions, following the crown on the estate.
    float half=suv?.724f:.505f;
    auto roofPoint=[&](float t,float side) {
        float z=suv?lerpf(-2.194f,-.272f,t):lerpf(-1.788f,-.028f,t);
        float height=suv?1.977f:1.528f-.106f*sq(2*t-1)+.033f*t;
        return Vec3(side*half,g+height,z);
    };
    for(float side:{-1.f,1.f}) {
        if(suv) trimTube(body,roofPoint(0,side),roofPoint(1,side),.018f,carbon);
        else {
            auto extrusion=[&](float t,float a) {
                return roofPoint(t,side)+X*(side*.020f*std::cos(a))+Y*(.014f*std::sin(a));
            };
            for(float sign:{-1.f,1.f})
                patch(body,steps,close?6:3,Y*sign,polished,[&](float t,float v){
                    return extrusion(t,sign*PI*v);
                });
        }
        for(float t:{.013f,.51f,.987f}) {
            Vec3 top=roofPoint(t,side);
            float depth=suv?(t>.9f?.123f:.081f):.071f;
            // Tapered feet sit on the metal inboard of the roof seam.
            for(float sign:{-1.f,1.f})
                patch(body,close?9:5,3,X*sign,graphite,[&](float u,float v){
                    float a=PI*u;
                    return top+Vec3(sign*(.021f+.009f*v)*std::sin(a),.012f-depth*v,
                                    (.043f+.036f*v)*std::cos(a));
                });
            pad(body,top,{.020f,.013f,.043f},.011f,graphite);
        }
        if(suv) {
            trimTube(body,roofPoint(0,side)+Y*.117f,roofPoint(1,side)+Y*.117f,.016f,carbon);
            for(int j=0;j<5;++j) {
                Vec3 a=roofPoint(j*.25f,side);
                trimTube(body,a,a+Y*.119f,.014f,graphite);
            }
            Vec3 toe(.366f*side,g+.482f,1.993f);
            trimTube(nose,toe,toe+Y*.486f,.030f,graphite);
            trimTube(nose,toe-Z*.211f,toe,.030f,graphite);
            trimTube(nose,toe+Y*.486f,toe+Y*.543f-Z*.074f,.030f,graphite);
        }
    }
    if(suv) {
        for(int j=0;j<8;++j)
            trimTube(body,roofPoint(j/7.f,-1),roofPoint(j/7.f,1),.013f,graphite);
        for(float t:{0.f,1.f}) trimTube(body,roofPoint(t,-1)+Y*.117f,roofPoint(t,1)+Y*.117f,.016f,carbon);
        trimTube(nose,{-.366f,g+1.025f,1.919f},{.366f,g+1.025f,1.919f},.029f,graphite);
        trimTube(nose,{-.366f,g+.636f,1.993f},{.366f,g+.636f,1.993f},.022f,graphite);
    }
}

void Design::commercialBody() {
    Mesh& body=m.shell;
    Mesh& nose=m.panel[PanelFrontBumper];
    Mesh& tail=m.panel[PanelRearBumper];
    if(kind==CarKind::BoxTruck) {
        // The wind deflector joins the cab roof to the forward face of
        // the box, leaving the passenger sight line clear of its lower rim.
        auto fairing=[&](float u,float v) {
            float span=lerpf(.614f,.895f,smooth(v));
            float rim=std::pow(std::fabs(u),6.f);
            float x=span*u*(1-.038f*rim);
            float y=1.829f+1.005f*v+.056f*(1-u*u);
            float z=1.479f-.288f*v*v-.045f*u*u-.093f*rim*(1-.53f*v);
            return Vec3(x,g+y,z);
        };
        patch(body,close?28:10,close?16:6,Z,paint,[&](float t,float v){return fairing(t*2-1,v);});
        for(float edge:{0.f,1.f}) {
            float sign=2*edge-1;
            patch(body,close?16:6,3,X*sign,paint,[&](float t,float u){
                Vec3 p=fairing(sign,t);
                return lerp(p,{p.x+.031f*sign,p.y,1.082f},u);
            });
            patch(body,close?28:10,1,Y*sign,paint,[&](float t,float v){
                Vec3 p=fairing(2*t-1,edge);
                return lerp(p,{p.x+.031f*(2*t-1),p.y,1.082f},v);
            });
            // Side underrun rails anchored to the frame, ahead of the axle.
            for(float z:{-.865f,.068f}) pad(body,{sign*.876f,g+.658f,z},{.045f,.247f,.041f},.009f,graphite);
            for(float y:{.424f,.614f}) pad(body,{sign*.935f,g+y,-.393f},{.044f,.043f,.573f},.012f,aluminium);
            pad(tail,{sign*.434f,g+.552f,-2.711f},{.048f,.210f,.086f},.014f,graphite);
            pad(tail,{sign*.724f,g+.373f,-2.828f},{.186f,.021f,.006f},.004f,red);
        }
        pad(tail,{0,g+.373f,-2.765f},{.993f,.064f,.059f},.018f,aluminium);
        // Follow the curvature of the grille between the headlamp pods.
        for(int i=0;i<5;++i) {
            float y0=.90f+.043f*i;
            patch(nose,close?20:6,3,Z,i==4?polished:graphite,[&](float u,float v) {
                float x=(2*u-1)*(.354f+.006f*i);
                float z=3.067f-.067f*x*x-.003f*i+.012f*std::sin(v*PI);
                return Vec3(x,g+y0+.019f*v,z);
            });
        }
    }
    if(kind==CarKind::CityBus) {
        // Rounded rooftop A/C housing with recessed twin condenser fans.
        float y=g+3.198f;
        pad(body,{0,y+.062f,-.321f},{.737f,.107f,1.026f},.098f,pearl);
        pad(body,{0,y+.157f,-.321f},{.415f,.018f,.849f},.015f,graphite);
        for(float sign:{-1.f,1.f}) {
            Vec3 hub(0,y+.184f,-.321f+sign*.405f);
            disc(body,hub,Y,.362f,ink,close?48:16);
            sweepArc(hub,Y,X,Z,.356f,0,TWO_PI,close?48:16,.014f,.012f,graphite,body);
            if(close) {
                disc(body,hub+Y*.011f,Y,.072f,aluminium,18);
                for(int i=0;i<10;++i) {
                    patch(body,6,3,Y,graphite,[&](float u,float v){
                        float a=i*TWO_PI/10+.77f*u+.38f*v;
                        return hub+Y*(.003f+.009f*v)+(X*std::sin(a)+Z*std::cos(a))*(.07f+.278f*u);
                    });
                }
                for(int j=-6;j<=6;++j) {
                    float z=.050f*j, x=std::sqrt(.354f*.354f-z*z);
                    trimTube(body,hub+Vec3(-x,.016f,z),hub+Vec3(x,.016f,z),.004f,aluminium);
                }
                for(int j=0;j<22;++j)
                    addBox(body,{sign*.517f,y+.170f,-1.142f+.077f*j},{.071f,.003f,.013f},flat,rubber);
            }
            float z=sign<0?.135f:-.189f,span=sign<0?1.039f:.702f;
            pad(body,{sign*1.132f,g+.605f,z},{.012f,.036f,span},.009f,rubber);
        }
    }
}

// Accessories use the same rigid part as their mounts. Coarse versions
// keep the outline but omit lens fluting, fasteners and rack hardware.
void Design::equipment() {
    Mesh& body=m.shell;
    if(kind==CarKind::Van) {
        // Crossbars on three pairs of feet along the roof gutters.
        for(float z:{-2.287f,-1.431f,-.553f}) {
            float y=g+2.413f;
            for(float sign:{-1.f,1.f}) {
                Vec3 foot(.681f*sign,y,z);
                pad(body,foot-Y*.068f,{.052f,.067f,.083f},.024f,rubber);
                pad(body,foot+X*(sign*.126f),{.033f,.024f,.048f},.021f,graphite);
                if(close) disc(body,foot+Vec3(sign*.052f,-.058f,0),X*sign,.009f,aluminium,10);
            }
            pad(body,{0,y,z},{.806f,.020f,.045f},.018f,polished);
            addBox(body,{0,y+.019f,z},{.791f,.003f,.021f},flat,rubber);
        }
        // A rear-door ladder follows the forward rake at the top.
        Mesh& door=m.panel[PanelTrunk];
        auto rung=[&](float t,float x){
            return Vec3(x,g+.603f+1.596f*t,-2.978f+.088f*t*t);
        };
        for(float x:{-.635f,-.254f}) {
            for(int k=0;k<5;++k) trimTube(door,rung(.2f*k,x),rung(.2f*(k+1),x),.019f,graphite);
            for(float t:{.018f,.93f}) {
                Vec3 a=rung(t,x);
                trimTube(door,a,a+Z*(t<.5f?.155f:.170f),.017f,graphite);
                if(close) pad(door,a+Z*.117f,{.038f,.044f,.020f},.011f,rubber);
            }
        }
        for(int k=0;k<7;++k) {
            float t=.043f+.15f*k;
            trimTube(door,rung(t,-.635f),rung(t,-.254f),.014f,polished);
            if(close) trimTube(door,rung(t,-.594f),rung(t,-.295f),.016f,rubber);
        }
    }
    if(suv) {
        // Auxiliary driving lamps sit on brackets around the front rail.
        // These are passive reflector housings, separate from the low beams.
        for(int j:{-3,-1,1,3}) {
            Vec3 lens(j*.157f,g+2.084f,-.168f);
            int n=close?32:12;
            trimTube(body,lens-Z*.086f-Y*.113f,lens-Z*.050f,.019f,graphite);
            addCyl(body,lens-Z*.106f,lens-Z*.004f,.096f,carbon,n);
            sweepArc(lens,Z,X,Y,.088f,0,TWO_PI,n,.013f,.006f,polished,body);
            patch(body,n,close?5:2,Z,smokedLens,[&](float u,float v) {
                float a=TWO_PI*u;
                return lens+(X*std::cos(a)+Y*std::sin(a))*(v*.085f)+Z*(.018f*(1-v*v));
            });
            if(close) {
                for(int k=-4;k<=4;++k) {
                    float x=k*.016f;
                    float h=std::sqrt(.078f*.078f-x*x);
                    patch(body,1,8,Z,polished,[&](float u,float v){
                        float y=h*(2*v-1);
                        return lens+Vec3(x+.0018f*u,y,.019f-.018f*(x*x+y*y)/sq(.085f));
                    });
                }
                for(float y:{-.057f,.057f})
                    trimTube(body,lens+Vec3(-.073f,y,.016f),lens+Vec3(.073f,y,.016f),.004f,graphite);
            }
        }
    }
    if(kind==CarKind::BoxTruck) {
        // Folded aluminium corner sections and tie rails along the box.
        for(float side:{-1.f,1.f}) {
            Vec3 out=X*side;
            for(float z:{-3.045f,1.048f}) {
                float bottom=z>0?1.99f:.96f;
                pad(body,{side*1.065f,g+(bottom+2.908f)*.5f,z},
                    {.019f,(2.908f-bottom)*.5f,.059f},.013f,aluminium);
                if(close) for(float y=bottom+.061f;y<2.88f;y+=.169f)
                    disc(body,{side*1.085f,g+y,z},out,.007f,graphite,8);
            }
            for(float z:{-2.934f,-1.177f,.910f}) {
                Vec3 mount(side*1.073f,g+2.877f,z);
                pad(body,mount,{.014f,.035f,.072f},.011f,graphite);
                pad(body,mount+out*.015f,{.010f,.023f,.056f},.009f,amber);
            }
            for(float z:{-3.125f,1.130f}) {
                Vec3 mount(.915f*side,g+2.901f,z);
                pad(body,mount,{.085f,.036f,.019f},.014f,graphite);
                pad(body,mount+Z*(z<0?-.018f:.018f),{.074f,.024f,.014f},.010f,z<0?red:amber);
            }
            // The step is tied to the cab, ahead of the side guard.
            Vec3 foot(side*.929f,g+.380f,.833f);
            pad(body,foot,{.113f,.033f,.531f},.023f,graphite);
            trimTube(body,foot+out*.103f-Z*.487f,foot+out*.103f+Z*.487f,.017f,polished);
            if(close) for(int k=0;k<13;++k)
                addBox(body,foot+Vec3(0,.034f,.072f*(k-6)),{.084f,.004f,.011f},flat,aluminium);
        }
    }
}

void Design::plates() {
    Mesh& body=m.shell;
    Mesh& nose=m.panel[PanelFrontBumper];
    Mesh& tail=m.panel[PanelRearBumper];
    const bool classic=kind==CarKind::Hatchback;
    const bool truck=kind==CarKind::BoxTruck;
    // Keep each surround on the panel that carries it. The EV, sedan and
    // bus already have both registrations in the imported geometry.
    Mesh& boot=m.panel[PanelTrunk];
    if(classic) registration(boot,{0,g+.635f,-2.351f},Quat::rotX(.44f),.272f,.132f,286530,close);
    if(hot) registration(boot,{0,g+.807f,-2.291f},flat,.410f,.104f,618309,close);
    if(sport) registration(tail,{0,g+.544f,-2.147f},Quat::rotX(.37f),.396f,.109f,438201,close);
    if(muscle) registration(tail,{0,g+.494f,-2.598f},Quat::rotX(.24f),.326f,.130f,349580,close);
    if(rally) registration(tail,{0,g+.449f,-2.360f},flat,.411f,.131f,705191,close);
    if(kind==CarKind::Van)
        registration(boot,{.405f,g+.572f,-2.851f},Quat::rotX(.13f),.433f,.106f,927135,close);
    if(wagon) registration(boot,{0,g+.778f,-2.506f},Quat::rotX(.28f),.416f,.113f,810349,close);
    if(suv) registration(body,{.785f,g+.778f,-2.506f},flat,.245f,.119f,936312,close);
    if(truck) {
        registration(tail,{0,g+.649f,-2.738f},flat,.391f,.132f,214753,close);
        registration(nose,{0,g+.531f,3.123f},Quat::rotY(PI),.329f,.137f,214753,close);
    }
}
