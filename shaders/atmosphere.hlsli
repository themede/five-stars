// Single scattering in an exponential atmosphere. Approximate slant optical
// paths keep the horizon finite. Wavelength-dependent Rayleigh extinction
// reddens the low sun, aerosol scattering builds the forward lobe.
float miePhase(float mu, float g)
{
    float d = max(.005, 1.0 + g*g - 2.0*g*mu);
    return (1.0 - g*g) / (d*sqrt(d));
}
float3 atmosphereSky(float3 d, float3 background, inout float3 disc)
{
    if (d.y < -.05) return background;
    float up = max(0.0,d.y);
    float mu = clamp(dot(d,gLightDir.xyz),-1.0,1.0);
    float sunHeight = max(0.0,gFog.w);
    float airMass = rsqrt(up*up + .003);
    float solarMass = rsqrt(sunHeight*sunHeight + .0014);
    float3 rayleigh = float3(.047,.109,.266);
    float mie = .014 + .085*gAtmos.x;
    float3 extinction = rayleigh + mie;
    float3 sun = exp(-extinction * (solarMass - 1.0) * .56);
    float3 scattering = rayleigh * (.75*(1.0 + mu*mu)) + mie * miePhase(mu,.79);
    float3 radiance = sun * scattering / extinction * (1.0 - exp(-extinction * airMass));
    float3 sky = gSky.rgb * float3(.18,.30,.51) + radiance * float3(1.16,1.25,1.34);
    float dusk = 1.0 - smoothstep(.0,.39,abs(gFog.w));
    sky *= lerp(float3(1,1,1),float3(1,.57,.31),dusk*exp(-up*2.6));
    sky += float3(1,.21,.035) * dusk * exp(-up*4.5) * (.25 + .85*saturate(mu));
    float visibility = (1.0 - .74*smoothstep(.35,1.0,gClouds.x)) * (1.0-smoothstep(.3,.9,gAtmos.x));
    sky = lerp(background, sky, visibility * gFog.z * smoothstep(-.04,.04,d.y));
    // Keep the bright core narrow even at night. Bloom supplies its halo.
    disc = gLightColor.rgb * (1.0-saturate(gAtmos.x*1.4)) *
           (pow(saturate(mu),17000.0)*23.0 + pow(saturate(mu),420.0)*.32);
    disc *= lerp(float3(1,1,1),sun,gFog.z);
    return sky;
}

// Distance from the view ray to a world-space discharge segment. Both ends
// use a fixed per-strike seed, so the channel stays still during flicker.
float boltSegment(float3 ray, float3 a, float3 b)
{
    float3 axis = b-a;
    float3 perp = axis - ray*dot(axis,ray);
    float t = saturate(-dot(a,perp)/max(dot(perp,perp),.0001));
    float3 v = a+axis*t;
    float depth = dot(v,ray);
    return depth > 0 ? length(v-depth*ray) / max(depth,1.0) : 1.0;
}
float2 boltNoise(float i)
{
    return frac(sin(float2(17.11,43.51)*(i+gBolt.w))*13453.1)-.5;
}
float3 boltPoint(float i)
{
    float2 lateral = boltNoise(i)*32.0 + float2(sin(i*.47),cos(i*.37))*33.0;
    return gBolt.xyz - gCamPos.xyz + float3(lateral.x*min(1.0,i),i*32.0,lateral.y*min(1.0,i));
}
float3 lightning(float3 ray)
{
    if (gWet.z < .002 || gBolt.w <= 0) return 0;
    float3 base = gBolt.xyz-gCamPos.xyz;
    if (dot(base.xz,ray.xz)<0 || abs(ray.x*base.z-ray.z*base.x)>300.0) return 0;
    float mainDist=1, forkDist=1;
    float3 a=boltPoint(0);
    [loop] for (int i=1; i<=26; ++i)
    {
        float3 b=boltPoint(i);
        mainDist=min(mainDist,boltSegment(ray,a,b));
        a=b;
    }
    [loop] for (int f=0; f<4; ++f)
    {
        float3 start=boltPoint(8+f*5);
        float2 side=normalize(base.zx*float2(1,-1)+.001) * ((f%2)==0 ? 1.0 : -1.0);
        a=start;
        [loop] for (int j=1; j<=7; ++j)
        {
            float2 offset=side*(j*18.0) + boltNoise(40+f*8+j)*27.0;
            float3 b=start+float3(offset.x,-j*22.0,offset.y);
            forkDist=min(forkDist,boltSegment(ray,a,b));
            a=b;
        }
    }
    float glow=15.0*exp(-mainDist*860.0) + 2.6*exp(-forkDist*950.0) + .84*exp(-mainDist*64.0);
    return float3(.68,.80,1.0)*glow*gWet.z;
}

// Integrate lit aerosol and rain below the cloud base. Each sample looks up
// the projected cloud shadow along the sun ray and rain along the vertical.
float3 horizonLight()
{
    return lerp(gSky.rgb, gLightColor.rgb, .09) * (1.0 - .22*gAtmos.z);
}

