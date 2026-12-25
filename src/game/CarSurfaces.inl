// Surface work on the imported panels, before the arch and bonnet fits.
// Do not weld positions or indices. The doors, hood and glazing still need
// their own vertices for motion, damage and different materials.
static bool enamelVertex(const SimpleVertex& v) {
    return v.col.x==1 && v.col.y==1 && v.col.z==1;
}

// On large curved faces, sample the cubic Hermite edge defined by the two
// endpoint tangent planes. Split only indexed interior edges shared by two
// triangles, so boundaries and the gap to a neighbouring panel stay fixed.
static void curvePanel(Mesh& mesh,bool glass) {
    struct Edge {
        Vec3 normal;
        unsigned count;
        uint32_t mid;
    };
    std::unordered_map<uint64_t,Edge> edges;
    auto key=[](uint32_t a,uint32_t b) {
        return (uint64_t(std::min(a,b))<<32)|std::max(a,b);
    };
    constexpr float span=.081f;
    for(size_t i=0;i<mesh.idx.size();i+=3) {
        const uint32_t* tri=mesh.idx.data()+i;
        if(!glass && !enamelVertex(mesh.verts[*tri])) continue;
        const Vec3 a=mesh.verts[tri[0]].pos,b=mesh.verts[tri[1]].pos,c=mesh.verts[tri[2]].pos;
        const Vec3 normal=normalizeSafe(cross(b-a,c-a),Y);
        for(int k=0;k<3;++k) {
            uint32_t u=tri[k],v=tri[(k+1)%3];
            auto& p=mesh.verts[u];
            auto& q=mesh.verts[v];
            if(lengthSq(q.pos-p.pos)<sq(span) || dot(p.nrm,q.nrm)>.99994f) continue;
            auto result=edges.emplace(key(u,v),Edge{normal,1,0});
            if(!result.second) {
                auto& e=result.first->second;
                ++e.count;
                if(dot(e.normal,normal)<.931f) e.count=3;
            }
        }
    }
    if(edges.empty()) return;
    auto middle=[&](uint32_t a,uint32_t b)->uint32_t {
        auto it=edges.find(key(a,b));
        if(it==edges.end() || it->second.count!=2) return 0;
        auto& edge=it->second;
        if(edge.mid) return edge.mid;
        const auto &p=mesh.verts[a], &q=mesh.verts[b];
        Vec3 dir=q.pos-p.pos;
        float len=length(dir),da=dot(dir,p.nrm),db=dot(dir,q.nrm);
        if(std::max(std::fabs(da),std::fabs(db))>.29f*len) return 0;
        Vec3 delta=(q.nrm*db-p.nrm*da)*.125f;
        float h=length(delta);
        if(h<.00022f) return 0;
        SimpleVertex v=p;
        v.pos=(p.pos+q.pos)*.5f+delta*(std::min(h,glass?.0015f:.0035f)/h);
        v.col=(p.col+q.col)*.5f;
        v.nrm=normalizeSafe(p.nrm+q.nrm,p.nrm);
        for(int j=0;j<2;++j) v.uv[j]=(p.uv[j]+q.uv[j])*.5f;
        edge.mid=uint32_t(mesh.verts.size());
        mesh.verts.push_back(v);
        return edge.mid;
    };
    std::vector<uint32_t> indices;
    indices.reserve(mesh.idx.size()+edges.size()*3);
    auto face=[&](uint32_t a,uint32_t b,uint32_t c) {
        indices.push_back(a); indices.push_back(b); indices.push_back(c);
    };
    for(size_t i=0;i<mesh.idx.size();i+=3) {
        const uint32_t* t=mesh.idx.data()+i;
        uint32_t mid[3]={};
        int count=0;
        if(glass || enamelVertex(mesh.verts[*t])) for(int k=0;k<3;k++) {
            mid[k]=middle(t[k],t[(k+1)%3]);
            count+=mid[k]!=0;
        }
        if(count==0) face(t[0],t[1],t[2]);
        else if(count==3) {
            for(int k=0;k<3;k++) face(t[k],mid[k],mid[(k+2)%3]);
            face(mid[0],mid[1],mid[2]);
        } else {
            // Rotate to AB split, CA unsplit. If BC is also split, pick
            // the shorter diagonal of the remaining quadrilateral.
            int k=0;
            while(!mid[k] || mid[(k+2)%3]) ++k;
            uint32_t a=t[k],b=t[(k+1)%3],c=t[(k+2)%3],u=mid[k],v=mid[(k+1)%3];
            if(!v) { face(a,u,c); face(u,b,c); }
            else {
                face(u,b,v);
                if(lengthSq(mesh.verts[a].pos-mesh.verts[v].pos)<lengthSq(mesh.verts[u].pos-mesh.verts[c].pos)) {
                    face(a,u,v); face(a,v,c);
                } else { face(a,u,c); face(u,v,c); }
            }
        }
    }
    mesh.idx.swap(indices);
}

static void finishSurfaces(CarBody::CityModel& model,bool close) {
    struct Sample { uint64_t key; Vec3* target; Vec3 n; };
    std::vector<Sample> samples;
    auto collect=[&](Mesh& m,bool glass) {
        // Group split vertices within a tenth of a millimetre. Different
        // materials and opposing normals must never bleed across the seam.
        auto quant=[](float v) { return uint64_t(std::lround(v*10000))&0x1fffff; };
        for(auto& v:m.verts) if(glass || enamelVertex(v)) {
            auto p=v.pos;
            uint64_t key=quant(p.x)|(quant(p.y)<<21)|(quant(p.z)<<42);
            samples.push_back({key,&v.nrm,normalizeSafe(v.nrm,Y)});
        }
    };
    auto blend=[&](float threshold) {
        std::sort(samples.begin(),samples.end(),[](const Sample& a,const Sample& b){return a.key<b.key;});
        for(size_t i=0,j;i<samples.size();i=j) {
            j=i+1;
            while(j<samples.size() && samples[j].key==samples[i].key) ++j;
            if(j==i+1) continue;
            for(size_t k=i;k<j;++k) {
                Vec3 sum(0);
                for(size_t r=i;r<j;++r)
                    if(dot(samples[k].n,samples[r].n)>threshold) sum+=samples[r].n;
                *samples[k].target=normalizeSafe(sum,samples[k].n);
            }
        }
        samples.clear();
    };
    collect(model.shell,false);
    for(auto& p:model.panel) collect(p,false);
    blend(.954f);
    collect(model.fixedGlass,true);
    for(auto& p:model.glass) collect(p,true);
    blend(.90f);
    if(close) {
        curvePanel(model.shell,false);
        for(auto& p:model.panel) curvePanel(p,false);
        curvePanel(model.fixedGlass,true);
        for(auto& p:model.glass) curvePanel(p,true);
    }
}
