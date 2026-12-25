#pragma once
// Weld only for adjacency. The fine rings around the eyelids, ear folds and
// fingertips cross UV chart boundaries, so a local normal test alone can
// reverse a sliver. Orient connected faces together, preserving UVs and weights.
static void finishResidentSurface() {
    struct Face {
        uint32_t* ix; Piece* piece;
        int link[3] = {}; int count = 0, sign = 0;
    };
    struct Edge { int first; bool forward; };
    std::unordered_map<uint64_t, uint32_t> point;
    std::unordered_map<uint64_t, Edge> edge;
    std::vector<Vec3> pos;
    std::vector<Face> faces;
    auto key = [](float p) { return uint64_t(std::lround(p/1e-5f) + 100000); };
    for (Piece& p : PCS) {
        if (p.shade == kShadeStrand) continue;          // open cards, drawn from both sides
        if (p.shade >= kShadeLiveMan && p.shade <= kShadeBallWoman) continue;   // folded on purpose, and wound right already
        std::vector<uint32_t> id;
        for (const Vtx& v : p.v) {
            uint64_t k = (key(v.p.x)<<42) | (key(v.p.y)<<21) | key(v.p.z);
            auto t = point.emplace(k,(uint32_t)pos.size());
            if (t.second) pos.push_back(v.p);
            id.push_back(t.first->second);
        }
        size_t n = 0;
        for (size_t i = 0; i < p.ix.size(); i += 3) {
            uint32_t w[3] = {id[p.ix[i]],id[p.ix[i+1]],id[p.ix[i+2]]};
            Vec3 a = pos[w[0]], b = pos[w[1]], c = pos[w[2]];
            float longest = std::max(length(a-b),std::max(length(b-c),length(c-a)));
            if (length(cross(b-a,c-a)) <= longest*1e-6f) continue;
            int f = (int)faces.size();
            faces.push_back({&p.ix[n],&p});
            for (int j=0; j<3; ++j) {
                p.ix[n++] = p.ix[i+j];
                uint32_t x = w[j], y = w[(j+1)%3];
                uint64_t k = (uint64_t(std::min(x,y))<<32) | std::max(x,y);
                auto t = edge.emplace(k, Edge{f,x<y});
                if (t.second) continue;
                Edge& e = t.first->second;
                if (e.first < 0) continue;
                // Signed one-based indices: a negative link crosses an
                // edge with the same winding and reverses the orientation.
                int dir = e.forward == (x<y) ? -1 : 1;
                Face& other = faces[e.first];
                faces[f].link[faces[f].count++] = dir*(e.first+1);
                other.link[other.count++] = dir*(f+1);
                e.first = -1;
            }
        }
        p.ix.resize(n);
    }
    std::vector<int> queue;
    for (int root=0; root<(int)faces.size(); ++root) {
        if (faces[root].sign) continue;
        queue.assign(1,root); faces[root].sign = 1;
        int balance = 0;
        for (size_t i=0; i<queue.size(); ++i) {
            Face& f = faces[queue[i]]; balance += f.sign;
            for (int j=0; j<f.count; ++j) {
                int link = f.link[j], k = std::abs(link)-1;
                if (faces[k].sign) continue;
                faces[k].sign = link>0 ? f.sign : -f.sign;
                queue.push_back(k);
            }
        }
        for (int index : queue) {
            Face& f = faces[index];
            if (f.sign*balance >= 0) continue;
            std::swap(f.ix[1],f.ix[2]);
            // A local fold needs its own normals to survive runtime culling.
            auto& v = f.piece->v;
            for (int j=0; j<3; ++j) {
                Vtx corner = v[f.ix[j]];
                corner.n = corner.n*(-1.f); corner.tw *= -1;
                f.ix[j] = (uint32_t)v.size(); v.push_back(corner);
            }
        }
    }
}
