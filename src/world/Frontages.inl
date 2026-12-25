// Street-facing fittings are built in the facade's own coordinate system.
// All dimensions are in metres. The existing doors and windows are the backing.
void addressPlate(SimpleMeshData& mesh,const Wall& w,int number) {
    const Vec3 gilt(.81f,.49f,.16f);
    w.box(mesh,0,3.483f,.214f,.492f,.197f,.019f,Vec3(.024f,.036f,.037f));
    const int glyph[]={63,6,91,79,102,109,125,7,127,111};
    const float px[]={0,-1,-1,0,1,1,0},py[]={2,1,-1,-2,-1,1,0};
    for (int j=-1;j<=1;++j) {
        const int code=glyph[number%10];
        number/=10;
        for (int i=0;i<7;++i) if (code&(1<<i)) {
            const float x=.226f*j+.054f*px[i],y=3.483f+.056f*py[i];
            face(mesh,w.at(x,y,.235f),w.right*(px[i]?.012f:.053f),up*(px[i]?.052f:.011f),gilt);
        }
    }
}

void shopTrim(Batches& m,const Wall& w,float x,float half,int panes,Vec3 paint,int brand) {
    auto& d=m.details(w.origin);
    const Vec3 trim=brand==2||brand==0 ? Vec3(.47f,.285f,.094f) : silver*.65f;
    const float pane=half/panes;
    // Panelled stall risers, cast transom rails and inset opening lights.
    w.box(d,x,.209f,.202f,half,.169f,.025f,paint*.74f);
    for(int i=0;i<panes;++i) {
        const float u=x+(2*i+1-panes)*pane;
        w.box(d,u,.21f,.226f,pane-.056f,.119f,.012f,trim*.69f);
        face(d,w.at(u,.21f,.241f),w.right*(pane-.078f),up*.098f,paint);
        face(d,w.at(u,1.98f,.068f),w.right*(pane-.037f),up*.018f,trim);
        for (int j=-1;j<=1;++j)
            face(d,w.at(u+j*pane*.51f,2.251f,.118f),w.right*.012f,up*.148f,trim);
    }
    w.box(d,x,.413f,.147f,half+.055f,.028f,.117f,trim);
    for(float s : {-1.f,1.f})
        w.box(d,x+s*half,1.527f,.086f,.058f,1.194f,.076f,paint);
}

// Match permanent locations, so an unrelated change in mesh order cannot
// reassign a shop to a neighbouring building or a different type of window.
int shopPrint(const Batches& m,Vec3 centre,int brand) {
    if (!m.hasLocalSigns) return -1;
    struct Address { int x,z,brand; };
    static constexpr Address catalogue[]={
#include "ShopLocations.inl"
    };
    static_assert(sizeof(catalogue)/sizeof(Address)==100);
    for (int i=0;i<100;++i) {
        const auto& a=catalogue[i];
        if (a.brand==brand && std::abs(centre.x*100-a.x)<1 && std::abs(centre.z*100-a.z)<1) return i;
    }
    return -1;
}

void paintedSign(Batches& m,Vec3 p,Vec3 normal,float w,float h,int slot,bool blade) {
    // Each 1152 x 176 cell contains a 960 x 160 sign and its 160 x 160
    // badge. Eight pixels of edge bleed protect each face at distance.
    auto& mesh=m.localSigns;
    const size_t start=mesh.verts.size();
    face(mesh,p,-cross(up,normal)*(w*.5f),-up*(h*.5f),Vec3(1));
    const float x=(slot%5)*1152.f+(blade?984.f:8.f);
    const float y=(slot/5)*176.f+8.f;
    for (int j=0;j<4;++j) {
        auto& v=mesh.verts[start+j];
        v.uv[0]=(x+((j==1||j==2)?(blade?159.5f:959.5f):.5f))/5760.f;
        v.uv[1]=(y+(j>=2?159.5f:.5f))/3520.f;
    }
}

