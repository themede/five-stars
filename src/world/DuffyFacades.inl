// Surveyed Theatre District lots share their wall, shop and glass materials
// with TowerFacades. All coordinates here are in the game's street frame.
namespace mapped {

void roof(Batches& m,const duffy::Tier& t,bool last,int seed) {
    const Vec3 felt=Vec3(.167f,.181f,.186f)*(.74f+.12f*(seed%6));
    const float y=t.top;
    float area=0,cx=0,cz=0,w=0,d=0;
    duffy::strips(t,[&](float a,float b,float l0,float l1,float r0,float r1) {
        // Emit the entire polygon, including triangular ends of a cut.
        auto& mesh=m.masonry;
        const auto first=uint32_t(mesh.verts.size());
        for(Vec3 p:{Vec3(l0,y,a),Vec3(l1,y,b),Vec3(r1,y,b),Vec3(r0,y,a)}) {
            SimpleVertex v{};
            v.pos=p; v.nrm=up; v.col=felt;
            v.uv[0]=p.x; v.uv[1]=-p.z; v.tan[0]=v.tan[3]=127;
            mesh.verts.push_back(v);
        }
        if(r1-l1>.0001f) mesh.idx.insert(mesh.idx.end(),{first,first+1,first+2});
        if(r0-l0>.0001f) mesh.idx.insert(mesh.idx.end(),{first,first+2,first+3});
        const float left=std::max(l0,l1),right=std::min(r0,r1);
        if((b-a)*(right-left)>area && b-a>1.6f && right-left>1.65f) {
            area=(b-a)*(right-left);
            cx=(left+right)*.5f; cz=(a+b)*.5f;
            w=std::min(3.6f,(right-left)*.26f); d=std::min(2.36f,(b-a)*.292f);
        }
    });
    // Only on a rectangle entirely inside the final roof. Keep clear
    // of the notches and shared light wells between mid-block buildings.
    if(!last || area==0) return;
    // Perimeter::course takes absolute heights. Keep its centre at grade.
    const Vec3 at(cx,0,cz);
    w*=.72f+.09f*(seed%4);
    d*=.75f+.08f*((seed/4)%4);
    const float h=std::min(w*.85f,.50f+.25f*(seed%6));
    Perimeter plant{at,w,d,std::min(.13f,d*.15f),2};
    plant.course(m.masonry,y,y+h,0,granite*.65f);
    plant.course(m.iron,y+h-.084f,y+h+.04f,.052f,silver*.56f,true);
    for(int i=0;i<3;++i)
        plant.course(m.iron,y+h*(.17f+.2f*i),y+h*(.23f+.2f*i),.025f,rail);
    const int fans=std::min(1+(seed/17)%3,1+int(w));
    for(int j=0;j<fans;++j) {
        const float r=.51f*std::min(w/fans,d);
        Perimeter vent{at+Vec3(w*((2*j+1.f)/fans-1),0,0),r,r,r*.95f,3};
        vent.course(m.iron,y+h+.04f,y+h+.19f,0,rail,true);
        vent.course(m.iron,y+h+.18f,y+h+.23f,.02f,silver*.44f);
    }
}

// Street and Broadway returns take full lobbies. Side and courtyard
// elevations get windows only where there is space outside a bay.
bool street(Vec3 p,Vec3 n) {
    if(std::fabs(n.z)>.82f && p.z*n.z>7.85f) return true;
    if(std::fabs(n.x)<.72f) return false;
    return p.x*n.x>120 || (n.x>0 && p.x>-47 && p.x<0) ||
           (n.x<0 && p.x>0 && p.x<12.1f);
}

float obstruction(Vec3 p) {
    float h=0;
    for(const auto& lot:duffy::block()) {
        for(const auto& t:lot.tiers) {
            bool in=false;
            auto a=t.ring.back();
            for(auto b:t.ring) {
                if((a.z>p.z)!=(b.z>p.z) && p.x<a.x+(p.z-a.z)*(b.x-a.x)/(b.z-a.z)) in=!in;
                a=b;
            }
            if(in) h=std::max(h,t.top);
        }
    }
    return h;
}

void narrowShop(Batches& m,const Wall& wall,float half,int v,int& room) {
    if(half<.84f) {
        window(m,wall,0,1.97f,half*.93f,1.53f,++room,Store);
        return;
    }
    const float door=std::min(.57f,(half-.16f)*.53f);
    const float side=(v%2)?1.f:-1.f;
    const float x=side*(half-door-.10f);
    window(m,wall,x,1.24f,door,1.20f,++room,Cafe);
    for(float s:{-1.f,1.f})
        wall.box(m.iron,x+s*door,1.25f,.081f,.046f,1.25f,.073f,rail);
    wall.box(m.hardware,x-side*door*.69f,1.1f,.146f,.024f,.37f,.032f,brass);
    const float wing=half-door-.21f;
    if(wing>.19f) shop(m,wall,-side*(door+.075f),wing,v,room+1);
    room+=20;
    const int brand=v%6;
    const float w=2*half-.15f;
    const Vec3 center=wall.at(0,3.34f,.221f);
    wall.box(m.iron,0,3.34f,.123f,half,.43f,.085f,rail);
    const int print=shopPrint(m,center,brand);
    if(print>=0) paintedSign(m,center,wall.out,w,std::min(.77f,w/6),print,false);
    else signPanel(m.signs,center,wall.out,w,std::min(.77f,w/6),brand,6);
}

void building(Batches& m,const CityFacade& b,bool varied) {
    const auto& lot=duffy::block()[b.variant];
    const int v=lot.bin%10007;
    int room=967*(b.variant+202);
    const Facing finish=lot.finish;
    const bool glass=finish==Facing::Curtain || finish==Facing::Aluminium;
    const bool deco=finish==Facing::TerraCotta || finish==Facing::Granite;
    const bool loft=!deco && !glass;
    const bool faced=m.hasFronts && finish!=Facing::Curtain && (varied || int(finish)<5);
    const Vec3 trim=glass ? silver*.71f : finish==Facing::Granite ? Vec3(.177f,.16f,.138f) :
        finish==Facing::CastIron ? Vec3(.19f,.306f,.255f) : limestone*(.95f+.12f*(v%4));
    const Vec3 enamel=finish==Facing::Aluminium ? Vec3(.132f,.18f,.211f) : Vec3(.026f,.066f,.081f);
    const auto style=glass ? TowerPlan::Curtain : deco ? TowerPlan::Deco : TowerPlan::Loft;
    float base=0;
    for(const auto& t:lot.tiers) {
        const bool last=&t==&lot.tiers.back();
        const float top=t.top,bottom=base>0?base:TowerPlan::lobby;
        const int levels=std::max(1,int(std::round((top-bottom)/(glass?3.74f:deco?3.48f:3.18f))));
        const float step=(top-bottom)/levels;
        roof(m,t,last,v);
        auto prev=t.ring.back();
        for(auto next:t.ring) {
            const Vec3 a=prev.at(),c=next.at();
            prev=next;
            const Vec3 x=normalize(c-a),out=cross(x,up);
            const Wall wall{(a+c)*.5f,x,out};
            const float half=length(c-a)*.5f;
            const bool front=street(wall.origin,out);
            const float inset=glass?.025f:std::min(half*.18f,.245f);
            const int cols=std::max(1,int(std::round((half-inset)*2/(glass?1.69f:loft?2.27f:2.09f))));
            const float pitch=(half-inset)*2/cols;
            SimpleMeshData& mesh=faced ? m.fronts : glass ? m.fabric : loft ? m.brick : m.masonry;
            const Vec3 tint=glass?enamel:loft?Vec3(.32f,.146f,.082f):trim*.74f;
            quad(mesh,a+up*base,c+up*base,c+up*top,a+up*top,tint);
            if(faced) {
                const float code=(int(finish)+.1f+.8f*((v*37)%97)/96.f)/8;
                for(size_t j=mesh.verts.size()-4;j<mesh.verts.size();++j) {
                    auto& p=mesh.verts[j];
                    p.col=Vec3(code,dot(p.pos-wall.origin,x)/pitch+cols*.5f,(p.pos.y-bottom)/step);
                }
            }
            wall.box(m.masonry,0,top-.127f,.018f,half,.123f,.117f,trim);
            wall.box(m.iron,0,top+.02f,0,half,.034f,.155f,rail);
            if(!base && front) {
                if(half>3.12f) towerLobby(m,wall,half-.06f,true,false,style,v,room);
                else narrowShop(m,wall,half,v,room);
                wall.box(m.masonry,0,bottom-.11f,.107f,half,.105f,.18f,trim);
            }
            if(half<(glass?.16f:.52f)) continue;
            const bool ornate=front && loft && !base && half>1.07f;
            if(ornate) loftCornice(m,wall,half,top,bottom,trim);
            if(glass || deco || finish==Facing::CastIron || finish==Facing::Factory) {
                for(int j=0;j<=cols;++j) {
                    const float u=(j-cols*.5f)*pitch;
                    if(glass) {
                        wall.box(m.iron,u,(bottom+top)*.5f,.076f,.03f,(top-bottom)*.5f,.061f,silver*.51f);
                        if(j>0 && j<cols && j%3==1)
                            wall.box(m.hardware,u,(bottom+top)*.5f,.173f,.041f,(top-bottom)*.5f,.112f,silver);
                    } else {
                        pier(m.masonry,wall,u,bottom,top-.19f,std::min(.14f,pitch*.081f),
                             deco && j%2==0?.25f:.144f,trim);
                    }
                }
            }
            for(int j=0;j<cols;++j) {
                const float u=(j-(cols-1)*.5f)*pitch;
                const float clear=front?0:obstruction(wall.at(u,0,.69f));
                const float w=pitch*(glass?.488f:deco?.348f:.332f);
                for(int f=0;f<levels;++f) {
                    const float joint=bottom+f*step;
                    if(joint<clear-.22f) continue;
                    const bool arch=ornate && f==levels-1 && w<1.07f;
                    const float y=joint+step*.5f-(arch?.23f:0);
                    const float h=step*(glass?.407f:arch?.245f:deco?.332f:.312f);
                    window(m,wall,u,y,w,h,++room,glass?CurtainOffice:loft?Home:Office);
                    if(glass) {
                        face(m.fabric,wall.at(u,joint,.039f),x*(pitch*.5f),up*(step*.089f),enamel);
                        face(m.iron,wall.at(u,joint,.083f),x*(pitch*.5f),up*.034f,silver*.57f);
                        continue;
                    }
                    if(ornate && f<7) loftBay(m,wall,u,y,w,h,arch,v+f*13+j*5,trim);
                    if(arch) fanlight(m,wall,u,y+h,w,trim);
                    if(deco && f>0 && f<7 && front) spandrel(m,wall,u,joint-.14f,w);
                    face(m.iron,wall.at(u,y,.076f),x*.025f,up*h,rail);
                    face(m.iron,wall.at(u,y+h*.34f,.075f),x*w,up*.022f,rail);
                    if(front && y<27)
                        wall.box(m.masonry,u,y-h-.065f,.087f,w+.106f,.058f,.134f,trim);
                    else face(m.masonry,wall.at(u,y-h-.05f,.088f),x*(w+.091f),up*.05f,trim);
                }
            }
            if(ornate && half>4.2f && std::fabs(out.z)>.99f && v%3==1 && lot.bin!=1083727)
                fireStairs(m,wall,step,std::min(5,levels));
        }
        base=top;
    }
}
} // namespace mapped
