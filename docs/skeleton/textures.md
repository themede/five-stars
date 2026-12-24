# Одна сетка и одна развёртка на всех

Сессия 3 `skel-mesh`. Файлы: `src/anim/BodyFit.*`, `tests/body_fit*`. Общий план: [PLAN.md](PLAN.md),
контракт костей: [rig.md](rig.md). Начато 23 декабря 2026, дописывается после каждого круга.

---

## 1. Как это устроено

Тело, одежда и причёска делаются **один раз**, вокруг эталона 1.79 м (`HumanRig::build(1.79)`).
На любого другого человека их переносит `BodyFit`:

* у каждой из 26 костей своя маленькая матрица «кость сетки → кость человека»: растяжение по трём осям
  (толщина из `BodyPlan::flesh`, длина из самих суставов) и сдвиг, который сходит на нет к дальнему концу
  кости. В начале кости концы двух зон встречаются точно, бедро сбоку от таза, плечо сбоку от ключицы;
* голова не растягивается, а **перестраивается по возрасту** (`HeadShape`): глаза ребёнка ниже, нос и
  челюсть короче, щёки полнее. Это гладкая функция места на эталонной голове, поэтому кожа, веки, зубы и
  волосы едут вместе, а развёртка не меняется;
* человек, который равен эталону, умноженному на одно число (`build(рост)`), получает ровно ту же палитру,
  что и раньше, бит в бит.

Два пути дают одно тело:

| Путь | Когда |
| --- | --- |
| `BodyFit::palette` | каждый день: матрицы для видеокарты, сетка на карте общая |
| `refitMesh` | сетка пересчитана на процессоре один раз: проверки, запекание, физика, тела без мимики |

**Почему каждый день именно палитра.** Взгляд, моргание, челюсть, волосы и пальцы шейдер двигает в
координатах эталонной сетки, числами, записанными в `common.hlsli`. Сетка, уже пересчитанная под ребёнка,
эти числа ломает. Поэтому форма головы считается в шейдере **после** мимики и **до** костей.

## 2. Числа роста головы

Доля взрослого размера. «Нарисовано» значит, что опубликованной таблицы на это нет и число подобрано
между опубликованными.

| Что | 1 год | 5 лет | 10 лет | Откуда |
| --- | --- | --- | --- | --- |
| свод черепа, ширина | .860 | .945 | .978 | Capote 2023 (84–88 и 93–96%); 10 лет нарисовано |
| длина головы | .871 | .950 | .980 | Farkas 1992 (87.1%); дальше нарисовано |
| скулы | .730 | .860 | .930 | Capote 2023 (72–74 и 83–86%); 10 лет нарисовано |
| челюсть, ширина | .802 | .845 | .915 | Farkas (80.2%), Capote (74–85%; углы челюсти 85–88% в 7 лет) |
| расстояние глаз | .852 | .900 | .960 | Farkas (внутреннее 84.1 и 93.3%, внешнее 85.9 и 88.1%) |
| нос, высота | .600 | .780 | .890 | нарисовано; известно, что растёт до 16–20 лет |
| нос, ширина | .795 | .890 | .945 | Farkas (79.5%); дальше нарисовано |
| нос, вылет | .550 | .700 | .850 | нарисовано |
| верхняя губа | .816 | .930 | .970 | Farkas (81.6 и 93%) |
| рот до подбородка | .670 | .878 | .940 | Farkas (67 и около 87.8%, второе число из пересказа) |
| рот и подбородок, ширина | .700 | .820 | .910 | нарисовано |
| нижняя челюсть, вылет вперёд | .650 | .795 | .900 | Capote 2023 (60–70 и 74–85%); 10 лет нарисовано |
| верхняя челюсть, вылет вперёд | .775 | .850 | .925 | Capote 2023 (75–80 и 85%); 10 лет нарисовано |
| щёки (жир), мм | 6 | | 0 | нарисовано, идёт в ногу с челюстью |
| лоб вперёд / надбровья назад, мм | 4 / 3 | | 0 | нарисовано, так же |
| угол челюсти внутрь | 11% | | 0 | нарисовано: у ребёнка угол тупой и мягкий |

Источники:

* Capote, Preston, Kapadia, *Craniofacial Growth and Development*, Oral Maxillofac Surg Clin N Am 35 (2023)
  501–513, doi:10.1016/j.coms.2023.04.007, таблица 1. Прочитано в самой статье.
* Farkas, Posnick, Hreczko 1992, четыре статьи о росте головы, лица, носа и рта, губ и глазниц, Cleft
  Palate Craniofac J 29(4): 303, 308, 315, 318. Прочитаны **только аннотации и пересказ в поиске**: сами
  статьи закрыты.

## 3. Круги

Строка на каждый круг: было → стало, с числом.

| Круг | Что | Было | Стало |
| --- | --- | --- | --- |
| 1 | красных проверок на пяти сетках и 28 людях | 19 | (идёт) |
| 1 | глазное яблоко ребёнка некруглое на | 0.13 | 0.045 |
| 1 | нормаль пересчитанной сетки против матрицы, одна кость | 22.7° | 0.55° |
| 1 | нормаль в шейдере сейчас / с тремя векторными произведениями | 12.34° | 0.00° |
| 1 | складка под челюстью у двухлетнего (объём ушёл в минус) | −0.21 | нет |

---

## Стыковка

Блоки ниже не переписываются руками: `tests/body_fit_shaders.js` берёт их **прямо из этого файла**,
вставляет в копию `shaders/` и собирает. Если блок в документе сломан, снимки не соберутся.

### `shaders/common.hlsli`, сразу перед `void skin(`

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

### `shaders/common.hlsli`, последняя строка `skin()`

Было `nrmOut = normalize(mul(float4(nrmIn, 0.0), m).xyz);`, стало:

```hlsl
    // A normal goes by the inverse transpose, and three cross products are that
    // up to its length. Exact for a body stretched differently along each axis.
    nrmOut = normalize(nrmIn.x * cross(m[1].xyz, m[2].xyz) + nrmIn.y * cross(m[2].xyz, m[0].xyz) + nrmIn.z * cross(m[0].xyz, m[1].xyz));
```

### `shaders/skinned.hlsl`, `prepass.hlsl`, `shadow.hlsl`

Одна строка прямо перед `skin(i.weight, i.bones, bindPos, bindNrm, p, n);`. В `skinned.hlsl`:

```hlsl
    applyHeadShape(bindPos, bindNrm, bindTan, i.weight, i.bones);
```

В `prepass.hlsl` и `shadow.hlsl` касательная не нужна:

```hlsl
    applyHeadShape(bindPos, bindNrm, dummy, i.weight, i.bones);
```
