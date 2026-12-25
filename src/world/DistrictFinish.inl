// Whole-elevation colour and roughness atlas. The material's high frequency
// scan remains in world metres. One cell covers a wall or a complete roof.
struct DistrictFinish {
    static constexpr int w=256,h=320,pad=8,columns=32,rows=20;
    static constexpr int width=columns*w,height=rows*h,passes=20;
    enum Substrate { Stone,Clay,Enamel,Membrane };
    struct Pixel { uint8_t r,g,b,rough; };
    static_assert(sizeof(Pixel)==4);
    std::vector<Pixel> texels;
    struct Elevation { CityFacade lot; Facing facing; };
    std::vector<Elevation> buildings;
    int count=0;
    struct Start { size_t masonry,brick,fabric,fronts; };
    static Start begin(const Batches& m) {
        return {m.masonry.verts.size(),m.brick.verts.size(),m.fabric.verts.size(),m.fronts.verts.size()};
    }
    static float random(uint32_t x,uint32_t y,uint32_t key) {
        uint32_t q=(x*1597334677u)^(y*3812015801u)^key;
        q^=q>>16; q*=0x7feb352du; q^=q>>15; q*=0x846ca68bu; q^=q>>16;
        return float(q&65535u)/65535.f;
    }
    static float value(float x,float y,uint32_t seed) {
        const int i=int(std::floor(x)),j=int(std::floor(y));
        float u=x-i,v=y-j;
        u*=u*(3-2*u); v*=v*(3-2*v);
        return lerpf(lerpf(random(i,j,seed),random(i+1,j,seed),u),
                     lerpf(random(i,j+1,seed),random(i+1,j+1,seed),u),v);
    }
    static float edge(float u) {return std::abs(u-std::floor(u+.5f));}
    static float ramp(float n) {return smoothstep01(saturate(n));}
    static uint8_t encode(float n) {return uint8_t(saturate(n)*255.f+.5f);}
    struct Coat {
        Vec3 tint;
        float rough;
        Pixel pack() const {
            return {encode(tint.x*.5f),encode(tint.y*.5f),encode(tint.z*.5f),encode(rough)};
        }
    };

