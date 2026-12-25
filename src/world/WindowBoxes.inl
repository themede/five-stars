// Window planters are part of the existing street-detail blocks. Each leaf
// and floret has its own local surface coordinates, including the underside.
struct WindowBox {
    SimpleMeshData& mesh;
    Wall w;
    uint32_t state;
    bool coarse=false;
    enum Surface { Leaf, Petal, Clay, Soil, Sill };
    float pick(float a,float b) {
        state=state*1664525u+1013904223u;
        return lerpf(a,b,float(state>>8)/16777216.f);
    }
    // A negative blue value is a vertex tag for the untextured detail batch.
    // VSMain restores the colour before any lighting or reflection capture.
    static Vec3 tagged(Vec3 color,Surface type) {
        color.z-=16.f+2.f*int(type);
        return color;
    }
    void node(Vec3 p,Vec3 n,Vec3 x,Vec3 col,float u,float v,Surface type) {
        FlowerGeometry::point(mesh,p,n,x,tagged(col,type),u,v);
        FlowerGeometry::point(mesh,p,-n,x,tagged(col*.83f,type),u,v,-1);
    }
    void fan(uint32_t first,int count) {
        for(int k=0;k<count;++k) {
            uint32_t a=first+2+2*k,b=first+2+2*((k+1)%count);
            mesh.idx.insert(mesh.idx.end(),{first,a,b,first+1,b+1,a+1});
        }
    }
    void blade(Vec3 p,Vec3 normal,float r,float angle,bool ivy) {
        Vec3 h=normalize(cross(up,normal));
        Vec3 x=h*std::cos(angle)+cross(normal,h)*std::sin(angle), y=cross(normal,x);
        const Vec3 col=lerp(Vec3(.017f,.076f,.014f),Vec3(.105f,.286f,.051f),pick(.02f,.94f));
        const auto start=uint32_t(mesh.verts.size());
        node(p,normal,x,col*.86f,0,0,Leaf);
        const int count=coarse?7:ivy?16:32;
        const float curl=pick(-.33f,.18f);
        for(int k=0;k<count;++k) {
            const float a=TWO_PI*k/count;
            const float scallop=(ivy?.82f+.21f*std::cos(5*a-PI*.5f):
                .948f+.063f*std::cos(7*a)+.023f*std::sin(15*a+angle));
            const float u=std::cos(a)*scallop,v=std::sin(a)*scallop;
            // Pull the basal notch along the radius, preserving the angular
            // order of the rim vertices even on a steeply curled leaf.
            const float notch=1-.49f*smoothstep01(saturate((-std::sin(a)-.78f)*4.55f));
            const Vec3 dir=(x*u+y*v)*notch;
            const float fold=notch*(.14f*std::abs(u)+curl*v*v+.066f*std::sin(4*a+angle));
            node(p+(dir+normal*fold)*r,normalize(normal-dir*(fold*1.8f)),x,
                 col*(1.06f+.18f*v+.09f*std::cos(7*a)),u*notch,v*notch,Leaf);
        }
        fan(start,count);
    }
    void floret(Vec3 hub,Vec3 n,float r,Vec3 tint) {
        const Vec3 axis=normalize(cross(up,n)), vertical=cross(n,axis);
        const float phase=pick(0,PI);
        if(coarse) {
            // Preserve the random sequence and hence the pose of every stem.
            for(int i=0;i<10;++i) pick(0,1);
            const auto start=uint32_t(mesh.verts.size());
            node(hub,n,axis,tint,0,0,Petal);
            for(int k=0;k<5;++k) {
                const float a=phase+TWO_PI*k/5;
                node(hub+(axis*std::cos(a)+vertical*std::sin(a)+n*.22f)*r,
                     n,axis,tint,std::cos(a),.81f,Petal);
            }
            fan(start,5);
            return;
        }
        for(int k=0;k<5;++k) {
            const float a=phase+k*TWO_PI/5;
            const Vec3 out=axis*std::cos(a)+vertical*std::sin(a), side=cross(n,out);
            const Vec3 col=tint*pick(.82f,1.14f);
            const float s=r*pick(.84f,1.08f);
            const auto first=uint32_t(mesh.verts.size());
            node(hub+out*(.56f*s)+n*(.095f*s),n,out,col,0,.56f,Petal);
            // Narrow throat, rolled outer edge and shallow notch at the tip.
            static constexpr float contour[][2]={{0,0},{.42f,-.33f},{.81f,-.414f},
                {1.03f,-.19f},{.95f,.016f},{1.01f,.26f},{.74f,.432f},{.36f,.26f}};
            for(auto& pt:contour) {
                float t=pt[0],b=pt[1];
                Vec3 pos=hub+(out*t+side*b+n*(t*t*.26f+b*b*.58f))*s;
                Vec3 normal=normalize(n-out*(t*.46f)-side*(b*.93f));
                node(pos,normal,out,lerp(Vec3(.41f,.009f,.048f),col,saturate(t*1.7f))+
                     Vec3(.12f,.058f,.033f)*(t*t),b,t,Petal);
            }
            fan(first,8);
        }
        FlowerGeometry::oval(mesh,hub+n*.003f,n,.0038f,.004f,Vec3(1.13f,.59f,.149f),5);
    }
    void flowers(Vec3 root,float size) {
        const Vec3 stem(.093f,.232f,.039f);
        const Vec3 bend=root+up*(size*.55f)+w.right*pick(-.04f,.04f);
        const Vec3 head=root+up*size+w.right*pick(-.059f,.059f)+w.out*pick(.008f,.069f);
        tube(mesh,root,bend,.0042f,stem,5);
        tube(mesh,bend,head,.0034f,stem*1.22f,5);
        const Vec3 faceN=normalize(w.out+up*pick(.14f,.95f)+w.right*pick(-.55f,.55f));
        const Vec3 side=normalize(cross(up,faceN)),rise=cross(faceN,side);
        const Vec3 coral=lerp(Vec3(.784f,.008f,.052f),Vec3(1.06f,.153f,.285f),pick(.05f,.98f));
        const float spin=pick(-PI,PI);
        for(int k=0;k<8;++k) {
            float a=spin+2.39996f*k;
            const Vec3 radial=side*std::sin(a)+rise*std::cos(a);
            const Vec3 direction=normalize(faceN*(1-.117f*k)+radial*(.17f+.122f*k));
            const Vec3 pos=head+direction*pick(.033f,.047f);
            if(!coarse)tube(mesh,head,pos,.0019f,stem*1.19f,3);
            if(k>=6) {
                if(coarse) continue;
                FlowerGeometry::oval(mesh,pos,direction,.008f,.013f,coral*.86f,5);
                FlowerGeometry::oval(mesh,pos-direction*.009f,direction,.006f,.009f,stem,4);
            } else floret(pos,direction,pick(.020f,.033f),coral);
        }
    }
    static void model(SimpleMeshData& m,uint32_t variant,bool low) {
        const Wall local{Vec3(0),Vec3(1,0,0),Vec3(0,0,1)};
        WindowBox plant{m,local,variant*7993u+179u,low};
        plant.grow(.66f);
    }
    void build(Batches& batches,float half) {
        // A tapered open pot with a flared rim. All profile distances in metres.
        const float depth=.152f;
        // Single cast sill with a bevel and drip edge under the projecting lip.
        const float span=half/.81f+.109f;
        const Vec3 stone(.416f,.382f,.322f);
        w.box(mesh,0,-.056f,-.077f,span,.056f,.144f,tagged(stone*.83f,Sill));
        w.box(mesh,0,-.021f,-.071f,span+.008f,.018f,.153f,tagged(stone,Sill));
        w.slope(mesh,0,-.006f,.075f,-.012f,.084f,span+.007f,.003f,tagged(stone*1.1f,Sill));
        w.box(mesh,0,-.104f,.062f,span,.01f,.014f,tagged(stone*.69f,Sill));
        const Vec3 clay=lerp(Vec3(.327f,.091f,.037f),Vec3(.526f,.197f,.087f),pick(0,1));
        static constexpr float rim[][3]={{.012f,-.025f,.55f},{.025f,-.017f,.81f},
            {.137f,0,1.f},{.149f,0,.72f},{.153f,.018f,.79f},{.159f,.026f,1.04f},
            {.188f,.026f,1.11f},{.196f,.018f,1.26f},{.196f,-.013f,.84f},{.158f,-.015f,.48f}};
        for(int i=0;i<9;++i) {
            auto corner=[&](int j,int sign,int side){
                const float b=rim[j][1];
                return w.at(sign*(half+b),rim[j][0],side*(depth+b));
            };
            for(int s:{-1,1}) {
                const Vec3 tint=tagged(clay*rim[i][2],Clay);
                quad(mesh,corner(i,-s,s),corner(i,s,s),corner(i+1,s,s),corner(i+1,-s,s),tint);
                quad(mesh,corner(i,s,s),corner(i,s,-s),corner(i+1,s,-s),corner(i+1,s,s),tint);
            }
        }
        face(mesh,w.at(0,.166f,0),w.right*(half-.009f),-w.out*.143f,tagged(Vec3(.064f,.034f,.016f),Soil));
        for(int i=0;i<38;++i) {
            float r=pick(.003f,.012f);
            const Vec3 c=w.at(pick(-half+.038f,half-.038f),.167f,pick(-.122f,.122f));
            FlowerGeometry::oval(mesh,c,up,r,r*.64f,i%7?Vec3(.116f,.051f,.018f):Vec3(.463f,.394f,.293f),4);
        }
        // Patinated supports under the projection, with two front rivets.
        for(float s:{-.74f,.74f}) {
            const float u=half*s;
            const Vec3 iron(.073f,.062f,.053f);
            w.box(mesh,u,.006f,0,.022f,.008f,.16f,iron);
            w.slope(mesh,u,.002f,.135f,.115f,.154f,.021f,.006f,iron);
            for(float h:{.044f,.094f}) {
                Vec3 p=w.at(u,h,.144f+.164f*h);
                tube(mesh,p,p+w.out*.009f,.007f,Vec3(.232f,.168f,.081f),6);
            }
        }
        Mat4 pose;
        const Vec3 axes[]={w.right*(half/.66f),up,w.out,w.origin};
        for(int i=0;i<4;++i) {
            pose.m[i][0]=axes[i].x;pose.m[i][1]=axes[i].y;pose.m[i][2]=axes[i].z;
        }
        batches.windowPlants[(state>>8)%16].push_back(pose);
    }
    void grow(float half) {
        // Several separate crowns, emerging through soil. Leaf stalks end at
        // the centre of each blade, rather than passing through a solid core.
        const Vec3 green(.084f,.205f,.028f);
        for(int j=-3;j<=3;++j) {
            const Vec3 root=w.at(half*(j*.262f+pick(-.062f,.062f)),.163f,pick(-.073f,.059f));
            const Vec3 joint=root+up*pick(.03f,.096f)+w.right*pick(-.031f,.032f);
            tube(mesh,root,joint,.007f,green,5);
            for(int k=0;k<14;++k) {
                float angle=2.39996f*k+1.631f*j;
                const Vec3 ray=w.right*std::cos(angle)+w.out*std::sin(angle);
                const float scale=(k+.5f)/14;
                Vec3 p=lerp(root,joint,.27f+.73f*scale)+ray*(.119f-.061f*scale)+up*(.032f+.117f*scale+pick(-.019f,.044f));
                if(dot(p-w.origin,w.out)<-.122f) p+=w.out*.058f;
                const Vec3 n=normalize(up*pick(.36f,.98f)+ray*.78f+w.out*.34f);
                if(!coarse)tube(mesh,lerp(root,joint,.27f+.73f*scale),p,.0023f,green,3);
                const float r=pick(.033f,.071f),tilt=pick(-1.3f,1.3f);
                blade(p,n,r,tilt,false);
            }
            if(j!=1)flowers(joint,pick(.163f,.286f));
            if(j==-2 || j==1)flowers(joint+w.out*.004f,pick(.112f,.201f));
        }
        // Two different cascades rest on the rim before turning downwards.
        for(int side:{-1,1}) {
            const float u=half*(side<0?-.53f:.34f);
            Vec3 prev=w.at(u,.19f,.063f);
            Vec3 p=w.at(u,.233f,.132f);
            tube(mesh,prev,p,.003f,green,4);
            for(int i=0;i<(side<0?7:5);++i) {
                prev=p;
                p=w.at(u+.036f*std::sin(1.17f*i+side),.226f-.031f*i,.196f+.01f*std::sin(float(i)));
                tube(mesh,prev,p,.003f,green,4);
                Vec3 tip=p+w.right*(i%2?.036f:-.036f)+w.out*.014f;
                tube(mesh,p,tip,.0017f,green,3);
                blade(tip,normalize(w.out+up*pick(.11f,.65f)+w.right*pick(-.6f,.6f)),
                    .046f-.003f*i,PI+(i%2?.63f:-.63f),true);
            }
        }
    }
};
