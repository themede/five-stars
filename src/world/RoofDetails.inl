// Roof equipment shares the building's local coordinates and roof level.
// Small two-sided leaf blades break up the silhouette of the darker inner
// foliage. Stagger the leaves on a spiral instead of repeating one tuft.
void leafSpray(SimpleMeshData& m,Vec3 center,float r,float h,int seed,int count) {
    for(int j=0;j<count;++j) {
        const float a=2.39996f*j+seed*1.71f,t=(j+.51f)/count;
        const Vec3 d=FlowerGeometry::dir(a),side=cross(up,d);
        const float reach=r*(.95f+.21f*std::sin(seed+j*7.32f)-.39f*t*t);
        const Vec3 root=center+up*(h*(t*1.23f-.88f))+d*(reach*.22f);
        const Vec3 end=root+d*(reach*1.22f)+up*(h*(.19f+.58f*t));
        const Vec3 mid=lerp(root,end,.56f)+up*(r*.139f),wide=side*(r*.337f);
        const Vec3 tint=lerp(Vec3(.031f,.101f,.021f),Vec3(.158f,.32f,.053f),t);
        quad(m,root,mid-wide,end,mid+wide,tint);
        quad(m,root,mid+wide,end,mid-wide,tint*.73f);
    }
}

void setback(Batches& m,const Wall& w,float half,float h,float depth,int seed) {
    if (depth<1.12f || half<1.75f) return;
    auto& d=m.details(w.origin);
    const int n=std::max(2,int(half*1.48f));
    w.box(m.masonry,0,h+.092f,-.11f,half,.097f,.17f,granite);
    for(float height : {.24f,.62f,1.078f})
        w.box(d,0,h+height,-.084f,half,.022f,.025f,rail);
    for(int i=0;i<=n;++i)
        w.box(d,(2.f*i/n-1)*(half-.026f),h+.619f,-.084f,.026f,.474f,.028f,rail);
    if(depth<1.44f || half<3.f) return;
    const int boxes=std::max(1,int(half*.53f));
    for(int i=0;i<boxes;++i) {
        const float x=(i*2+1-boxes)*half/boxes;
        const float r=std::min(1.351f,half/boxes-.32f);
        for(int j=0;j<3;++j)
            w.box(d,x,h+.106f+.163f*j,-.687f,r,.075f,.321f,walnut*(1.46f-.18f*j));
        w.box(d,x,h+.522f,-.687f,r-.031f,.024f,.295f,Vec3(.044f,.028f,.013f));
        for(int j=-3;j<=3;++j) {
            const float height=.354f+.039f*((seed+4*j+13*i)%8);
            const Vec3 p=w.at(x+r*j*.254f,h+.54f+height*.66f,-.679f+std::sin(j*8.f)*.077f);
            const Vec3 leaves(.063f,.153f,.043f);
            FlowerGeometry::oval(d,p,up,.287f,height*.829f,leaves*(height*1.44f),7);
            leafSpray(d,p,.32f,height,seed+5*i+j,19);
        }
    }
}

void condenser(Batches& m,const Wall& w) {
    auto& d=m.details(w.origin);
    const Vec3 paint(.418f,.436f,.397f), grille(.038f,.051f,.049f);
    w.box(d,0,.12f,0,1.43f,.09f,.783f,rail);
    w.box(d,0,.604f,0,1.373f,.427f,.702f,paint);
    w.box(d,0,1.044f,0,1.399f,.036f,.744f,paint*1.19f);
    for(float s : {-1.f,1.f}) {
        w.box(d,0,.624f,.71f*s,1.271f,.306f,.023f,grille);
        for(int k=-4;k<=4;++k)
            face(d,w.at(0,.621f+.063f*k,.74f*s),w.right*(1.268f*s),up*.013f,paint);
        const Vec3 p=w.at(.668f*s,1.111f,0);
        tube(d,p-up*.048f,p,.56f,grille,20);
        tube(d,p,p+up*.07f,.106f,paint,10);
        for(int j=0;j<7;++j) {
            const float a=TWO_PI*j/7;
            Vec3 x=w.right*std::cos(a)+w.out*std::sin(a), z=cross(x,up);
            quad(d,p+x*.071f+up*.014f,p+x*.421f+z*.235f+up*.024f,
                   p+x*.517f+z*.087f+up*.044f,p+x*.105f-z*.054f+up*.025f,paint*.58f);
        }
        for(int j=-3;j<=3;++j) {
            const float z=j*.138f;
            const float span=std::sqrt(.2916f-z*z);
            face(d,p+up*.086f+w.out*z,w.right*span,-w.out*.011f,rail);
        }
        for(float x : {-.26f,.26f})
            face(d,p+up*.088f+w.right*x,w.right*.011f,-w.out*.469f,rail);
    }
    w.box(d,1.87f,.524f,0,.503f,.19f,.376f,silver);
    w.box(d,2.36f,.373f,0,.235f,.35f,.376f,silver*.88f);
    for(float x : {1.54f,2.07f,2.39f})
        w.box(d,x,.547f,0,.024f,.19f,.39f,rail);
}

