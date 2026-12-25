// Short cut grass is generated once in world space. The larger tufts under
// trees are separate Vegetation instances that still bend with the wind.
void lawnBlades(SimpleMeshData& mesh, const GardenPlot& plot, uint32_t seed) {
    auto unit=[&]() {
        seed=1664525u*seed+1013904223u;
        return float(seed>>8)/16777216.f;
    };
    const int count=int(4*plot.half.x*plot.half.z*60);
    for (int i=0; i<count; ++i) {
        const float x=(2*unit()-1)*(plot.half.x-.15f);
        const float z=(2*unit()-1)*(plot.half.z-.15f);
        const Vec3 root=plot.center+Vec3(x,-.002f,z);
        const float wave=.5f+.25f*(std::sin(x*3+z)+std::sin(z*4-x));
        const float h=(.028f+.038f*unit())*(.74f+.56f*wave);
        const Vec3 tint=lerp(Vec3(.046f,.128f,.022f),Vec3(.27f,.34f,.063f),
                             .66f*unit()+.3f*wave);
        for (int j=0; j<5; ++j) {
            const float a=j*2.4f+unit();
            const Vec3 out(std::sin(a),0,std::cos(a)), side=cross(up,out);
            const Vec3 base=root+out*(unit()*.038f);
            const float reach=.23f+.75f*unit();
            const Vec3 tip=base+(up*(.55f+.59f*unit())+out*reach)*h;
            const Vec3 n=normalize(cross(side,tip-base));
            const float w=.003f+.004f*unit();
            const auto k=uint32_t(mesh.verts.size());
            for (float sign : {1.f,-1.f}) {
                FlowerGeometry::point(mesh,base-side*w,n*sign,side,tint*.49f,0,0);
                FlowerGeometry::point(mesh,base+side*w,n*sign,side,tint*.49f,1,0);
                FlowerGeometry::point(mesh,tip,n*sign,side,tint*1.26f,.5f,1);
            }
            mesh.idx.insert(mesh.idx.end(),{k,k+1,k+2,k+5,k+4,k+3});
        }
    }
}

// Short granite kerbs stop inside each lawn, leaving the path clear.
void gardenEdging(Batches& m, const GardenPlot& plot) {
    constexpr float band=.114f;
    for (Vec3 n : {Vec3(1,0,0),Vec3(-1,0,0),Vec3(0,0,1),Vec3(0,0,-1)}) {
        const float reach=n.x ? plot.half.x : plot.half.z;
        const float span=n.x ? plot.half.z-band : plot.half.x;
        Wall w{plot.center+n*(reach-band*.5f),cross(up,n),n};
        const int stones=int(span*2/.72f+.5f);
        const float width=span/stones;
        w.box(m.masonry,0,.009f,0,span,.009f,band*.48f,granite*.48f);
        for (int j=0;j<stones;++j) {
            const float x=width*(2*j+1)-span;
            const Vec3 tint=granite*(.91f+.045f*((7*j+stones)%5));
            w.box(m.masonry,x,.019f,0,width-.004f,.019f,band*.5f,tint);
            w.box(m.masonry,x,.041f,0,width-.007f,.003f,band*.45f,tint*1.09f);
        }
    }
}
