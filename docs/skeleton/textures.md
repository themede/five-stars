# One mesh and one unwrap for everyone

Session 3 `skel-mesh`. Files: `src/anim/BodyFit.*`, `tests/body_fit*`. The overall plan: [PLAN.md](PLAN.md),
the bone contract: [rig.md](rig.md). Started 23 December 2026, extended after each round.

---

## 1. How it works

Body, clothes and hairstyle are made **once**, around the 1.79 m reference (`HumanRig::build(1.79)`).
`BodyFit` carries them over to any other person:

* each of the 26 bones has its own small matrix "mesh bone → person's bone": stretch along three axes
  (thickness from `BodyPlan::flesh`, length from the joints themselves) and a shift that fades to nothing towards the far end
  of the bone. At the start of the bone the ends of two zones meet exactly, the thigh at the side of the pelvis, the upper arm at the side of the clavicle;
* the head is not stretched but **reshaped by age** (`HeadShape`): a child's eyes are lower, the nose and
  jaw shorter, the cheeks fuller. It is a smooth function of the place on the reference head, so skin, eyelids, teeth and
  hair move together, and the unwrap does not change;
* a person who equals the reference multiplied by one number (`build(height)`) gets exactly the same palette
  as before, bit for bit.

Two routes give one body:

| Route | When |
| --- | --- |
| `BodyFit::palette` | every day: matrices for the graphics card, the mesh on the card is shared |
| `refitMesh` | the mesh recomputed on the processor once: checks, baking, physics, bodies without facial animation |

**Why the everyday route is the palette.** Gaze, blinking, jaw, hair and fingers are moved by the shader in
the coordinates of the reference mesh, by numbers written in `common.hlsli`. A mesh already recomputed for a child
breaks these numbers. So the head shape is computed in the shader **after** the facial animation and **before** the bones.

## 2. Head growth numbers

A share of the adult size. "Drawn" means that there is no published table for it and the number was picked
between published ones.

| What | 1 year | 5 years | 10 years | From where |
| --- | --- | --- | --- | --- |
| cranial vault, width | .860 | .945 | .978 | Capote 2023 (84–88 and 93–96%); 10 years drawn |
| head length | .871 | .950 | .980 | Farkas 1992 (87.1%); drawn beyond that |
| cheekbones | .730 | .860 | .930 | Capote 2023 (72–74 and 83–86%); 10 years drawn |
| jaw, width | .802 | .845 | .915 | Farkas (80.2%), Capote (74–85%; jaw angles 85–88% at 7 years) |
| eye spacing | .852 | .900 | .960 | Farkas (inner 84.1 and 93.3%, outer 85.9 and 88.1%) |
| nose, height | .600 | .780 | .890 | drawn; it is known to grow until 16–20 years |
| nose, width | .795 | .890 | .945 | Farkas (79.5%); drawn beyond that |
| nose, projection | .550 | .700 | .850 | drawn |
| upper lip | .816 | .930 | .970 | Farkas (81.6 and 93%) |
| mouth to chin | .670 | .878 | .940 | Farkas (67 and about 87.8%, the second number from a secondhand account) |
| mouth and chin, width | .700 | .820 | .910 | drawn |
| lower jaw, forward projection | .650 | .795 | .900 | Capote 2023 (60–70 and 74–85%); 10 years drawn |
| upper jaw, forward projection | .775 | .850 | .925 | Capote 2023 (75–80 and 85%); 10 years drawn |
| cheeks (fat), mm | 6 | | 0 | drawn, goes in step with the jaw |
| forehead forward / brow ridge back, mm | 4 / 3 | | 0 | drawn, likewise |
| jaw angle inwards | 11% | | 0 | drawn: in a child the angle is obtuse and soft |

Sources:

* Capote, Preston, Kapadia, *Craniofacial Growth and Development*, Oral Maxillofac Surg Clin N Am 35 (2023)
  501–513, doi:10.1016/j.coms.2023.04.007, table 1. Read in the paper itself.
* Farkas, Posnick, Hreczko 1992, four papers on the growth of the head, face, nose and mouth, lips and orbits, Cleft
  Palate Craniofac J 29(4): 303, 308, 315, 318. **Only the abstracts and a secondhand account from a search** were read: the
  papers themselves are closed.

## 3. Rounds

A line for each round: was → now, with a number.

| Round | What | Was | Now |
| --- | --- | --- | --- |
| 1 | red checks on five meshes and 28 people | 19 | (in progress) |
| 1 | a child's eyeball out of round by | 0.13 | 0.045 |
| 1 | normal of the recomputed mesh against the matrix, one bone | 22.7° | 0.55° |
| 1 | normal in the shader now / with three cross products | 12.34° | 0.00° |
| 1 | fold under the jaw of a two-year-old (volume went negative) | −0.21 | none |

---

## Wiring

The blocks below are not rewritten by hand: `tests/body_fit_shaders.js` takes them **straight from this file**,
inserts them into a copy of `shaders/` and builds. If a block in the document is broken, the shots will not build.

### `shaders/common.hlsli`, right before `void skin(`

