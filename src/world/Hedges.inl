// Included after StreetTrees.inl. A shrub grows from several stems at the
// soil line. Each fork supports a fan of shorter, opposite-leaved shoots.
// The main stems keep their positions across all three detail levels.
struct HedgeBuilder {
    SimpleMeshData& wood;
    SimpleMeshData& leaves;
    int level;
    ShapeNoise shape;

    float range(float a,float b) { return lerpf(a,b,shape.next()); }

    void spray(Vec3 base,Vec3 tip,Vec3 out,ShapeNoise noise) {
        const Vec3 axis=normalize(tip-base);
        Vec3 x=normalizeSafe(cross(axis,out),Vec3(1,0,0));
        Vec3 z=cross(x,axis);
        const float phase=noise.next()*TWO_PI;
        const float light=saturate(tip.y*.82f+.33f*lengthXZ(tip));
        const float flush=smoothstep01((light-.42f)*2)*noise.next();
        Vec3 tint=lerp(Vec3(.38f,.52f,.61f),Vec3(1.18f,1.13f,.93f),light);
        tint*=.80f+.40f*noise.next();
        if (level==0) limb(wood,3,{{base,.0026f},{tip,.0011f}},phase);
        // Each pair turns about a quarter turn above the one below. The top
        // pair is smaller and paler than the mature leaves in the interior.
        const int pairs=level==0?4:level==1?3:2;
        for (int j=0;j<pairs;++j) {
            const float t=(j+1.f)/pairs;
            float spin=phase+1.53f*j+.28f*(noise.next()-.5f);
            Vec3 side=x*std::cos(spin)+z*std::sin(spin);
            Vec3 origin=lerp(base,tip,t);
            for (float sign : {-1.f,1.f}) {
                Vec3 run=normalize(side*sign+axis*(.24f+.55f*t)
                                   +out*.28f+treeUp*(noise.next()*.65f-.24f));
                Vec3 face=treeUp+out*.57f+x*((noise.next()-.5f)*.85f);
                const float scale=level==0?1.f:level==1?1.17f:1.64f;
                float len=(.076f+.039f*noise.next())*scale*(1-.18f*t*t);
                Vec3 color=tint*(.74f+.41f*noise.next());
                color=lerp(color,Vec3(2.08f,1.71f,.74f),flush*t*t);
                blade(leaves,origin,run*len,face,color,level!=0);
            }
        }
    }

    void fan(Vec3 base,Vec3 goal,float angle) {
        Vec3 out=radial(angle), side=cross(treeUp,out);
        Vec3 elbow=lerp(base,goal,.58f)+side*range(-.043f,.043f)-treeUp*.021f;
        if (level<2) {
            limb(wood,level==0?5:3,{{base,.010f},{elbow,.0071f},{goal,.0032f}},angle);
        }
        for (int k=0;k<4;++k) {
            Vec3 joint=lerp(elbow,goal,.31f+.23f*k);
            const float s=(k%2?1.f:-1.f);
            const float spread=s*range(.037f,.101f);
            const float reach=range(.014f,.071f);
            Vec3 end=joint+side*spread+out*reach+treeUp*range(.009f,.081f);
            if (level==0) limb(wood,3,{{joint,.0043f},{end,.0021f}},angle+k);
            for (int branch : {-1,1}) {
                const float offset=branch*range(.027f,.075f);
                const float length=range(.014f,.061f);
                Vec3 tip=end+side*offset+out*length+treeUp*range(.014f,.114f);
                // A separate leaf sequence prevents a coarser mesh changing
                // the shape or position of any subsequent branch.
                if (level<2 || branch*s>0) spray(end,tip,out,ShapeNoise{shape.state});
            }
        }
    }

    void grow(int variant) {
        const float phase=range(0,TWO_PI);
        const int count=11;
        Vec3 left{}, right{};
        for (int i=0;i<count;++i) {
            const float a=phase+TWO_PI*(i+range(-.13f,.13f))/count;
            Vec3 out=radial(a), side=cross(treeUp,out);
            Vec3 root=out*range(.024f,.103f)-treeUp*.031f;
            const float width=range(.088f,.153f), drift=range(-.049f,.049f);
            Vec3 fork=out*width+treeUp*range(.127f,.188f);
            Vec3 shoulder=out*.22f+side*drift+treeUp*range(.31f,.42f);
            if (shoulder.x<left.x) left=shoulder;
            if (shoulder.x>right.x) right=shoulder;
            Vec3 crown=out*.173f+treeUp*range(.58f,.65f);
            limb(wood,level==0?6:3,{{root,.019f},{fork,.014f},{shoulder,.010f},{crown,.006f}},a);
            // Broad shoulders meet across the row, while the lower branches
            // sweep down and leave the root flare visible between the leaves.
            const Vec3 starts[]={fork,lerp(fork,shoulder,.62f),shoulder,crown};
            const float heights[]={.126f,.326f,.556f,.741f};
            const float widths[]={.296f,.341f,.344f,.29f};
            const float wave=.034f*std::sin(3*a+variant);
            for (int j=0;j<4;++j) {
                const float angle=a+range(-.12f,.12f)+(j%2 ? .24f : 0.f);
                Vec3 d=radial(angle);
                const float reach=widths[j]+range(-.026f,.024f);
                const float scatter=(j==1 || j==2) ? .072f : .039f;
                const float h=heights[j]+wave+range(-scatter,scatter);
                fan(starts[j],Vec3(d.x*reach*1.08f,h,d.z*reach*.88f),angle);
            }
            if (i%2==0) {
                Vec3 cap=out*.067f+treeUp*range(.736f,.81f);
                fan(crown,cap,a+1.18f);
            }
        }
        // Side shoots close the exposed ends of a trimmed row.
        for (float sign : {-1.f,1.f}) {
            const Vec3 start=sign<0 ? left : right;
            fan(start,Vec3(sign*.356f,.502f,-.105f),sign*(HALF_PI+.32f));
            fan(start,Vec3(sign*.348f,.562f, .104f),sign*(HALF_PI-.32f));
        }
    }
};

void buildHedge(SimpleMeshData& wood,SimpleMeshData& leaves,int variant,int level) {
    HedgeBuilder bush{wood,leaves,level,{388u+7907u*uint32_t(variant)}};
    bush.grow(variant);
}
