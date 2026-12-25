// Interior mapping for the CityRender window batch. Each pixel starts at
// the glass, in metres. +Z is into the room. The frame stays on the facade.
// No extra texture, draw, geometry, or ray marching is required.
#ifndef PM_INTERIOR_HLSLI
#define PM_INTERIOR_HLSLI

float roomRect(float2 p, float2 halfSize, float feather)
{
    float2 d = abs(p) - halfSize;
    return saturate(.5 - max(d.x,d.y) / feather);
}

// Ray/slab intersection gives chairs and tables real top and side faces.
// invRay is finite and shared by the room and all its furniture.
void roomBox(float3 origin, float3 invRay, float3 center, float3 halfSize,
             float3 paint, inout float hit, inout float3 surface)
{
    float3 mid = (center-origin)*invRay;
    float3 extent = halfSize*abs(invRay);
    float3 a = mid-extent, b = mid+extent;
    float t = max(max(a.x,a.y),a.z);
    if (t>0 && t<min(hit,min(min(b.x,b.y),b.z)))
    {
        float gain = a.y>=t ? (invRay.y<0 ? 1.32 : .52) : a.x>=t ? .68 : .90;
        hit=t;
        surface=paint*gain;
    }
}

float3 furnishedRoom(float2 aperture, float2 uv, float2 slope, float4 seed,
                     float kind, float lit, float feather)
{
    bool office = kind>2.5 && kind<3.5;
    bool store = kind>3.5, bookseller = store && kind<4.5;
    bool cafe = kind>4.5 && kind<5.5;
    float H = max(2.80,aperture.y+.70);
    float W = 1.65+.68*seed.x;
    float D = 2.75+1.55*seed.y;
    float3 origin = float3((uv-.5)*aperture + float2(0,.5*H),0);
    // Mirror the entire layout, including the camera ray, in some units.
    if (seed.z<.5) { origin.x=-origin.x; slope.x=-slope.x; }
    float3 ray = float3(slope,1);
    float3 invRay = (step(0,ray)*2-1)/max(abs(ray),.0001);
    float2 edge = float2(slope.x>=0 ? W : -W, slope.y>=0 ? H : 0);
    float2 times = (edge-origin.xy)*invRay.xy;
    float hit = min(D,min(times.x,times.y));
    float3 p = origin + ray*hit;
    float3 plaster = lerp(float3(.62,.68,.67),float3(.92,.66,.43),seed.y);
    float3 accent = lerp(float3(.12,.34,.32),float3(.65,.18,.08),seed.z);
    float3 wood = float3(.35,.175,.095);
    float3 surface;
    float3 lamp = float3(.26,H-.49,1.36);
    if (times.y<hit+.0001 && times.y<D)
    {
        if (slope.y>0)
        {
            // Lit ceiling with a soft pool over the pendant.
            float2 d = p.xz-lamp.xz;
            surface = float3(.64,.60,.56)*(.72+.80*lit/(.26+dot(d,d)));
            if (office || bookseller)
            {
                float2 tile = abs(frac(p.xz*.86)-.5);
                surface *= 1-.22*smoothstep(.465,.50,max(tile.x,tile.y));
                surface += roomRect(tile,float2(.26,.12),feather)*(.16+1.35*lit);
            }
        }
        else
        {
            float2 board = abs(frac(float2(p.x*4,p.z*.60+floor(p.x*4)*.45))-.5);
            surface = wood*(.75-.18*smoothstep(.43,.50,max(board.x,board.y)));
            surface = lerp(surface,accent*.7,roomRect(p.xz-float2(0,1.55),float2(1.07,.71),feather));
        }
    }
    else
    {
        bool back = times.x>=D;
        float2 wall = float2(back ? p.x : (p.z-D*.5),p.y);
        surface = plaster * (back ? .94 : .69);
        float seam = min(p.y,H-p.y);
        surface *= lerp(.36,1.0,smoothstep(.02,.31,seam));
        if (seam<.085) surface = wood*.65;
        float2 art = wall-float2(.22,1.72);
        if (bookseller || (!store && back && seed.x>.57))
        {
            // A bank of shelves, with gaps and uneven books and cartons.
            float2 shelf = wall-float2(0,1.26);
            float2 cell = float2(shelf.x*8.0, shelf.y*2.4);
            float id = weatherHash(floor(cell)+seed.xy);
            float2 local = frac(cell);
            float3 books = lerp(accent,float3(.95,.78,.54),frac(id*3));
            if (id<.38) books = float3(.16,.31,.40);
            books *= .83 + .14*local.x + .22*roomRect(local-float2(.50,.17),float2(.4,.035),feather);
            float3 contents = local.y<.10 ? wood : wood*.28;
            if (local.y>.10 && local.y<.42+.53*id && local.x>.10 && id>.09)
                contents = books*(.54+.45*id);
            surface = lerp(surface,contents,roomRect(shelf,float2(1.3,1.05),feather));
        }
        else
        {
            // Framed landscape on the far or side wall.
            float3 printColor = art.y>.08*sin(art.x*7+seed.y*5) ? float3(.42,.68,.80) : accent;
            if (length(art-float2(.28,.12))<.104) printColor=float3(1,.73,.34);
            if (seed.x<.28 || kind>5.5) {
                printColor = lerp(plaster,accent,step(0,sin(art.y*12+art.x*5)));
                if (length(art+float2(.20,.03))<.19) printColor=float3(.08,.14,.21);
            }
            float3 frame = lerp(wood*.4,printColor,roomRect(art,float2(.57,.31),feather));
            surface = lerp(surface,frame,roomRect(art,float2(.63,.37),feather));
        }
    }

    if (cafe && seed.x<.68)
    {
        // A recessed pastry case. Both shelves are behind the window and
        // the counter front masks the bottom shelf at a grazing angle.
        roomBox(origin,invRay,float3(0,.37,1.18),float3(1.49,.37,.45),wood*.71,hit,surface);
        roomBox(origin,invRay,float3(0,.76,1.18),float3(1.54,.043,.49),plaster,hit,surface);
        if (hit>.94) {
            float2 q=origin.xy+slope*.94;
            float2 cell=q*float2(3.45,3.8);
            float2 f=frac(cell)-.5;
            float hue=weatherHash(floor(cell)+seed.zw);
            float band=roomRect(q-float2(0,1.054),float2(1.44,.263),feather);
            float bun=length((f+float2(0,.10))*float2(2.38,3.28));
            float3 crust=lerp(float3(.43,.119,.032),float3(1,.66,.242),hue);
            surface=lerp(surface,crust*(1.1+.44*f.y),band*(1-smoothstep(.86,1.07,bun)));
            float shelf=1-smoothstep(.031,.079,abs(f.y+.443));
            surface=lerp(surface,float3(.76,.58,.35),band*shelf);
            float lid=roomRect(q-float2(0,1.34),float2(1.46,.027),feather);
            surface=lerp(surface,float3(1.8,1.21,.54),lid);
        }
    }
    else if (cafe)
    {
        // A small table with a potted plant between the glass and the art.
        roomBox(origin,invRay,float3(0,.42,1.16),float3(.084,.42,.084),wood,hit,surface);
        roomBox(origin,invRay,float3(0,.86,1.16),float3(.62,.045,.45),wood,hit,surface);
        roomBox(origin,invRay,float3(0,1.02,1.16),float3(.12,.12,.12),
                float3(.82,.32,.18),hit,surface);
        if (hit>1.16)
        {
            float2 q = origin.xy+slope*1.16-float2(0,1.10);
            float2 leaf = float2(abs(q.x)-q.y*.55,q.y);
            float a = length((leaf-float2(0,.24))*float2(10,5));
            float b = length((q-float2(0,.30))*float2(11,3.7));
            surface = lerp(surface,float3(.068,.26,.105),1-smoothstep(.89,1.02,min(a,b)));
        }
    }
    else if (bookseller || office || (!store && seed.x>.70))
    {
        // Counter or work desk, screen and display stand.
        float desk = store ? 1.02 : .79;
        roomBox(origin,invRay,float3(0,.5*desk,1.62),float3(1.02,.5*desk,.36),
                wood,hit,surface);
        roomBox(origin,invRay,float3(0,desk,1.62),float3(1.11,.055,.44),
                plaster*.85,hit,surface);
        roomBox(origin,invRay,float3(-.22,desk+.17,1.57),float3(.045,.17,.04),
                wood*.3,hit,surface);
        roomBox(origin,invRay,float3(-.22,desk+.43,1.57),float3(.39,.23,.056),
                store ? accent : float3(.065,.16,.23),hit,surface);
        if (office) {
            roomBox(origin,invRay,float3(.41,.46,2.24),float3(.32,.071,.29),wood*.42,hit,surface);
            roomBox(origin,invRay,float3(.41,.83,2.49),float3(.29,.39,.061),accent*.48,hit,surface);
            roomBox(origin,invRay,float3(.41,.245,2.24),float3(.061,.22,.061),wood*.48,hit,surface);
        }
    }
    else
    {
        // Upholstered sofa with a separate back, arms and a small cushion.
        roomBox(origin,invRay,float3(-.18,.29,1.97),float3(1.02,.23,.44),
                accent*.77,hit,surface);
        roomBox(origin,invRay,float3(-.18,.76,2.30),float3(1.02,.32,.13),
                accent,hit,surface);
        roomBox(origin,invRay,float3(-.55,.73,2.03),float3(.24,.23,.12),
                plaster,hit,surface);
        roomBox(origin,invRay,float3(.77,.54,1.96),float3(.12,.22,.44),
                accent,hit,surface);
    }

    if (bookseller && hit>1.11) {
        // Different coloured labels, tall necks and lids on the display counter.
        float2 q=origin.xy+slope*1.11;
        float cell=q.x*5.6;
        float brand=weatherHash(float2(floor(cell),seed.y));
        float cap=1.31+.112*brand;
        float profile=lerp(.32,.145,smoothstep(cap-.115,cap-.066,q.y));
        float bottle=roomRect(float2(frac(cell)-.5,q.y-(cap+1.075)*.5),
                              float2(profile,(cap-1.075)*.5),feather);
        float3 tint=lerp(float3(.084,.24,.14),float3(.59,.14,.03),brand);
        tint=lerp(tint,float3(.94,.78,.45),step(abs(q.y-1.19),.045));
        surface=lerp(surface,tint,bottle*step(abs(q.x),.96));
    }
    float3 pos = origin+ray*hit;
    float3 toLight = pos-lamp;
    surface *= .63+.50*(1-saturate(hit/D)) + lit*.82/(.53+dot(toLight,toLight));
    if (!office && !bookseller && hit>lamp.z)
    {
        float2 q = origin.xy + slope*lamp.z - lamp.xy;
        float cord = roomRect(q-float2(0,.28),float2(.009,.28),feather);
        float shade = roomRect(q,float2(.235-q.y*.42,.128),feather);
        surface = lerp(surface,wood*.3,cord);
        surface = lerp(surface,float3(1,.78,.48)*(.89+2.6*lit),shade);
    }

    // Curtains are just behind the sash, so at oblique views they uncover
    // different parts of the furniture. Offices use roller blinds.
    float2 clothUV = uv + slope*.115/aperture;
    if (office)
    {
        // Venetian slats and their bottom rail sit behind the glazing.
        // Integrate the stripes into a plain shade as their pitch gets small.
        float lift = 1.08-.84*seed.z;
        float offset = (clothUV.y-lift)*aperture.y;
        float slats = 1-smoothstep(.014,.032,feather);
        float face = .82+.23*slats*cos(offset*(6.283185/.061));
        float tilt = lerp(.28,.93,seed.w);
        float3 shade = lerp(float3(.87,.88,.84),plaster,.54)*face;
        float cover = smoothstep(-feather,feather,offset)*tilt;
        float rail = 1-smoothstep(.009,.009+feather,abs(offset));
        surface = lerp(surface,shade,cover);
        surface = lerp(surface,plaster*.38,rail*tilt*slats);
    }
    else if (!store)
    {
        float fold = sin(clothUV.x*98+clothUV.y*1.2);
        float drape = .115 + .26*seed.x*seed.x + .088*abs(clothUV.y-.44) + .009*fold;
        float mask = smoothstep(.493-drape,.507-drape,abs(clothUV.x-.5));
        surface = lerp(surface,lerp(plaster,accent,.38)*(.72+.22*fold),mask);
    }
    return surface;
}