    // A row uses the actual window pitch and setback of its storey. Keep the
    // same coordinates as TowerFacades, including the narrow corner towers.
    struct Row {
        float x0, span, bays, course, pitch, sill, top, start;
    };
    static Row layout(const TowerPlan& plan,int side,float y,Facing material) {
        const bool glass=plan.style==TowerPlan::Curtain,deco=plan.style==TowerPlan::Deco;
        const bool theatre=plan.style==TowerPlan::Theatre;
        int k=0;
        while(k+1<plan.count && y>plan.tiers[k].top) ++k;
        const auto& t=plan.tiers[k];
        const float floor=k?t.bottom:TowerPlan::lobby,pitch=(t.top-floor)/t.floors;
        const float spacing=windowSpacing(plan.style,material);
        const float corner=std::min(.34f*std::min(t.hx,t.hz),glass?2.65f:deco?1.34f:theatre?.9f:.44f);
        const float half=side%2?t.hz:t.hx;
        const float span=2*(half-corner-(glass?.035f:deco?.39f:.32f));
        return {half,span,std::max(2.f,std::round(span/spacing)),(y-floor)/pitch,pitch,
                material==Facing::Aluminium?.109f:glass?.096f:deco?.175f:theatre?.18f:.186f,t.top,floor};
    }
    // Both sets of ten layers are composited in linear space. The observer is a no-op
    // in the game. An offline proof can record every intermediate material
    // without feeding quantized intermediate PNGs back into the next layer.
    template<class Observe>
    static void paint(const CityFacade& b,const TowerPlan& plan,int side,Observe observe,
                      Facing material=Facing::Curtain) {
        const uint32_t lot=uint32_t(b.variant)*193939u+uint32_t(int(b.center.z)+512)*577u+
                           uint32_t(int(b.center.x)+512)*7111u;
        const uint32_t seed=lot+side*57467u;
        const bool roof=side==4,clay=!roof && plan.style==TowerPlan::Loft;
        const bool metal=!roof && plan.style==TowerPlan::Curtain;
        const bool theatre=plan.style==TowerPlan::Theatre;
        const float span=(side%2?b.half.z:b.half.x)*2,rise=roof?b.half.z*2:b.half.y*2;
        const auto& top=plan.tiers[plan.count-1];
        const float exposure[]={.17f,.58f,.91f,.68f,1.f};
        const float sun=exposure[side],age=.57f+.52f*random(1,2,lot);
        const float batch=random(74,1,lot), facing=random(71,12,seed);
        const float rollWidth=1.02f+.27f*random(7,12,lot);
        const bool crosswise=roof && batch<.42f;
        const float drainX=(random(9,3,lot)>.5f?-1.f:1.f)*(top.hx-1.29f);
        const float drainZ=(random(8,4,lot)-.5f)*top.hz*1.41f;
        // Mixes are shared by all walls of a building. Orientation modifies
        // exposure instead of giving each side a different construction date.
        const Vec3 pigment=roof?lerp(Vec3(.398f,.437f,.502f),Vec3(.773f,.807f,.84f),batch):
            clay?lerp(Vec3(.631f,.566f,.68f),Vec3(1.19f,1.53f,1.46f),batch):
            metal?lerp(Vec3(.66f,1.32f,1.24f),Vec3(1.53f,1.39f,1.67f),batch):
            theatre?lerp(Vec3(.952f,.787f,.602f),Vec3(1.36f,1.24f,1.034f),batch):
            lerp(Vec3(.761f,.815f,.916f),Vec3(1.31f,1.162f,.96f),batch);
        // The same building can expose a much older party wall on its flank.
        const float firing=random(27,42,lot), shade=random(13,17,seed);
        const Vec3 substrate=roof?lerp(Vec3(.82f,.81f,.74f),Vec3(1.28f,1.2f,1.07f),firing):
            metal?lerp(Vec3(.82f,1.06f,.91f),Vec3(1.24f,1.12f,1.13f),firing):
            clay?lerp(Vec3(.71f,.79f,.81f),Vec3(1.08f,1.29f,1.19f),firing):
            lerp(Vec3(.87f,.88f,.91f),Vec3(1.16f,1.09f,.94f),firing);
        for(int j=0;j<h;++j) {
            const float v=saturate(float(j-pad)/(h-1-2*pad)),y=v*rise,z=rise*.5f-y;
            const Row row=layout(plan,side,y,material);
            const float sillDistance=(row.course-row.sill-std::floor(row.course-row.sill))*row.pitch;
            const float below=(row.pitch-sillDistance);
            const float sillDrop=below<row.pitch-.04f?below:0;
            const float ledge=ramp(1-(row.top-y)/1.41f);
            const float architrave=ramp(1-std::abs(y-TowerPlan::lobby+.12f)/.51f);
            const float floorY=y<row.start-.19f?0.f:1.f;
            const float height=roof?1.f:saturate(y/rise);
            for(int i=0;i<w;++i) {
                const float u=saturate(float(i-pad)/(w-1-2*pad)),x=u*span,dx=x-span*.5f;
                const float bay=(dx/row.span+.5f)*row.bays;
                const float jamb=edge(bay),pane=clay?.17f:metal?.028f:.148f;
                const float atJamb=ramp(1-std::abs(jamb-pane)*10.9f);
                const float under=metal?1.f:floorY*ramp((jamb-pane+.089f)*8.7f);
                const float a=crosswise?y:x,breadth=crosswise?x:y;
                const float cloud=value(.171f*x,.137f*y,seed+18);
                const float vein=value(x*.427f+.72f*cloud,y*.65f-1.38f*cloud,seed+29);
                const float grit=value(3.76f*x,3.76f*y,seed+72);
                const float grain=random(uint32_t(std::max(pad,std::min(i,w-pad-1))),
                                         uint32_t(std::max(pad,std::min(j,h-pad-1))),seed+33);
                // 1. Mineral and fired-clay palette, enamel and roofing stock.
                const float cast=roof?u*(1-v):height*(.38f+.62f*sun);
                const float patina=(cast-.37f)*(.086f+.169f*facing);
                const Vec3 stock=pigment*Vec3(.92f+.145f*facing+patina,
                    .946f+.098f*facing+patina,.987f+.039f*facing+.73f*patina);
                Coat p{stock,roof?.739f:metal?.221f:clay?.558f:.481f};
                observe(0,i,j,p);
                // 2. Break up broad repeats with warped deposits and veins.
                const float mottling=.54f*(cloud-.5f)+.46f*(vein-.5f);
                p.tint=p.tint*(1+mottling*(metal?.22f:roof?.48f:.399f));
                p.tint+=Vec3(.043f,.022f,-.027f)*(vein-.5f);
                p.rough+=.143f*mottling;
                observe(1,i,j,p);
                // 3. Courses follow real units. The scanned brick already
                // contains mortar, so do not draw a second set of joints on it.
                const float rowUnit=roof?a/rollWidth:metal?row.course:clay?y/.683f:y/.923f;
                const int course=int(std::floor(rowUnit+8));
                const float joint=roof?breadth/5.8f+random(course,4,seed):metal?bay:
                    x/(clay?1.48f:1.937f)+(course%2)*.5f;
                const float panel=random(course,int(std::floor(joint+16)),seed+98);
                const float seam=roof?std::max(ramp(1-edge(rowUnit)*8.6f),.74f*ramp(1-edge(joint)*38)):
                    clay?0.f:std::max(ramp(1-edge(rowUnit)*9.67f),ramp(1-edge(joint)*14.58f));
                p.tint=p.tint*(1+(panel-.47f)*(metal?.42f:clay?.173f:.202f)-seam*(roof?.46f:.212f));
                p.rough+=.051f*(panel-.5f)-seam*.122f;
                observe(2,i,j,p);
                // 4. Sheltered areas under projections or by rooftop equipment.
                const float edgeM=roof?std::min(top.hx-std::abs(dx),top.hz-std::abs(z)):row.x0-std::abs(dx);
                float contact=roof?ramp(1-(edgeM-.27f)/.62f):
                    std::max(under*ramp(1-sillDrop/.54f),std::max(ledge,architrave));
                if(roof && plan.plantHeight>0) {
                    const float room=std::max(std::abs(dx)-top.hx*.66f,std::abs(z)-top.hz*.68f);
                    contact=std::max(contact,ramp(1-std::abs(room)/.82f));
                } else if(roof && plan.lanternRise==0 && top.hx>5.8f && top.hz>5.81f) {
                    const float flue=std::max(std::abs(std::abs(dx)-(top.hx-2.25f))-1.264f,
                                                std::abs(z-(top.hz-2.17f))-.384f);
                    const float fan=std::max(std::abs(std::abs(dx)-top.hx*.48f)-1.43f,
                                               std::abs(z+(top.hz-1.926f))-.783f);
                    contact=std::max(contact,ramp(1-std::min(flue,fan)/.57f));
                }
                const float crevice=roof?contact:std::max(contact,.55f*ramp(1-edgeM/.81f));
                p.tint*=1-.315f*crevice*(.82f+.29f*vein);
                p.rough+=.079f*crevice;
                observe(3,i,j,p);
                // 5. Water follows sill corners and parapets. Roof washes run
                // towards a drain rather than vertically down the image.
                const float flow=roof?value((dx-drainX)*.495f,(z-drainZ)*1.28f+cloud,seed+57):
                    value(x*2.62f+.303f*vein+.086f*grit,y*.18f,seed+55);
                const float pool=roof?ramp(1-((dx-drainX)*(dx-drainX)+(z-drainZ)*(z-drainZ))*.29f):0.f;
                const float run=roof?saturate(.53f*flow+.49f*pool+.33f*seam):
                    saturate(.17f*flow+flow*flow*(.621f*ledge+1.19f*under*atJamb*ramp(1-sillDrop/2.33f)));
                p.tint=p.tint*lerp(Vec3(1),Vec3(.44f,.516f,.567f),run*age);
                p.rough-=.187f*run;
                observe(4,i,j,p);
                // 6. Salt rings, lime deposits or pale oxidation on exposed edges.
                const float mineral=std::fabs(vein*.501f+cloud*.306f+grit*.193f-.42f);
                const float salt=ramp(1-mineral*8.39f)*(.22f+.69f*grit)*age;
                const Vec3 bloom=roof?Vec3(.135f,.133f,.109f):metal?Vec3(.109f,.202f,.191f):
                                 clay?Vec3(.147f,.297f,.33f):Vec3(.162f,.172f,.174f);
                p.tint+=bloom*(salt*(.50f+.7f*run+.35f*crevice));
                p.rough+=.148f*salt;
                observe(5,i,j,p);
                // 7. Local repairs across short stretches of masonry. Newer
                // sealant stays visibly smoother than the worn membrane.
                const float work=value(.439f*x+.23f*grit,.406f*y,seed+177);
                const float patch=roof?ramp((panel-.814f)*27)*ramp((.47f-edge(joint-.5f))*18):
                    metal?ramp((panel-.828f)*17):ramp((work-.714f+.071f*grit)*11);
                const float border=roof?ramp(1-std::abs(edge(joint)-.074f)*36):0.f;
                const Vec3 replacement=roof?Vec3(.54f-.18f*border):metal?Vec3(.79f,1.14f,1.18f):
                    clay?Vec3(.86f,.763f,.69f):Vec3(1.117f,1.135f,1.15f);
                p.tint=p.tint*lerp(Vec3(1),replacement,patch*.86f);
                p.rough-=patch*(roof?.29f:.155f)+.067f*seam;
                observe(6,i,j,p);
                // 8. Solar fading above the street, soot near ground level,
                // and warmer wind-blown dust in sheltered roof corners.
                const float bleach=sun*(.30f+.7f*height)*(.36f+.64f*cloud);
                const float deposits=roof?(.22f+.78f*crevice)*vein:
                    ramp(1-y/3.94f)*(.36f+.64f*grit)+.122f*(1-height)*flow;
                p.tint=p.tint*lerp(Vec3(1),Vec3(.526f,.516f,.48f),deposits*age);
                p.tint+=Vec3(.204f,.213f,.197f)*(bleach*(metal?.39f:.87f));
                p.rough+=.069f*bleach+.082f*deposits;
                observe(7,i,j,p);
                // 9. Pitted ceramic, aggregate and scattered flecks of grit.
                const float pores=(grit-.5f)*.63f+(grain-.5f)*.37f;
                p.tint*=1+pores*(metal?.085f:roof?.43f:.205f);
                p.rough+=pores*(metal?.182f:.407f);
                observe(8,i,j,p);
                // 10. Seal and exposure response. This channel also determines
                // where the live weather shader retains a film of water.
                const float retained=saturate(.48f*run+.246f*crevice+.44f*pool+.21f*seam);
                const float dry=metal?.145f:roof?.836f:clay?.735f:.584f;
                p.rough=lerpf(p.rough,dry,.466f)-retained*(roof?.423f:.219f);
                p.tint=p.tint*lerp(Vec3(1),Vec3(.765f,.823f,.895f),retained);
                observe(9,i,j,p);

                // 11. Old brownstone, buff brick, nickel spandrels or bitumen.
                // Keep the pigment family continuous across a building corner.
                p.tint=p.tint*substrate;
                p.rough=lerpf(p.rough,dry,.105f);
                observe(10,i,j,p);

                // 12. Slowly varying beds in the stone, mill direction on metal
                // and mineral streaks in successive rolls of cap sheet.
                const float fibre=roof?value(a*3.4f,breadth*.35f,seed+122):
                    value(x*(metal?4.8f:.46f),y*(metal?.41f:2.9f)+vein*.37f,seed+122);
                const float bed=(fibre-.5f)*(.41f+.22f*(vein-.5f));
                p.tint*=1+bed*(metal?.65f:1.f);
                p.rough+=.29f*bed;
                observe(11,i,j,p);

                // 13. A strip of replacement masonry between piers, or a
                // replacement strip of membrane. Do not cross a reveal.
                const float unit=roof?rowUnit:bay;
                const float interval=roof?joint:(y-row.start)/(row.pitch*3);
                const float repair=random(int(std::floor(unit+24)),int(std::floor(interval+37)),seed+910);
                const float inset=ramp(edge(unit)*9)*ramp(edge(interval)*16);
                const float reset=inset*ramp((repair-.44f)*4.2f);
                p.tint=p.tint*lerp(Vec3(1),roof?Vec3(.73f,.75f,.77f):
                    metal?Vec3(1.21f,1.11f,1.02f):clay?Vec3(1.076f,.944f,.837f):
                    Vec3(1.108f,1.132f,1.143f),reset);
                p.rough-=reset*(roof?.19f:.104f);
                observe(12,i,j,p);

                // 14. Narrow dirt trapped in returns. An upward-facing roof
                // gets a tar fillet just inboard of the parapet.
                const float turn=roof?ramp(1-std::abs(edgeM-.41f)/.31f):
                    std::max(ramp(1-std::abs(edgeM-.15f)/.54f),atJamb*floorY*.60f);
                p.tint*=1-turn*(.16f+.19f*flow);
                p.rough+=.107f*turn;
                observe(13,i,j,p);

                // 15. Iron-oxide leaching at discrete anchors and roof laps.
                const float trace=roof?(seam+.12f)*flow:
                    ramp(1-std::abs(jamb-pane+.024f*(cloud-.5f))*18)*ramp(1-sillDrop/1.77f);
                const float oxide=(.22f+.74f*work)*trace*age;
                p.tint=p.tint*lerp(Vec3(1),metal?Vec3(.63f,.88f,.84f):Vec3(1.04f,.68f,.43f),oxide);
                p.rough+=.08f*oxide;
                observe(14,i,j,p);

                // 16. The lower courses catch street spray. Cleaner rainwater
                // washes down the rest. Wind sweeps a path around roof plant.
                const float shelter=roof?crevice+.39f*pool:ramp(1-y/2.22f)*(.35f+.71f*flow);
                const float scour=roof?(.6f*grit+.4f*cloud):(.24f*grit+.76f*flow);
                const float wash=(scour-.48f)*(.19f+.11f*sun)-.18f*shelter;
                p.tint*=1+wash;
                p.rough-=.28f*wash;
                observe(15,i,j,p);

                // 17. Irregular exposed aggregate and granular efflorescence
                // along the drying front, away from the centre of a wet area.
                const float shore=ramp(1-std::abs(.48f*cloud+.28f*flow+.24f*grit-.47f)*13);
                const float crystal=shore*(.29f+.71f*grain)*(.37f+.63f*salt);
                p.tint+=(roof?Vec3(.20f,.197f,.176f):metal?Vec3(.089f,.13f,.122f):
                              Vec3(.174f,.213f,.221f))*crystal;
                p.rough+=.115f*crystal;
                observe(16,i,j,p);

                // 18. Tooling and the edges of flashing. The coarse mask is
                // independent of the mortar profile evaluated in the shader.
                const float tool=roof?ramp(1-std::abs(edge(rowUnit)-.085f)*12):
                    metal?ramp(1-jamb*14):ramp(1-edge((row.course-row.sill)*row.pitch/.478f)*5.6f);
                const float lip=tool*(.25f+.75f*grit);
                p.tint*=1+lip*(roof?.23f:metal?-.23f:.077f);
                p.rough-=lip*(metal?.13f:.074f);
                observe(17,i,j,p);

                // 19. Hairline crazing in worn material and fine water tracks
                // in painted metal. Break the lines before they form a grid.
                const float crack=ramp(1-std::abs(fibre*.49f+work*.38f+grit*.13f-.52f)*24)
                                 *ramp((vein-.23f)*3.2f)*(.45f+.55f*grain);
                p.tint*=1-crack*(roof?.38f:metal?.099f:.187f);
                p.rough+=.106f*crack;
                observe(18,i,j,p);

                // 20. A worn surface scatters highlights differently to
                // sheltered, recently sealed areas even on a dry day.
                const float exposureAge=age*(.47f+.31f*sun+.22f*shade);
                const float film=saturate(retained*(.61f+.53f*flow)+.23f*crack+.17f*turn);
                p.rough=lerpf(p.rough,dry,.17f)+exposureAge*(grain-.48f)*.124f-film*.157f;
                p.tint=p.tint*lerp(Vec3(1),Vec3(.79f,.856f,.901f),film);
                p.tint*=1+(height-.46f)*exposureAge*(roof?.041f:.115f);
                observe(19,i,j,p);
            }
        }
    }
    static void unwrap(SimpleVertex& v,int index,float u,float t,Substrate type) {
        // The red marker is decoded in VSMain. All three corners of each
        // triangle use the same atlas rectangle, including rounded returns.
        v.col.x+=4.f+2.f*int(type);
        v.uv[0]=(index%columns*w+pad+.5f+saturate(u)*(w-1-2*pad))/width;
        v.uv[1]=(index/columns*h+pad+.5f+saturate(t)*(h-1-2*pad))/height;
    }
    void add(Batches& m,const CityFacade& b,Start start) {
        if(count+5>columns*rows) return;
        const TowerPlan plan(b);
        buildings.push_back({b,m.facing});
        auto map=[&](SimpleMeshData& mesh,size_t first,Substrate type){
            for(size_t i=first;i<mesh.verts.size();++i) {
                auto& v=mesh.verts[i];
                const Vec3 p=v.pos-b.center;
                if(v.nrm.y>.992f && type==Stone && v.pos.y>b.half.y*2+.012f) {
                    unwrap(v,count+4,.5f+p.x/(2*b.half.x),.5f-p.z/(2*b.half.z),Membrane);
                } else if (std::fabs(v.nrm.y)<.01f) {
                    // UV projection uses the segment tangent. Adjacent arc
                    // vertices share a smoothed normal but not a tangent.
                    const int a=int(v.tan[0]),z=int(v.tan[2]);
                    if(!a && !z) continue;
                    const int s=std::abs(a)>=std::abs(z)?(a>0?0:2):(z<0?1:3);
                    const float x=s==0?p.x:s==1?-p.z:s==2?-p.x:p.z;
                    unwrap(v,count+s,.5f+x/(2*(s%2?b.half.z:b.half.x)),v.pos.y/(2*b.half.y),type);
                }
            }
        };
        map(m.masonry,start.masonry,Stone);
        map(m.brick,start.brick,Clay);
        // The fronts atlas already contains mortar in bay coordinates.
        // Retain the building's exposure without a second world-space bond.
        map(m.fronts,start.fronts,Stone);
        if(plan.style==TowerPlan::Curtain || plan.style==TowerPlan::Deco) map(m.fabric,start.fabric,Enamel);
        count+=5;
    }
    // Each worker writes disjoint groups of five cells. No workers touch the
    // mesh builder or the Vulkan device. The atlas is uploaded once on join.
    void bake() {
        if(buildings.empty()) return;
        texels.resize(width*height);
        auto work=[&](size_t first) {
            for(size_t id=first;id<buildings.size();id+=4) {
                const auto& b=buildings[id].lot;
                const TowerPlan plan(b);
                for(int s=0;s<5;++s) {
                    const int cell=int(id)*5+s;
                    auto* out=texels.data()+(cell/columns)*h*width+(cell%columns)*w;
                    paint(b,plan,s,[&](int pass,int i,int j,Coat coat) {
                        if(pass==passes-1) out[j*width+i]=coat.pack();
                    },buildings[id].facing);
                }
            }
        };
        std::thread a(work,1),b(work,2),c(work,3);
        work(0);
        a.join(); b.join(); c.join();
    }
    gpu::Texture* upload(Renderer& gfx) {
        gpu::TextureDesc desc;
        desc.width=width;desc.height=height;desc.mips=0;
        const void* pixels=texels.data();
        auto* atlas=gfx.device()->createTexture(desc,&pixels,true);
        std::vector<Pixel>().swap(texels);
        return atlas;
    }
};