void roofServices(Batches& m, Vec3 center,const TowerPlan& plan,int seed) {
    const auto& top=plan.tiers[plan.count-1];
    const Vec3 roof=center+up*(top.top+TowerPlan::parapet);
    const Vec3 x(1,0,0),z(0,0,1);
    const Wall w{roof,x,z};
    auto& d=m.details(center);
    const float hx=top.hx,hz=top.hz;
    // Perimeter flashing around the membrane in DistrictFinish.
    for(float s : {-1.f,1.f}) {
        w.box(d,0,.107f,(hz-.34f)*s,hx-1.41f,.127f,.094f,granite);
        w.box(d,(hx-.34f)*s,.107f,0,.094f,.127f,hz-1.41f,granite);
    }
    if (plan.plantHeight>0) {
        const float h=plan.plantHeight;
        for (Vec3 n : {x,-x,z,-z}) {
            const float side=n.x ? hz*.68f : hx*.66f;
            const Wall wall{roof+n*(n.x ? hx*.66f : hz*.68f),cross(up,n),n};
            // Service door and intake vents sit clear of the existing upper louvres.
            const float u=-side*.52f;
            wall.box(d,u,1.12f,.061f,.643f,1.12f,.077f,rail);
            wall.box(d,u,1.094f,.144f,.55f,1.059f,.019f,Vec3(.146f,.226f,.241f));
            wall.box(d,u-.378f,1.04f,.192f,.117f,.019f,.05f,silver);
            wall.box(d,u,2.272f,.21f,.784f,.067f,.26f,silver*.7f);
            const float ground=std::min(2.16f,(h-1.36f)*.46f);
            const float half=std::max(.37f,side*.354f);
            wall.box(d,side*.38f,ground,.065f,half,.673f,.086f,rail);
            for(int j=-5;j<=5;++j)
                wall.box(d,side*.38f,ground+.11f*j,.162f,half-.056f,.027f,.049f,silver*.71f);
            if(n.x && h>4.f) {
                for(float s : {-1.f,1.f})
                    wall.box(d,.289f*s,h*.5f+.631f,.347f,.033f,h*.5f+.296f,.033f,rail);
                for(float y=.416f;y<h+.91f;y+=.353f) wall.box(d,0,y,.35f,.281f,.021f,.027f,silver);
                for(float y=.45f;y<h;y+=1.49f) wall.box(d,0,y,.166f,.089f,.039f,.184f,rail);
            }
        }
        if(hx>7.f && hz>5.61f)
            for(float s : {-1.f,1.f})
                condenser(m,Wall{roof+up*(h+.031f)+z*(s*(hz*.68f-1.056f)),x,z});
    } else if (plan.lanternRise==0 && hx>5.8f && hz>5.81f) {
        for (float s : {-1.f,1.f}) {
            condenser(m,Wall{roof-z*(hz-.256f-1.67f)+x*(s*hx*.48f),x,z});
            const Vec3 base=w.at(s*(hx-2.25f),0,hz-2.17f);
            const float h=1.526f+.252f*(seed%4);
            solid(m.brick,base+up*(h*.5f),x*1.264f,up*(h*.5f),z*.384f,Vec3(.277f,.089f,.041f));
            solid(d,base+up*h,x*1.356f,up*.082f,z*.46f,limestone);
            for(int i=-1;i<=1;++i) {
                const Vec3 p=base+x*(.739f*i)+up*h;
                turned(d,p,Vec3(.386f,.123f,.066f),{{0,.237f},{.355f,.184f},{.389f,.219f},
                     {.497f,.214f},{.497f,.159f},{.306f,.159f}},12);
                tube(d,p+up*.143f,p+up*.323f,.168f,Vec3(.018f),10);
            }
        }
    }
}