```hlsl
// ------------------------------------------------------- a head of any age ---
// HeadShape::at() in src/anim/BodyFit.cpp, line for line: keep them the same.
// Its numbers ride in the three matrices after the 26 bones of a person. An
// ordinary matrix has 0 in the last column of its first row, so a skeleton that
// brings none of this is left alone.
float headRamp(float a, float b, float v) { return smoothstep(0.0, 1.0, saturate((v - a) / (b - a))); }
float headBump(float3 d, float R) { float f = saturate(1.0 - dot(d, d) / (R * R)); return f * f; }

float3 headShapeAt(float3 p)
{
    float4 a0 = gBones[26][0], a1 = gBones[26][1], a2 = gBones[26][2], a3 = gBones[26][3];
    float4 b0 = gBones[27][0], b1 = gBones[27][1], b2 = gBones[27][2], b3 = gBones[27][3];
    // One of the four spans: chin, mouth, under the nose, eyes, crown.
    float4 span, sides;                 // y, y next, lift, lift next / side, next, front, next
    float2 slope, deep;
    float4 c0 = gBones[28][0], c1 = gBones[28][1];
    if (p.y > a1.x)      { span = float4(a1.x, a1.y, a2.x, 0.0);  slope = float2(a2.w, 0.0);  sides = float4(b0.w, b1.x, b2.x, b2.y); deep = float2(c0.w, c1.x); }
    else if (p.y > a0.z) { span = float4(a0.z, a1.x, a1.w, a2.x); slope = float2(a2.z, a2.w); sides = float4(b0.z, b0.w, b1.w, b2.x); deep = c0.zw; }
    else if (p.y > a0.y) { span = float4(a0.y, a0.z, a1.z, a1.w); slope = float2(a2.y, a2.z); sides = float4(b0.y, b0.z, b1.z, b1.w); deep = c0.yz; }
    else                 { span = float4(a0.x, a0.y, 0.0, a1.z);  slope = float2(0.0, a2.y);  sides = float4(b0.x, b0.y, b1.y, b1.z); deep = c0.xy; }
    float h = span.y - span.x, t = saturate((p.y - span.x) / h);
    float u = t * t * (3.0 - 2.0 * t);
    float up = lerp(span.z, span.w, u) + h * t * (1.0 - t) * (slope.x * (1.0 - t) - slope.y * t);
    float sd = lerp(sides.x, sides.y, u), fr = lerp(sides.z, sides.w, u);
    float wide = lerp(sd, fr, headRamp(0.015, 0.075, p.z));
    float dp = lerp(c1.x, lerp(deep.x, deep.y, u), headRamp(-0.030, 0.060, p.z));
    float3 q = float3(p.x * wide, p.y + up, p.z * dp);

    float sx = p.x < 0.0 ? -1.0 : 1.0, ax = abs(p.x);
    float3 e = float3(ax - a3.x, p.y - a1.x, p.z - a3.y);
    q += float3(sx * e.x, e.y, e.z) * (a3.z * headBump(e, 0.029));

    float2 n = float2(p.x / 0.012, (p.y - lerp(a0.z, a1.x, 0.30)) / 0.018);
    q.z -= a3.w * exp(-dot(n, n)) * headRamp(a3.y, a3.y + 0.025, p.z);

    q += float3(sx * 0.62, -0.12, 0.70) * (b2.z * headBump(float3(ax - 0.040, p.y - a0.z, p.z - 0.060), 0.038));
    q.z += b2.w * headBump(float3(p.x, p.y - (a1.x + 0.048), p.z - 0.070), 0.060);
    q.z -= c1.y * headBump(float3(0.6 * max(0.0, ax - 0.020), p.y - (a1.x + 0.018), p.z - 0.088), 0.024);
    q.x -= p.x * c1.z * headBump(float3(0.7 * (ax - 0.055), p.y - (a0.y - 0.014), 0.7 * (p.z - 0.015)), 0.040);

    float jaw = a0.x - 0.012 + 0.83 * (0.090 - clamp(p.z, -0.010, 0.090));
    float under = headRamp(0.0, 0.050, jaw - p.y);
    return lerp(q, float3(p.x * b3.x, b3.w + (p.y - b3.w) * b3.y, p.z * b3.z), under);
}

// After the face, the hair and the fingers have moved, before skin().
void applyHeadShape(inout float3 pos, inout float3 nrm, inout float3 tan, float4 weights, uint4 bones)
{
    if (gBones[26][0].w < 0.5) return;
    float w = dot(weights, (float4)(bones == 6)) + dot(weights, (float4)(bones == 7));
    if (w <= 0.0) return;
    const float e = 0.0008;
    float3 n = normalize(nrm);
    float3 t = normalize(cross(abs(n.y) < 0.9 ? float3(0, 1, 0) : float3(1, 0, 0), n));
    float3 b = cross(n, t);
    float3 at = headShapeAt(pos);
    float3 dt = lerp(t, (headShapeAt(pos + t * e) - at) / e, w);
    float3 db = lerp(b, (headShapeAt(pos + b * e) - at) / e, w);
    tan = dt * dot(tan, t) + db * dot(tan, b);
    nrm = normalize(cross(dt, db));
    pos = lerp(pos, at, w);
}

```

### `shaders/common.hlsli`, the last line of `skin()`

It was `nrmOut = normalize(mul(float4(nrmIn, 0.0), m).xyz);`, it became:

```hlsl
    // A normal goes by the inverse transpose, and three cross products are that
    // up to its length. Exact for a body stretched differently along each axis.
    nrmOut = normalize(nrmIn.x * cross(m[1].xyz, m[2].xyz) + nrmIn.y * cross(m[2].xyz, m[0].xyz) + nrmIn.z * cross(m[0].xyz, m[1].xyz));
```

### `shaders/skinned.hlsl`, `prepass.hlsl`, `shadow.hlsl`

One line right before `skin(i.weight, i.bones, bindPos, bindNrm, p, n);`. In `skinned.hlsl`:

```hlsl
    applyHeadShape(bindPos, bindNrm, bindTan, i.weight, i.bones);
```

In `prepass.hlsl` and `shadow.hlsl` the tangent is not needed:

```hlsl
    applyHeadShape(bindPos, bindNrm, dummy, i.weight, i.bones);
```