void shopAwning(Batches& m,const Wall& w,float x,Vec3 canvas,int brand,float reach,int panels,float strip,int print) {
    const float half=panels*strip;
    const bool solidColor=brand==0||brand==2||brand==5;
    auto& d=m.details(w.origin);
    auto at=[&](float u,int k) {
        const float t=k/3.f;
        return w.at(u,2.74f-.435f*t+.084f*std::sin(t*PI),reach*t);
    };
    for (int i=0;i<panels;++i) {
        const float u=x+(2*i-panels)*strip;
        const Vec3 color=solidColor ? canvas*(i%2?1.f:.91f) : i%2?cream*.83f:canvas;
        for(int j=0;j<3;++j) {
            const Vec3 a=at(u,j),b=at(u+2*strip,j),c=at(u+2*strip,j+1),e=at(u,j+1);
            quad(m.fabric,a,e,c,b,color);
            quad(m.fabric,b,c,e,a,color*.73f);
        }
        const Vec3 a=at(u,3),b=at(u+2*strip,3);
        for(int j=0;j<4;++j) {
            auto hem=[&](int k) {
                return lerp(a,b,k*.25f)-up*(.142f+.066f*std::sin(k*PI*.25f));
            };
            Vec3 p=lerp(a,b,j*.25f),q=lerp(a,b,(j+1)*.25f);
            quad(m.fabric,hem(j),hem(j+1),q,p,color);
            quad(m.fabric,hem(j+1),hem(j),p,q,color*.71f);
            quad(d,hem(j)+w.out*.004f,hem(j+1)+w.out*.004f,
                 hem(j+1)+up*.014f+w.out*.004f,hem(j)+up*.014f+w.out*.004f,cream);
        }
    }
    for(float s : {-1.f,1.f}) {
        const float u=x+(half-.045f)*s;
        for(int j=0;j<3;++j) tube(d,at(u,j)-up*.022f,at(u,j+1)-up*.022f,.019f,rail,5);
        tube(d,w.at(u,1.875f,.139f),at(u,3)-up*.025f,.018f,rail,6);
    }
    // A projecting, double-sided enamel sign uses a square emblem cut from
    // the same printed strip as the fascia. No sign projects into the subway.
    if (reach<.92f || half<1.6f) return;
    const float u=x+std::copysign(half-.43f,x);
    const Wall blade{w.at(u,3.294f,1.104f),-w.out,w.right};
    w.box(d,u,3.759f,.864f,.029f,.034f,.756f,rail);
    blade.box(d,0,0,0,.369f,.339f,.041f,canvas*.66f);
    for(float s : {-1.f,1.f}) {
        blade.box(d,.242f*s,.405f,0,.019f,.102f,.022f,rail);
        if (print>=0) {
            paintedSign(m,blade.at(0,0,.044f*s),w.right*s,.671f,.612f,print,true);
            continue;
        }
        const size_t start=m.signs.verts.size();
        signPanel(m.signs,blade.at(0,0,.044f*s),w.right*s,.671f,.612f,brand,6);
        for (int j=0;j<4;++j) {
            auto& v=m.signs.verts[start+j];
            const float left[]={.789f,.896f,.834f,.772f,.838f,.762f};
            v.uv[0]=left[brand]+(.991f-left[brand])*v.uv[0];
        }
    }
}

void signLights(Batches& m,const Wall& w,float x,float width) {
    auto& d=m.details(w.origin);
    for(float s : {-1.f,1.f}) {
        float u=x+s*width*.302f;
        bentRail(d,w,u,.017f,rail,{w.at(0,3.926f,.11f),w.at(0,4.014f,.424f),
                 w.at(0,4.002f,.53f),w.at(0,3.978f,.61f),w.at(0,3.9f,.658f)});
        const Vec3 base=w.at(u,3.804f,.658f);
        turned(d,base,rail,{{.006f,.137f},{.045f,.129f},{.093f,.035f},{.121f,.028f}},8);
        tube(m.lenses,base,base+up*.009f,.119f,Vec3(.95f,.71f,.38f),8);
    }
}

