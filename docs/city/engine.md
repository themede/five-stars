# Рендерер: что можно использовать модулям города

Короткая справка для соседних сессий. Всё ниже уже в `src/render/` и `shaders/`
и менять имена не будет, только дополняться.

## 1. Инстансинг: много копий одной модели одним вызовом

```cpp
std::vector<InstanceData> list;
list.push_back(InstanceData::from(world, tint, user));   // world - обычный Mat4
GpuInstances trees = gfx.createInstances(list);          // один раз, неподвижные

gfx.setMaterial(m);
gfx.setSurface(&bark);
gfx.drawStaticInstanced(trunkMesh, trees, shadowPass);   // в каждом проходе
```

* Материал, поверхность и программа берутся те же, что взял бы `drawStatic`.
* Копии вне текущего прохода (камера, каскад, грань куба лампы) отбрасываются
  внутри, модулю знать про проходы не нужно.
* Если копии двигаются: `drawStaticInstanced(mesh, data, count, shadowPass)` -
  данные на один кадр, через кольцевой буфер.
* `tint` умножает цвет вершины, `user` (w) доступен своей программе.
* Бейте на группы по месту (квартал, сторона улицы): группа целиком внутри кадра
  рисуется из неизменяемого буфера, целиком снаружи не рисуется вообще.

## 2. Листва и решётки без своей программы

Новые поля `Material`, все выключены по умолчанию:

| поле | что делает |
| --- | --- |
| `alphaCut` | вырез по альфе цветовой карты, во ВСЕХ проходах (сцена, prepass, тени) |
| `twoSided` | обе стороны, нормаль повёрнута к зрителю |
| `translucency` | свет насквозь (лист против солнца), 0..1 |
| `sway` | метров качания на метр высоты от ветра, только для инстансов |

Альфа берётся из канала A цветовой карты поверхности (`*_Color.png` в RGBA).

## 3. Своя программа модуля

```cpp
ShaderProgramDesc d;
d.file = L"foliage.hlsl";      // файл модуля в shaders\
d.instanced = true;            // вершина SimpleVertex + InstanceData в слоте 1
d.twoSided = true;
d.psShadow = "PSShadow";       // только если тень вырезается по альфе
int prog = gfx.registerProgram(d);     // -1 = ошибка, текст в gfx.lastError()

gfx.setProgram(prog);
gfx.drawStaticInstanced(mesh, inst, shadowPass);
gfx.setProgram(-1);
```

* Точки входа по умолчанию: `VSMain/PSMain`, `VSPrepass/PSPrepass`, `VSShadow`.
  `nullptr` вместо имени = в этом проходе не рисуется.
* F5 перекомпилирует и чужие программы тоже.
* Шейдер включает `passes.hlsli` (и `pbr.hlsli` для сцены). Там готовые
  `PMVertex`, `PMInstance`, `instancePoint`, `swayPoint`, `packPrepass`,
  `packReflect`, `velocityOf`.
* В prepass вершины должны сдвигаться ТОЧНО так же, как в сцене: сцена
  сравнивает глубину с той, что записал prepass.
* Сцена возвращает `float4(цвет, packReflect(roughness, metallic))`. Альфа 1 =
  «без экранных отражений».
* Нужен свой `Draw`: `if (gfx.bindProgram(prog)) { ... gfx.context()->Draw...; }`.
* Регистры модулей: `t20..t31`, `s5..s7`, `b9`, `b13`. Остальное занято движком.

## 4. Проход и отсечение

```cpp
gfx.pass()                     // Shadow / SpotShadow / PointShadow / Prepass / Scene
gfx.passActive()               // false = проход пропускается в этом кадре, списки не обходить
gfx.visible(center, radius)    // сфера внутри прохода? мелочь меньше тексела тени - нет
gfx.visibleBox(mn, mx)
gfx.passTexel()                // размер тексела карты теней в метрах, 0 вне теней
gfx.inDepthPrepass()           // LOD в prepass и сцене обязан совпадать
```

`drawStatic` и `drawSkinned` теперь отсекают сами по сфере модели
(`GpuMesh::boundsCenter/boundsRadius`, считается в `createSimpleMesh`).

Дальние каскады теней (3-й и 4-й) обновляются через кадр и раз в четыре кадра.

## 5. Грани

Лицевая сторона: `cross(e1, e2)` смотрит НАРУЖУ. `MeshBuilder::buildBox` был
вывернут (все коробки города рисовались изнутри) - исправлен. Тот же дефект был в
`CarBody.cpp`, см. Hook.

## 6. Время проходов

`person.exe -gpulog` пишет `gpu_timings.txt` в рабочую папку: GPU мс, CPU мс,
вызовы, треугольники и отсечённое по проходам. Из кода: `gfx.profiler()`.

## Hook

1. `src/game/CarBody.cpp`, `emitTri`: кузова собственной лепки вывернуты наизнанку
   (видна внутренность дальней стенки). Исправление, три строки:

```cpp
// emitTri
const bool flip = dot(g, outward) < 0.0f;
const Vec3 n = normalize(flip ? g * -1.0f : g);
// пересчёт нормалей после деформации, было normalize(g * -1.0f)
const Vec3 nn = normalize(g);
```