float3 skyWeather(float3 d, float3 sky, float jitter)
{
    if (d.y < 0) return lerp(horizonLight(), sky, smoothstep(.035,.35,-d.y));
    float range = min(1860.0,max(0.0,cloudBase(gClouds.x)-gCamPos.y)/max(.02,d.y));
    float stepLen = range/16.0;
    float sun = 0, rain = 0;
    [loop] for (int i=0; i<16; ++i)
    {
        float3 p = gCamPos.xyz + d*((i+.35+.3*jitter)*stepLen);
        sun += cloudSun(p);
        float2 fall = p.xz + gWind.xz*(p.y*.024);
        rain += gSunMask.SampleLevel(gAirClamp,maskUV(fall),0).g * smoothstep(180,480,stepLen*i);
    }
    float mu = clamp(dot(d,gLightDir.xyz),-1.0,1.0);
    float shafts = sun/16.0 * (.024+.018*miePhase(mu,.77)) * (range/1200.0);
    sky += gLightColor.rgb * shafts * gFog.z * gLightColor.w;
    // Streaks run down the curtain, not across the face of the sky.
    float2 azimuth = d.xz/max(.05,length(d.xz));
    float strand = cloudNoise(float3(azimuth*8.0 + gClouds.yz*.0007, .24+d.y*.32)).r;
    float curtain = 1.0 - exp(-rain * stepLen * (.00075 + .0020*strand));
    float3 drops = gSky.rgb * (.42 + .22*strand) + gLightColor.rgb * (.11*sun/16.0);
    sky = lerp(sky, drops, curtain);
    // Primary bow around the anti-solar direction, visible through droplets
    // in a shower or a distant sunlit rain curtain.
    float moisture = max(curtain,gAtmos.z) * smoothstep(-1.0,2.0,gAtmos.y);
    float daylight = smoothstep(.02,.19,gFog.w) * (1.0-smoothstep(.55,.68,gFog.w));
    float3 band = (-mu - float3(.740,.751,.763)) / .009;
    sky += exp(-band*band) * moisture * daylight * (.10+.24*cloudSun(gCamPos.xyz))
         * (1.0-smoothstep(.6,1.0,gAtmos.z)) * smoothstep(.02,.14,d.y);
    float haze = max(smoothstep(.55,.96,gAtmos.x)*.90, smoothstep(.18,.5,gAtmos.x)*exp(-max(0,d.y)*4));
    return lerp(sky,horizonLight(),max(haze, 1.0-smoothstep(0,.085,d.y)));
}

// March only to the visible surface. Thicker air collects in low terrain
// and above the sea, with drifting pockets and shadowed shafts in streets.
float3 airVolume(float3 c, float3 world, float fog)
{
    float3 delta = world - gCamPos.xyz;
    float dist = length(delta);
    if (dist < .3 || gWaterParams.z >= 1.0) return c;
    float3 fogColour = horizonLight();
    float3 ray = delta/max(.001,dist);
    float mu = dot(ray,gLightDir.xyz);
    float mist = smoothstep(.1,.92,gAtmos.x);
    float shafts = (.025 + .012*miePhase(mu,.71)) * gFog.z;
    float lit=0, amount=0;
    float reach = min(dist,gFog.y);
    float3 stepVec = ray * (reach*.25);
    float sea = waterExists() ? smoothstep(-8,12,waterShoreDist((world.xz+gCamPos.xz)*.5)) : 0;
    if (mist < .02 && sea < .01 && gClouds.x < .11)
        return lerp(c,fogColour,fog);
    [unroll] for (int i=0;i<4;++i)
    {
        float3 p = gCamPos.xyz + stepVec*(i+.5);
        float height = max(0,p.y-(sea>0 ? gWaterParams.x : 0));
        float3 q = (p-float3(gClouds.y,0,gClouds.z)*.31)/float3(215,82,215);
        float n = cloudNoise(q).x;
        float rho = .14 + (mist*2.3+.35*sea)*exp(-height*.14)*(.25+1.65*n);
        float visibility = cloudSun(p);
        if (gCascadeSplits.w > 0 && gFog.z > .01)
        {
            float z = dot(p-gCamPos.xyz,gCamFwd.xyz);
            int cascade = selectCascade(z);
            float4 lp = mul(float4(p,1),gLightViewProj[cascade]);
            float3 sp = lp.xyz / max(lp.w,1e-5);
            float2 uv = sp.xy*float2(.5,-.5)+.5;
            if (z < gCascadeSplits.w && all(uv>=0) && all(uv<=1))
                visibility *= gShadowMap.SampleCmpLevelZero(gShadowSamp,float3(uv,cascade),sp.z-.0004);
        }
        amount += rho;
        lit += rho*visibility;
    }
    float air = 1.0 - saturate(gWaterParams.z);
    float scatter = air * (1.0-exp(-amount*.25*reach*(.0015+.013*mist)));
    float3 sun = gLightColor.rgb * shafts * lit*.25 * (reach*.018) * air;
    return lerp(c, fogColour, fog + (1.0-fog)*scatter) + sun;
}
