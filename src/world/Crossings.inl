// Road space uses metres. The strips end short of each crosswalk so that
// approaching from the pavement never puts a raised edge under a crossing.
void stripFace(SimpleMeshData& m,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 color) {
    const Vec3 t=normalize(b-a),n=normalize(cross(t,d-a));
    const auto k=uint32_t(m.verts.size());
    for (Vec3 p : {a,b,c,d}) {
        SimpleVertex v{};
        v.pos=p; v.nrm=n; v.col=color;
        v.tan[0]=int8_t(t.x*127); v.tan[1]=int8_t(t.y*127); v.tan[2]=int8_t(t.z*127); v.tan[3]=127;
        v.uv[0]=dot(p,t); v.uv[1]=dot(p,cross(n,t));
        m.verts.push_back(v);
    }
    m.idx.insert(m.idx.end(),{k,k+1,k+2,k,k+2,k+3});
}

void streetEdges(SimpleMeshData& m,const RoadLink& l,Vec3 a,Vec3 b,float reach) {
    const Vec3 up(0,1,0);
    const float len=lengthXZ(b-a)-2*reach;
    if(len<1.f) return;
    for(float s : {-1.f,1.f}) {
        const Vec3 out=l.right*s, along=cross(out,up);
        const Vec3 mid=(a+b)*.5f+out*l.halfWidth();
        const Vec3 origin=mid-along*(len*.5f);
        auto p=[&](float u,float r,float h){return origin+along*u+out*r+up*h;};
        const int count=std::max(2,int(len/1.32f));
        const float pitch=len/count;
        // A dark expansion joint separates the poured gutter from the asphalt.
        stripFace(m,p(0,-.153f,.022f),p(len,-.153f,.022f),p(len,.008f,.022f),p(0,.008f,.022f),Vec3(.058f,.055f,.05f));
        for (int i=0;i<count;++i) {
            const float x=i*pitch+.006f,y=x+pitch-.012f;
            const Vec3 stone=Vec3(.279f,.266f,.244f)*(.85f+.06f*((i*3+count)%5));
            const float lo=i==0?.024f:.079f, hi=i+1==count?.024f:.079f;
            stripFace(m,p(x,-.126f,.024f),p(y,-.126f,.024f),p(y,0,.024f),p(x,0,.024f),stone*.51f);
            stripFace(m,p(x,0,.01f),p(y,0,.01f),p(y,0,hi),p(x,0,lo),stone*.63f);
            stripFace(m,p(x,0,lo),p(y,0,hi),p(y,.024f,hi+.018f),p(x,.024f,lo+.018f),stone*1.24f);
            stripFace(m,p(x,.024f,lo+.018f),p(y,.024f,hi+.018f),p(y,.184f,hi+.018f),p(x,.184f,lo+.018f),stone);
            stripFace(m,p(x,.184f,lo+.018f),p(y,.184f,hi+.018f),p(y,.42f,.011f),p(x,.42f,.011f),stone*.89f);
        }
        // Truncated domes sit on the flush landing, wholly outside the lane.
        for(float x : {-.48f*reach,len+.48f*reach}) {
            const float h=.43f*reach;
            stripFace(m,p(x-h,.045f,.026f),p(x+h,.045f,.026f),p(x+h,.598f,.026f),p(x-h,.598f,.026f),Vec3(.55f,.255f,.031f));
            for (int j=-6;j<=6;++j) for(int k=0;k<6;++k) {
                float u=x+j*h/6.7f,r=.098f+.089f*k;
                stripFace(m,p(u-.019f,r-.021f,.027f),p(u+.019f,r-.021f,.027f),
                            p(u+.019f,r+.016f,.036f),p(u-.019f,r+.016f,.036f),Vec3(.92f,.49f,.052f));
            }
        }
    }
}

void lampPost(SimpleMeshData& m, Vec3 paint, Vec3 yellow) {
    const float h[]={0,.07f,.11f,.48f,.55f,.58f,.65f,2.8f,2.86f,3.02f};
    const float r[]={.172f,.172f,.132f,.106f,.124f,.124f,.071f,.054f,.085f,.085f};
    for(int i=0;i<12;++i) {
        auto pt=[&](int j,int k){
            const float a=TWO_PI*j/12;
            return Vec3(r[k]*std::sin(a),h[k],r[k]*std::cos(a));
        };
        for(int k=0;k<9;++k) stripFace(m,pt(i,k),pt(i+1,k),pt(i+1,k+1),pt(i,k+1),paint);
    }
    for(float y : {3.365f,3.735f}) signalBox(m,{0,y,0},{.24f,.018f,.153f},paint);
    for(float s : {-1.f,1.f}) {
        signalBox(m,{s*.23f,3.55f,-.084f},{.017f,.58f,.03f},yellow*.7f);
        for(int i=-1;i<=1;++i)
            signalBox(m,{s*.204f,3.55f+i*.37f,.149f},{.014f,.045f,.018f},paint);
    }
}

void visor(SimpleMeshData& m,float y,Vec3 black,Vec3 ochre) {
    auto p=[&](int j,float r,bool end){
        const float a=(j-6)*PI/10;
        return Vec3(std::sin(a)*r,y+std::cos(a)*r,end?.271f+.115f*std::cos(a):.172f);
    };
    for(int j=0;j<12;++j) {
        stripFace(m,p(j,.166f,false),p(j,.166f,true),p(j+1,.166f,true),p(j+1,.166f,false),ochre);
        stripFace(m,p(j,.155f,true),p(j,.155f,false),p(j+1,.155f,false),p(j+1,.155f,true),black);
        stripFace(m,p(j,.166f,true),p(j,.155f,true),p(j+1,.155f,true),p(j+1,.166f,true),black);
    }
}

void pedestrianLight(SimpleMeshData& m,SimpleMeshData& walk,SimpleMeshData& wait) {
    // Same state as the signal facing along the parallel crossing.
    signalBox(m,{.27f,2.29f,0},{.27f,.255f,.102f},Vec3(.073f,.082f,.084f));
    signalBox(m,{.27f,2.29f,.101f},{.241f,.226f,.014f},Vec3(.006f));
    signalBox(m,{.27f,2.55f,.095f},{.276f,.012f,.157f},Vec3(.07f));
    auto stroke=[](SimpleMeshData& dst,float x,float y,float a,float b,float width) {
        const Vec3 p(.27f+x,2.29f+y,.119f),q(.27f+a,2.29f+b,.119f);
        const Vec3 side=normalize(Vec3(b-y,x-a,0))*width;
        stripFace(dst,p-side,p+side,q+side,q-side,Vec3(1));
    };
    signalDisc(walk,{.246f,2.437f,.119f},.037f,Vec3(1));
    stroke(walk,-.021f,.082f,.014f,-.035f,.037f);
    for(float s : {-1.f,1.f}) {
        stroke(walk,-.015f,.07f,s*.114f,.017f,.016f);
        stroke(walk,.008f,-.021f,s*.093f,-.168f,.022f);
    }
    stroke(wait,0,-.128f,0,.036f,.089f);
    stroke(wait,-.064f,-.061f,-.142f,.046f,.019f);
    for(int j=-1;j<=2;++j)
        stroke(wait,(j-.5f)*.047f,.029f,(j-.5f)*.047f,.174f-.019f*std::abs(j),.017f);
}