void entrance(Batches& m,const Wall& w,int id,TowerPlan::Style style,int& room) {
    const bool modern=style==TowerPlan::Curtain;
    const Vec3 metal=modern ? silver : Vec3(.53f,.306f,.094f);
    const Vec3 enamel=style==TowerPlan::Theatre ? Vec3(.21f,.012f,.024f) :
                      modern ? Vec3(.083f,.13f,.157f) : Vec3(.032f,.063f,.065f);
    auto& d=m.details(w.origin);
    // Tall inset glass, a lower solid kick plate and a narrow top light.
    const Wall inset{w.origin+w.out*.074f,w.right,w.out};
    for(float s : {-1.f,1.f}) {
        const float x=s*.62f;
        w.box(d,x,1.587f,.077f,.553f,.994f,.019f,enamel);
        window(m,inset,x,1.59f,.487f,.91f,++room,Office);
        w.box(d,x,.239f,.078f,.551f,.146f,.015f,metal*.76f);
        w.box(d,x,2.253f,.119f,.495f,.026f,.018f,metal);
        for(float j : {-1.f,1.f}) {
            w.box(d,x+j*.509f,1.59f,.115f,.018f,.944f,.017f,metal);
            w.box(d,x+j*.193f,2.389f,.116f,.01f,.117f,.014f,metal);
        }
        const Vec3 handle=w.at(s*.179f,1.34f,.21f);
        tube(d,handle-up*.398f,handle+up*.398f,.024f,metal);
        for(float t : {-1.f,1.f}) {
            const Vec3 base=handle+up*(.315f*t);
            tube(d,base-w.out*.119f,base,.019f,metal);
        }
        // A warm, caged sconce on each stone jamb.
        const Vec3 lamp=w.at(s*1.445f,1.97f,.395f);
        w.box(d,s*1.445f,1.97f,.318f,.131f,.446f,.036f,enamel);
        tube(m.lenses,lamp-up*.313f,lamp+up*.313f,.083f,Vec3(.95f,.66f,.29f),10);
        w.box(d,s*1.43f,.271f,.17f,.222f,.247f,.177f,granite);
        for(float end : {-1.f,1.f}) {
            const Vec3 cap=lamp+up*(end*.334f);
            tube(d,cap-up*.033f,cap+up*.033f,.112f,metal,10);
        }
        for(float u : {-.068f,.068f}) w.box(d,s*1.445f+u,1.97f,.46f,.009f,.325f,.009f,enamel);
        // Suspended canopy, anchored above the lintel.
        const Vec3 a=w.at(s*1.564f,3.171f,1.438f), b=w.at(s*1.564f,4.012f,.296f);
        tube(d,a,b,.018f,metal);
        tube(d,lerp(a,b,.22f),lerp(a,b,.42f),.033f,rail);
        w.box(d,s*1.564f,3.971f,.323f,.068f,.084f,.028f,metal);
        w.box(d,s*1.747f,3.035f,.8f,.025f,.077f,.814f,metal);
        w.box(m.lenses,s*1.21f,2.973f,.96f,.031f,.007f,.496f,Vec3(.83f,.57f,.31f));
    }
    w.box(d,0,2.814f,.09f,1.214f,.138f,.026f,enamel);
    for(int i=-5;i<=5;++i)
        w.box(m.lenses,i*.21f,2.809f,.118f,.091f,.085f,.004f,Vec3(.45f,.28f,.13f));
    w.box(d,0,3.565f,.085f,1.255f,.374f,.095f,enamel);
    for(float s : {-1.f,1.f}) for(int i=0;i<3;++i)
        w.box(d,s*.834f,3.38f+.107f*i,.187f,.304f-.049f*i,.016f,.021f,metal);
    addressPlate(d,w,100+(id*13)%897);
    w.box(d,0,.027f,.364f,1.239f,.025f,.286f,granite*.46f);
    for(int i=-6;i<=6;++i)
        face(d,w.at(0,.053f,.364f+i*.038f),w.right*1.13f,-w.out*.008f,rail);
}
