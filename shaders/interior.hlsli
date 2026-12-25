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

// The round version, for what is not furniture.
void roomEgg(float3 origin, float3 ray, float3 center, float3 radii,
             float3 paint, inout float hit, inout float3 surface)
{
    float3 o = (origin-center)/radii, d = ray/radii;
    float a = dot(d,d), b = dot(o,d), under = b*b-a*(dot(o,o)-1);
    if (under<=0) return;
    float t = (-b-sqrt(under))/a;
    if (t>0 && t<hit)
    {
        float3 n = normalize((o+d*t)/radii);
        hit = t;
        surface = paint*(.80+.38*n.y-.28*n.z);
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
    float3 plaster = lerp(float3(.56,.57,.55),float3(.66,.56,.44),seed.y);
    float3 accent = seed.z<.34 ? float3(.085,.095,.115) : seed.z<.67 ? float3(.30,.215,.145) : float3(.21,.235,.20);
    bool boutique = store && !bookseller && !cafe;
    if (store) plaster = lerp(float3(.40,.39,.37),float3(.52,.47,.40),seed.y);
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
        if (boutique)
        {
            // Goods on lit shelves: small, many, and no two the same.
            float2 shelf = wall-float2(0,1.30);
            float2 cell = float2(shelf.x*5.5, shelf.y*2.1);
            float id = weatherHash(floor(cell)+seed.xy*9);
            float2 local = frac(cell);
            float3 goods = lerp(float3(.10,.09,.085),float3(.58,.50,.40),frac(id*7.3));
            if (frac(id*3.7)>.80) goods = lerp(float3(.34,.07,.05),float3(.08,.16,.24),frac(id*13));
            float3 contents = lerp(plaster*.85,plaster*1.30,local.y);
            float2 item = abs(local-float2(.5,.10+.30*frac(id*5)));
            if (item.x<.18+.20*frac(id*11) && item.y<.07+.25*frac(id*5)) contents = goods*(.75+.5*local.y);
            if (local.y<.055) contents = wood*.8;
            surface = lerp(surface,contents,roomRect(shelf,float2(1.55,1.15),feather));
        }
        else if (bookseller || (!store && back && seed.x>.57))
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

    if (cafe)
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
    else if (boutique)
    {
        // Two dress forms in the window and a low table of folded stock.
        for (int k=0;k<2;++k)
        {
            float x = (k ? .62 : -.55)+.16*(seed.x-.5);
            float3 cloth = frac(seed.w*7+k*.37)<.5 ? accent*1.5 : float3(.50,.44,.36)*(.6+.6*frac(seed.y*5+k*.4));
            roomBox(origin,invRay,float3(x,.40,.74),float3(.020,.40,.020),wood*.3,hit,surface);
            roomEgg(origin,ray,float3(x,.92,.74),float3(.185,.40,.120),cloth*.8,hit,surface);
            roomEgg(origin,ray,float3(x,1.26,.74),float3(.200,.27,.115),cloth,hit,surface);
            roomEgg(origin,ray,float3(x,1.40,.74),float3(.225,.085,.085),cloth,hit,surface);
            roomEgg(origin,ray,float3(x,1.52,.74),float3(.050,.120,.050),plaster*.8,hit,surface);
            roomEgg(origin,ray,float3(x,1.70,.74),float3(.075,.110,.090),plaster*.9,hit,surface);
        }
        roomBox(origin,invRay,float3(.05,.36,1.75),float3(.80,.36,.38),wood*.8,hit,surface);
        roomBox(origin,invRay,float3(-.36,.80,1.75),float3(.20,.08,.24),accent*1.3,hit,surface);
        roomBox(origin,invRay,float3(.20,.78,1.75),float3(.19,.06,.24),plaster,hit,surface);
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

    float3 pos = origin+ray*hit;
    // Corners and undersides are darker than open wall, whatever the lamp does.
    surface *= lerp(.55,1,smoothstep(0,.55,pos.y))*lerp(.62,1,smoothstep(0,.40,W-abs(pos.x)));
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
        float edgeY = 1.03-.57*seed.z;
        float stripe = .75+.18*cos(clothUV.y*145);
        surface = lerp(surface,plaster*stripe,smoothstep(edgeY-.015,edgeY+.015,clothUV.y));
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
                            float2 uv, float3 data, float mask, float night, float distanceM,
                            float ao)
{
    float2 id = floor(uv);
    float4 seed = float4(weatherHash(id),weatherHash(id.yx+17.5),
                         weatherHash(id+36.3),weatherHash(id.yx+3.5));
    float3 dims = data*16;
    bool office = dims.z>2.5 && dims.z<3.5, store = dims.z>3.5;
    float lit = store ? 1 : step(office ? .62 : .49, seed.w);
    float3 light = lerp(float3(1,.55,.26),float3(.66,.84,1),office ? seed.y : seed.y*.46);
    float3 irradiance = lerp(float3(.13,.15,.175),float3(.009,.016,.025),night)
                      + light*lit*(.13+.71*night);
    float3 incident = normalize(wpos-gCamPos.xyz);
    float cosine = saturate(-dot(incident,normal));
    float2 slope = float2(dot(incident,tangent),dot(incident,cross(normal,tangent))) /
                   max(cosine,.035);
    float3 room = lerp(float3(.23,.24,.25),float3(.62,.55,.43),seed.x);
    float detail = 1-smoothstep(24,54,distanceM);
    [branch] if (detail>.001 && mask>.01 && cosine>.08)
    {
        float3 inside = furnishedRoom(dims.xy,frac(uv),slope,seed,dims.z,lit,
                                      max(.012,distanceM*.00175));
        room = lerp(room,inside,detail);
    }
    // No two panes of a wall hang quite true. A degree of tilt each is what
    // breaks one reflection into the patchwork a glass front really shows.
    float3 up2 = cross(normal,tangent);
    float3 paneN = normalize(normal + tangent*((seed.y-.5)*.050) + up2*((seed.z-.5)*.042));
    float3 mirror = reflect(incident,paneN);
    // Office glass is coated to keep the sun out, a shop window is not.
    float f0 = office ? .17+.10*seed.x : store ? .085 : .095;
    float F = f0 + (1-f0)*pow(1-saturate(-dot(incident,paneN)),5);
    float3 sky = streetMirror(wpos,mirror,.6,.6)*gIblParams.y;
    float3 L = gLightDir.xyz;
    float glint = pow(saturate(dot(mirror,L)),1800)*90 + pow(saturate(dot(mirror,L)),160)*1.1;
    float facing = saturate(dot(normal,L));
    float lee = shadowFactor(wpos,normal,facing)*smoothstep(.03,.15,facing);
    float3 pane = irradiance*room*(1-F)*lerp(1,.80,office) + sky*F*lerp(.45,1,ao)
                + gLightColor.rgb*glint*F*lee;
    // All pane or all sash: a trace of the wall's own shading is enough to put
    // its grazing sun, a hundred times brighter than the room, on the glass.
    return lerp(reflection,pane,smoothstep(.05,.80,mask));
}

#endif
