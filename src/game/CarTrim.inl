// Surface tags map to cabinFinish in ground.hlsl. The microstructure is
// sampled in metres rather than stretched around each procedural pad.
namespace cityCar {
enum class Cover {
    Hide=16, Suede, Perforated, Cloth, Walnut, Carbon, Brushed, Polymer, Lacquer, Plaid, Quilted
};
struct Trim {
    Cover cushion, dash, band, grip;
    Vec3 inlay;
    float halfHeight, rise, brow, lcdX, lcdY;
};
const Trim& trimFor(CarKind kind) {
    using T=Cover;
    // Each entry describes upholstery, dash top, inlay and rim, followed by
    // the fascia section, instrument brow height and display centre in mm.
    static const Trim trim[]={
        {T::Plaid,T::Polymer,T::Lacquer,T::Walnut,{.32f,.55f,.60f},52,  9, 60,356,363}, // 500
        {T::Cloth,T::Suede,T::Carbon,T::Perforated,{.085f,.097f,.12f},24,51,70,386,338}, // Focus
        {T::Perforated,T::Suede,T::Carbon,T::Suede,{.061f,.065f,.07f},27,40,89,356,373}, // GT
        {T::Hide,T::Polymer,T::Brushed,T::Hide,{.31f,.32f,.34f},52, 4,77,381,384}, // Muscle
        {T::Suede,T::Suede,T::Carbon,T::Suede,{.076f,.08f,.10f},30,22,71,383,370}, // Rally
        {T::Cloth,T::Polymer,T::Polymer,T::Polymer,{.11f,.125f,.14f},44,12,49,419,414}, // van
        {T::Perforated,T::Hide,T::Walnut,T::Hide,{.53f,.32f,.15f},27, 5,60,399,420}, // EV
        {T::Quilted,T::Hide,T::Walnut,T::Hide,{.29f,.104f,.036f},43,32,63,393,385}, // sedan
        {T::Perforated,T::Hide,T::Carbon,T::Perforated,{.095f,.106f,.126f},31,19,65,380,370}, // wagon
        {T::Cloth,T::Polymer,T::Brushed,T::Hide,{.26f,.30f,.29f},55, 0,55,373,363}, // SUV
        {T::Plaid,T::Polymer,T::Polymer,T::Polymer,{.12f,.121f,.115f},29,0,60,425,407}, // truck
        {T::Cloth,T::Polymer,T::Polymer,T::Polymer,{.055f,.098f,.105f},38,8,43,480,387}, // bus
        {T::Perforated,T::Suede,T::Carbon,T::Hide,{.62f,.148f,.014f},26,39,81,381,358}, // Vortice
        {T::Quilted,T::Hide,T::Brushed,T::Perforated,{.20f,.21f,.23f},18,47,56,376,393}, // Arco
        {T::Hide,T::Suede,T::Hide,T::Hide,{.47f,.204f,.069f},59,0,56,363,354}, // Cuneo
        {T::Perforated,T::Hide,T::Brushed,T::Perforated,{.216f,.225f,.236f},35,17,71,392,364}, // Saetta
        {T::Suede,T::Suede,T::Carbon,T::Suede,{.068f,.071f,.076f},25,58,69,377,343}, // Tempesta
        {T::Hide,T::Hide,T::Hide,T::Hide,{.41f,.166f,.052f},40,2,51,351,342}, // Riviera
        {T::Suede,T::Suede,T::Carbon,T::Perforated,{.085f,.07f,.069f},21,42,80,355,347}, // Fiamma
        {T::Suede,T::Suede,T::Carbon,T::Suede,{.136f,.14f,.15f},23,69,78,388,395}, // Meridian
        {T::Quilted,T::Hide,T::Brushed,T::Hide,{.408f,.377f,.33f},49,41,94,403,369}, // Monarque
        {T::Plaid,T::Hide,T::Lacquer,T::Hide,{.035f,.036f,.042f},36,0,67,365,336}, // Luft75
        {T::Perforated,T::Hide,T::Carbon,T::Suede,{.072f,.08f,.10f},48,32,66,404,396}, // Falke
        {T::Perforated,T::Hide,T::Brushed,T::Perforated,{.286f,.298f,.31f},43,13,77,394,371}, // Stallion
        {T::Hide,T::Polymer,T::Walnut,T::Walnut,{.34f,.143f,.045f},64,0,61,347,354}, // Comet
        {T::Cloth,T::Suede,T::Lacquer,T::Hide,{.042f,.045f,.055f},38,62,74,365,348}, // Kairo
        {T::Perforated,T::Polymer,T::Polymer,T::Perforated,{.072f,.082f,.096f},45,53,87,357,379}, // Shiden
        {T::Hide,T::Hide,T::Lacquer,T::Hide,{.153f,.023f,.018f},32,29,68,372,368}, // Sora
        {T::Quilted,T::Hide,T::Walnut,T::Walnut,{.216f,.085f,.023f},57, 8,58,407,356}, // Regent
        {T::Perforated,T::Hide,T::Lacquer,T::Hide,{.232f,.014f,.018f},29, 3,69,392,387}, // Flux
        {T::Perforated,T::Suede,T::Lacquer,T::Hide,{.65f,.69f,.71f},38,0,55,413,425}, // Vector
        {T::Cloth,T::Polymer,T::Brushed,T::Hide,{.18f,.184f,.19f},29,34,73,402,386} // Summit
    };
    static_assert(sizeof(trim)/sizeof(trim[0])==int(CarKind::Count));
    return trim[unsigned(kind)<unsigned(CarKind::Count)?int(kind):0];
}
void cover(SimpleMeshData& m,size_t start,Cover type) {
    for(size_t i=start;i<m.verts.size();++i) m.verts[i].uv[0]=-float(type);
}
void finishCabin(SimpleMeshData& mesh,CarKind kind,bool wheel,const CabinLive* live=nullptr) {
    const auto& style=trimFor(kind);
    for(auto& v:mesh.verts) {
        if(v.uv[0]<=-16.f) continue;
        auto matches=[&](Vec3 c){return lengthSq(v.col-c)<.0000001f;};
        Cover mat=wheel?style.grip:style.dash;
        if(live) {
            bool told=false;
            for(const auto& c:live->covers) if(matches(c.first)) {mat=Cover(c.second);told=true;break;}
            if(told) {v.uv[0]=-float(mat);continue;}
        }
        if(kind==CarKind::Shiden && matches(Vec3(.104f,.112f,.131f)))mat=Cover::Perforated;
        else if(kind==CarKind::Shiden && matches(Vec3(.61f,.044f,.030f)))mat=Cover::Cloth;
        else if(kind==CarKind::Shiden && matches(Vec3(.052f,.054f,.062f)))mat=Cover::Hide;
        else if(kind==CarKind::Stallion && matches(Vec3(.060f,.057f,.056f)))mat=Cover::Suede;
        else if(kind==CarKind::Stallion && matches(Vec3(.56f,.021f,.016f)))mat=Cover::Cloth;
        else if((kind==CarKind::Fiamma || kind==CarKind::Meridian || kind==CarKind::Falke) &&
           matches(Vec3(.032f,.036f,.042f)))mat=Cover::Carbon;
        else if(kind==CarKind::Meridian && matches(Vec3(.67f,.020f,.006f)))mat=Cover::Lacquer;
        else if(matches(kChrome) || matches(Vec3(.27f,.30f,.335f)) || matches(Vec3(.47f,.51f,.57f)))
            mat=Cover::Brushed;
        else if(matches(Vec3(.005f,.009f,.014f)) || matches(Vec3(.009f,.012f,.016f)))mat=Cover::Lacquer;
        else if(matches(Vec3(.074f,.077f,.083f)))mat=Cover::Suede;
        else if(matches(Vec3(.89f,.246f,.015f)) || matches(Vec3(.22f,.009f,.015f)))mat=Cover::Perforated;
        else if(matches(Vec3(.40f,.018f,.023f)) || matches(cockpitStyle(kind).hide))mat=Cover::Hide;
        else if(matches(Vec3(.022f,.027f,.033f)) || matches(Vec3(.052f,.060f,.070f)))mat=Cover::Polymer;
        v.uv[0]=-float(mat);
    }
}
}