float3 interiorThroughGlass(float3 reflection, float3 wpos, float3 normal, float3 tangent,
                            float2 uv, float3 data, float mask, float night, float distanceM, float3 coating)
{
    float2 id = floor(uv);
    float4 seed = float4(weatherHash(id),weatherHash(id.yx+17.5),
                         weatherHash(id+36.3),weatherHash(id.yx+3.5));
    float3 dims = data*16;
    // CurtainOffice is a continuous tinted glass wall above the retail base.
    bool curtain = dims.z>6.5;
    bool office = curtain || (dims.z>2.5 && dims.z<3.5);
    bool store = !curtain && dims.z>3.5;
    float lit = store ? 1 : step(office ? .62 : .49, seed.w);
    float2 pane = frac(uv);
    float paneY = wpos.y-(pane.y-.5)*dims.y;
    float row = streetHash(float2(floor(paneY+.5),floor(dot(normal,wpos)+.5)));
    if (office) lit=step(.55,.6*row+.4*seed.w);
    float3 light = lerp(float3(1,.55,.26),float3(.66,.84,1),office ? seed.y : seed.y*.46);
    float3 irradiance = lerp(float3(.21,.24,.28),float3(.009,.016,.025),night)
                      + light*lit*(.13+.71*night);
    float3 incident = normalize(wpos-gCamPos.xyz);
    float cosine = saturate(-dot(incident,normal));
    float2 slope = float2(dot(incident,tangent),dot(incident,cross(normal,tangent))) /
                   max(cosine,.035);
    float3 room = lerp(float3(.23,.24,.25),float3(.62,.55,.43),seed.x);
    float detail = 1-smoothstep(24,54,distanceM);
    [branch] if (detail>.001 && mask>.01 && cosine>.08)
    {
        float3 inside = furnishedRoom(dims.xy,pane,slope,seed,curtain ? 3 : dims.z,lit,
                                      max(.012,distanceM*.00175));
        room = lerp(room,inside,detail);
    }
    if (skylineActive())
        return skylineGlass(reflection,wpos,normalize(normal),normalize(tangent),pane,dims.xy,
                            seed,dims.z,row,mask,night,distanceM,incident,room,irradiance,lit,coating);
    // Keep grazing reflections and all sash details in the standard PBR pass.
    float through = mask * smoothstep(.08,.48,cosine);
    if (office) {
        // A continuous reflection of the sky bends around the corner panes.
        // Keep the environment in linear light, before exposure and fog.
        float3 r=reflect(incident,normalize(normal));
        float3 sky=gSpecular.SampleLevel(gIblSamp,r,.85).rgb;
        // Neighbouring glass units share a coating batch per storey.
        float batch = .63*row+.37*seed.x;
        float3 tint=curtain ? lerp(float3(.34,.70,.91),float3(.68,.93,.90),batch)
                            : lerp(float3(.73,.83,.95),float3(.94,.92,.85),batch);
        float horizon=smoothstep(-.18,.65,r.y);
        float fresnel=pow(1-cosine,4);
        float strength=(curtain ? .24 : .075)*(.38+.62*horizon+.35*fresnel);
        reflection=lerp(reflection,reflection*tint,mask);
        reflection+=mask*sky*tint*strength*(.67+.37*row+.19*seed.x);
        // The recess shadows the edges and the transom. At a distance
        // preserve uneven blinds instead of replacing each bay with a light.
        float2 edge=min(pane,1-pane)*dims.xy;
        float reveal=smoothstep(0,.16,min(edge.x,edge.y));
        float blind=smoothstep(1.04-.84*seed.z,1.12-.84*seed.z,pane.y);
        room=lerp(room,float3(.60,.61,.58),blind*(1-detail)*(.28+.65*seed.w));
        room*=lerp(.48,1.,reveal);
        float day=curtain ? .31+.27*seed.y : .57+.19*seed.y;
        through*=lerp(day,.90,night);
        irradiance+=light*lit*(1-night)*(curtain?.23:.09);
    }
    // The street probe also holds the facing buildings, shop lights and
    // posters. Use the same depth correction as vehicle glass near the camera.
    float3 viewRay=reflect(incident,normal);
    float fresnelEdge=pow(1-cosine,3);
    float3 result=reflection*(1-.64*through) + irradiance*room*through;
    [branch] if(mask>.01 && distanceM<58) {
        float2 edgeM=min(pane,1-pane)*dims.xy;
        float dust=1-smoothstep(.015,.134,min(edgeM.x,edgeM.y));
        float2 wallUV=float2(dot(wpos,tangent),wpos.y);
        float streak=streetNoise(wallUV*float2(14,1.4)+seed.x);
        float film=dust*(.38+.45*streak)+saturate(gWet.x)*.24*streak;
        float2 bow=sin(6.28318*pane)*lerp(.004,.016,seed.y);
        float3 ray=normalize(viewRay+bow.x*tangent+float3(0,bow.y,0));
        float3 street=streetReflection(wpos,ray,1.12+1.2*film);
        float3 tint=curtain?float3(.59,.83,1):float3(.88,.956,.99);
        float factor=(curtain?.27+.10*seed.x:store?.19:.24)+fresnelEdge*.55;
        factor*=mask*(1-smoothstep(37,58,distanceM));
        result=lerp(result,street*tint,saturate(factor)*(.92-.28*film));
        result+=film*factor*float3(.048,.042,.034);
    }
    return result;
}

#endif
