// A periodic volume of noise in XZ slices with manual interpolation along Y.
Texture2DArray<float2> gCloudNoise : register(t18);
SamplerState gCloudWrap : register(s4);
Texture2D<float2> gSunMask : register(t19);
SamplerState gAirClamp : register(s5);

float2 cloudNoise(float3 uvw)
{
    float y = frac(uvw.y) * 64.0 - 0.5;
    int layer = (int)floor(y);
    float2 lo = gCloudNoise.SampleLevel(gCloudWrap, float3(uvw.xz, layer & 63), 0);
    float2 hi = gCloudNoise.SampleLevel(gCloudWrap, float3(uvw.xz, (layer + 1) & 63), 0);
    return lerp(lo, hi, frac(y));
}

// Same footprint as Weather::weatherAt. The camera can sit in clear air
// while a column of rain crosses another part of town.
float stormCell(float2 xz)
{
    if (gCells.z == 0.0) return 0;
    float2 delta = xz - gCells.xy;
    delta -= 3200.0 * round(delta / 3200.0);
    return 1.0 - smoothstep(.28, 1.0, length(delta / float2(560,420)));
}

// Outside the local weather map let the distant sky converge to the
// regional forecast. Otherwise an oblique ray sees the same cell many times.
float localStorm(float2 xz)
{
    return stormCell(xz) * (1.0 - smoothstep(1300,2250,length(xz-gCamPos.xz)));
}

float regionalCover() { return lerp(gClouds.x, gCells.w, gCells.z); }
float cloudBase(float cover) { return lerp(1050.0, 620.0, cover); }
static const float cloudDepth = 880.0;

// Extinction in inverse metres. Independent motion at different scales
// grows and breaks up the lobes. Light rays only sample the larger ones.
float cloudDensity(float3 world, float detail)
{
    float cell = localStorm(world.xz);
    float cover = lerp(regionalCover(), 1.0, cell);
    float3 p = world - float3(gClouds.y, cloudBase(cover), gClouds.z);
    float h = saturate(p.y / cloudDepth);
    float3 uvw = p / 5200.0 + float3(.35, .41, .22);
    uvw.y += dot(uvw.xz, float2(.23, -.31));
    uvw.y += sin(uvw.x*7.0 + uvw.z*4.0 + gClouds.w*.019) * .055;
    float2 n = cloudNoise(uvw);
    float shape = dot(n, float2(.70, .30)) - (.70 - .35 * cover) + .08 * cell;
    shape -= .34 * (1.0 - smoothstep(0.0, .24, h)) + .34 * h*h*h;
    if (detail > 0.0 && shape > -.18)
    {
        uvw.y -= gClouds.w * .00024;
        float2 medium = cloudNoise(uvw.zxy * 3.71);
        shape += min(1.0, detail * 2.0) * dot(medium - .5, float2(.16, .21));
        if (detail > .5)
        {
            float2 fine = cloudNoise(uvw.yzx * 12.93 + medium.x * .14);
            float2 edge = cloudNoise(uvw * 34.21 + fine.y * .09);
            shape += (detail * 2.0 - 1.0) * (dot(fine - .5, float2(.08,.10))
                                           + dot(edge - .5, float2(.04,.05)));
        }
    }
    float extinction = (.011 + .004 * cover) * smoothstep(0.0, .05, cover);
    return extinction * saturate(7.0 * shape) * smoothstep(0.0,.12,h) * (1.0-smoothstep(.75,1.0,h));
}

// Wind-sheared cirrus and a slower anvil deck behind the low cloud volume.
void highClouds(float3 d, inout float3 sky, inout float3 disc)
{
    if (d.y < .035) return;
    float2 high = gCamPos.xz + d.xz * (5400.0 - gCamPos.y) / d.y - gClouds.yz * 1.75;
    float2 uv = float2(dot(high,float2(.8,.6)),dot(high,float2(-.6,.8))) / float2(37000,8500);
    float curl = cloudNoise(float3(high / 14600.0, .43)).x;
    float fibers = cloudNoise(float3(uv.x, .11 + curl * .18, uv.y + curl * .42)).r;
    fibers += .24 * cloudNoise(float3(uv.x * 2.8, curl, uv.y * 5.5)).r;
    float wisps = smoothstep(.60,.94,fibers) * smoothstep(.06,.35,d.y) * .38;
    sky = lerp(sky, gSky.rgb*.73 + gLightColor.rgb*.84, wisps);
    disc *= 1.0 - wisps;

    float2 anvil = gCamPos.xz + d.xz * (2200.0 - gCamPos.y)/d.y;
    float storm = max(smoothstep(.48, .98, regionalCover()),localStorm(anvil));
    if (storm <= 0.0) return;
    float tau = 0.0;
    [unroll] for (int i = 0; i < 5; ++i)
    {
        float3 p = gCamPos.xyz + d * ((2050.0 + i * 280.0 - gCamPos.y) / d.y);
        p.xz -= gClouds.yz * 1.25;
        float2 n = cloudNoise(p / 9400.0);
        tau += storm * saturate(n.r + .45*n.g - .54) * (1.0 - abs(i-2)*.27);
    }
    float tr = exp(-tau / max(.28,d.y));
    sky = lerp(gSky.rgb*.52 + gLightColor.rgb*.17, sky, tr);
    disc *= tr;
}

// Texel-aligned 4 km map. Red is sunlight reaching the ground, green is
// precipitation. Project each receiver back to the ground along the sun ray.
float2 maskCentre() { return floor(gCamPos.xz / 16.0) * 16.0; }
float2 maskUV(float2 xz) { return (xz - maskCentre()) / 4096.0 + .5; }
float2 sunSlope() { return gLightDir.xz / max(.09, gLightDir.y); }
float cloudSun(float3 p)
{
    float2 uv = maskUV(p.xz - sunSlope() * p.y);
    float edge = max(abs(uv.x-.5),abs(uv.y-.5));
    return lerp(gSunMask.SampleLevel(gAirClamp, uv, 0).r, .65, smoothstep(.43,.5,edge));
}
float cloudVisibility(float3 p)
{
    if (gClouds.x + gCells.z <= 0.0) return 1.0;
    return lerp(1.0, cloudSun(p), .76 * gLightColor.w);
}

float2 projectClouds(float2 xz)
{
    float start = cloudBase(lerp(regionalCover(),1.0,gCells.z));
    float dy = (cloudBase(regionalCover()) + cloudDepth - start) / 18.0;
    float optical = 0.0;
    [loop] for (int i = 0; i < 18; ++i)
    {
        float y = start + (i+.5)*dy;
        float2 q = xz + sunSlope()*y;
        optical += cloudDensity(float3(q.x,y,q.y), .5) * dy;
    }
    float sun = exp(-optical / max(.09,gLightDir.y));
    float2 q = (xz - gClouds.yz) / 2200.0;
    float curtains = cloudNoise(float3(q.x, .26, q.y)).r;
    float streak = cloudNoise(float3(q.x*4.2, .73, q.y*4.2)).r;
    // Use the temperature and precipitation of this column, even when the
    // observer has entered or left the downpour.
    float cell = localStorm(xz);
    float temp = lerp(gPrecip.z, gPrecip.w, cell);
    float rain = lerp(gPrecip.x, gPrecip.y, cell) * saturate((temp + 2.0)*.25);
    rain *= lerp(smoothstep(.32,.71,curtains),1.0,cell) * saturate(.38 + streak*.92);
    return float2(sun, rain);
}

float3 cloudSky(float3 ray, float3 sky, float3 disc, float jitter)
{
    float cover = regionalCover();
    float base = cloudBase(lerp(cover,1.0,gCells.z));
    float dy = (ray.y < 0 ? -1.0 : 1.0) * max(abs(ray.y), 1e-5);
    float2 planes = (float2(base,cloudBase(cover)+cloudDepth)-gCamPos.y) / dy;
    float start = max(0.0, min(planes.x, planes.y));
    float end = min(18000.0, max(planes.x, planes.y));
    if (end <= start) return sky + disc;

    float cosSun = saturate(dot(ray, gLightDir.xyz));
    float phase = 1.1 + .55 * pow(cosSun, 5.0) + 2.0 * pow(cosSun, 32.0);
    float3 direct = gLightColor.rgb * phase;
    float3 ambient = gSky.rgb * float3(.92, .97, 1.0);
    float hazeDensity = .000055 + .0017 * pow(saturate(gAtmos.x), 4.0);
    float span = end - start;
    int steps = (int)clamp(ceil(span / 38.0), 28.0, 72.0);
    float stride = span / steps;
    float detail = 1.0 - smoothstep(36.0, 135.0, stride);
    jitter = lerp(.5, jitter, .25 + .45 * detail);
    float trans = 1.0;
    float3 scattered = 0.0;
    [loop] for (int i = 0; i < steps && trans > .006; ++i)
    {
        float t = start + stride * (i + jitter);
        float3 p = gCamPos.xyz + ray * t;
        float density = cloudDensity(p, detail);
        if (density <= 0.0) continue;
        float3 L = gLightDir.xyz;
        float depth = 70.0 * cloudDensity(p + L * 35.0, .5)
                    + 140.0 * cloudDensity(p + L * 140.0, .5)
                    + 280.0 * cloudDensity(p + L * 350.0, 0.0)
                    + 480.0 * cloudDensity(p + L * 730.0, 0.0);
        float sun = exp(-depth);
        float diffuse = exp(-.18 * depth);
        float cell = localStorm(p.xz);
        float h = (p.y - cloudBase(lerp(cover,1.0,cell))) / cloudDepth;
        float3 light = ambient * (.35 + .84 * saturate(h)) + direct * (.82 * sun + .38 * diffuse);
        light *= 1.0 - .45 * cell;
        if (gWet.z > 0.0)
        {
            float3 delta = p - (gBolt.xyz + float3(0, 840, 0));
            light += float3(4,5,8) * gWet.z * exp(-dot(delta,delta) / 170000.0);
        }
        float haze = max(smoothstep(6000.0,18000.0,t), 1.0-exp(-t*hazeDensity));
        float opacity = 1.0 - exp(-density * stride);
        scattered += trans * opacity * lerp(light, sky, haze);
        trans *= 1.0 - opacity;
    }
    return scattered + trans * (sky + disc);
}
