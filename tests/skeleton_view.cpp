// =============================================================================
//  skeleton_view.cpp - any person on sliders, against a tape measure.
//
//    skeleton_view                                    a window with a panel
//    skeleton_view -age 6 -height 1.15 -female 1 -shot six        one picture
//    skeleton_view -row -shot row                     the same person at 11 ages
//    skeleton_view -street 7 -shot street             12 people off the street
//    skeleton_view -plan -shot plan                   the 20 of docs/skeleton/PLAN.md
//
//  Who:    -age 2..90  -height m (without it: usual for the age)  -female 0..1
//          -build -1.4..5  -legs -arms -shoulders -hips -head -hands -feet (SD)
//          -random N       a dealt person instead (N = the seed)
//  How:    -walk | -run    walking in place, four seconds in
//          -view front|side|back|quarter   -frame body|head|hand|foot
//          -bones | -mesh  only the skeleton, only the body      -noghost
//          -panel          with the panel in the picture
//          -dressed        grown people in the painted clothes instead of the
//                          mannequin (a child always is one: the painted faces
//                          are a grown man's and woman's)
//  -selftest               presses every control of the panel with a mouse that
//                          is not there and checks that the person changed
//  -bench                  how long a frame of the window takes
//  -shot name | folder\name   writes name.png and .bmp (default folder: shots
//          next to the exe). The same line gives the same file, byte for byte.
//
//  In the window: drag to turn, wheel for the next close-up, S = picture,
//  R = random person, Esc = out. The dark outline is the 1.79 m adult the body
//  mesh was made on.
//
//  Build (never into build\, never into a folder with "-person" in its path):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        tests\skeleton_view.cpp src\game\Person.cpp src\game\Physique.cpp src\game\Character.cpp
//        src\anim\Locomotion.cpp src\anim\RigMorph.cpp src\anim\Retarget.cpp src\anim\BoneMap.cpp src\anim\BodyFit.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\Surface.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild_skel_lab\tobj\ /Fe:build_skel_lab\skeleton_view.exe
//        /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#include "skeleton_stage.h"
#include <memory>
#include "../src/anim/BodyFit.h"
#include "../src/render/Surface.h"
#include "body_fit_row.h"
#include "../src/anim/Locomotion.h"
#include "../src/anim/RigMorph.h"
#include "../src/game/Character.h"
#include "../src/game/Person.h"

using namespace pm;

enum Going { Stands, Walks, Runs };

// "6 л", "21 г": the way the row of the stage says it.
static std::wstring years(float age) {
    const int n = (int)std::lround(age);
    const int d = n % 10, h = n % 100;
    return std::to_wstring(n) + ((d >= 1 && d <= 4 && (h < 11 || h > 14)) ? L" г" : L" л");
}

// ---------------------------------------------------------------------------
//  One person in front of the lens: the numbers, the rig, a body mesh of their
//  own and somebody to walk them.
// ---------------------------------------------------------------------------
struct Actor {
    BodySpec   spec;
    Person     who;
    HumanRig   rig;
    RigMorph   morph;
    Character  ctrl;
    Locomotion loco;
    Pose       pose;
    Going      going = Stands;
    int        mesh[2] = { -1, -1 };             // the mannequin's, refitted when the person changes: close up, and quick
    uint64_t   fitted = 0;                       // the version of the rig the mesh was made for
    bool       rough = false;                    // and it was the quick one
    float      room = 0.0f;                      // the widest stride so far
    // Whose mesh. A small girl has no waist and no bust: until thirteen everybody
    // gets the plain one, and the plan does the rest.
    bool woman() const { return spec.female > 0.5f && spec.age >= 13.0f; }

    void start(const BodySpec& s) {
        spec = s;
        who = makePerson(s);
        fitted = 0;
        rig.build(who.plan);
        restart();
    }
    void restart() {
        ctrl = Character();
        ctrl.init(Vec3(), 0.0f);
        ctrl.applyPhysique(who.phys);
        ctrl.config.sprintSpeed *= who.phys.sprintScale() / std::max(who.phys.speedScale(), 0.1f);
        pose = Pose();
        pose.init(rig.skel);
        loco = Locomotion();
        loco.init(&rig);
        loco.reset(ctrl.state());
    }
    // Somebody else from now on; the body gets there in `seconds`.
    void become(const BodySpec& s, float seconds) {
        const bool was = woman();
        spec = s;
        if (woman() != was) fitted = 0;                           // the other body
        who = makePerson(s);
        morph.to(rig, who.plan, seconds);
        ctrl.applyPhysique(who.phys);
        ctrl.config.sprintSpeed *= who.phys.sprintScale() / std::max(who.phys.speedScale(), 0.1f);
    }
    void step(float dt, float armsOut) {
        if (morph.active()) morph.step(dt, rig);
        if (going == Stands) { pose = stageStand(rig, armsOut); return; }
        room = std::max(room, 0.5f * (rig.plan.hipY - rig.plan.ankleY));
        ctrl.update(Vec3(0, 0, 1), going == Runs ? 2 : 0, dt);
        loco.update(ctrl.state(), dt, pose);
    }
};

// ---------------------------------------------------------------------------
//  The bodies: forge's man and woman without paint, and with it.
// ---------------------------------------------------------------------------
struct Bodies {
    SkinMeshData plain[2][2];                    // [woman][0 = close, 1 = in a row]
    HeadMarks    marks[2];
    struct Painted { int body = -1, head = -1; SurfaceTexture bodyMaps, headMaps; bool tried = false; } painted[2];
    HumanRig     made[2];                        // what each was made around: a woman's body is one already
    bool ready = false;

    static std::string assets() {
        const std::wstring d = PM_SHADER_DIR;
        std::string s;
        for (wchar_t c : d) s.push_back((char)c);
        return s + "../assets/character";
    }
    // Clothes in two greys, skin in one tone: nothing to look at but the shape.
    static void unpaint(SkinMeshData& d) {
        for (SkinVertex& v : d.verts) {
            const int tag = v.mat[3];
            const float y = v.pos.y;
            if (tag == 102) v.col = y > 1.0f ? Vec3(0.44f, 0.50f, 0.58f) : Vec3(0.33f, 0.35f, 0.39f);
            else if (tag == 100 && y < 0.30f) v.col = Vec3(0.20f, 0.20f, 0.21f);
            else v.col = Vec3(0.74f, 0.62f, 0.53f);
            v.mat[0] = 200; v.mat[1] = 0; v.mat[2] = 255; v.mat[3] = 100;
        }
    }
    void load(const SkeletonStage& st) {
        ready = true;
        for (int w = 0; w < 2; ++w)
            for (int row = 0; row < 2; ++row) {
                FitMesh m;
                if (!residentMesh(assets(), w ? "ped_woman" : "ped_man", 1 + row, m)) { ready = false; continue; }
                marks[w] = m.marks;
                SkinMeshData& d = plain[w][row];
                d = m.body;
                const uint32_t base = (uint32_t)d.verts.size();
                d.verts.insert(d.verts.end(), m.head.verts.begin(), m.head.verts.end());
                for (uint32_t i : m.head.idx) d.idx.push_back(base + i);
                unpaint(d);
            }
        for (int w = 0; w < 2; ++w) made[w].build(ready ? meshPlan((float)w) : meshPlan(0.0f));
        if (ready) return;
        std::printf("  no people in %s: the engine's own body instead\n", assets().c_str());
        for (int w = 0; w < 2; ++w) { marks[w] = loftedMarks(); plain[w][0] = plain[w][1] = st.meshData(0); }
    }
    const Painted* paint(SkeletonStage& st, bool woman) {
        Painted& p = painted[woman ? 1 : 0];
        if (!p.tried) {
            p.tried = true;
            FitMesh m;
            const std::string dir = assets() + (woman ? "/woman" : "/man");
            if (residentMesh(assets(), woman ? "woman" : "man", 1, m) && maps(st, dir + "/body", p.bodyMaps) && maps(st, dir + "/head", p.headMaps)) {
                p.body = st.addMesh(m.body);
                p.head = st.addMesh(m.head);
                st.setMaps(p.body, &p.bodyMaps);
                st.setMaps(p.head, &p.headMaps);
            }
        }
        return p.body >= 0 ? &p : nullptr;
    }
    static bool maps(SkeletonStage& st, const std::string& dir, SurfaceTexture& out) {
        SurfaceMaps m;
        std::string err;
        m.tilesPerMetre = 1.0f;
        if (!findSurfaceMaps(dir, m, err)) { std::printf("  %s\n", err.c_str()); return false; }
        m.tilesPerMetre = -1.0f;                 // its own unwrap
        if (!out.load(st.gfx().device(), st.gfx().context(), m, err)) { std::printf("  %s\n", err.c_str()); return false; }
        return true;
    }
    void release() { for (Painted& p : painted) { p.bodyMaps.release(); p.headMaps.release(); } }
};

struct App {
    SkeletonStage st;
    Bodies bodies;
    std::vector<std::unique_ptr<Actor>> cast;    // an Actor has a Locomotion that points into it
    SkinMeshData fittedMesh;
    std::vector<int> spare[2];                   // meshes of the stage that are ours to refit
    bool  hurry = false;                         // a slider is on the move: the light mesh, a third of the work
    float frameMs = 0.0f;
    float fitMs = 0.0f, bendMs = 0.0f;           // the last refit: all of it, and without the card

    BodySpec spec;                               // what the sliders show
    bool  byAge = true;                          // height follows the age
    float height = 1.77f;
    Going going = Stands;
    int   show = 0, view = 0, frame = 0, crowd = 0;      // 0 one person, 1 the ages, 2 a street
    bool  ghost = true, sockets = false, dressed = false;
    uint32_t dice = 1;
    int   pictures = 0;
    bool  openWho = true, openShape = true, openView = true;
    float panelX = 0, panelY = 10, panelW = 380, numbersX = 74, numbersY = 40;
    std::wstring said;
    float saidFor = 0.0f;                        // seconds more

    bool open(int w, int h, bool visible, const std::string& folder) {
        if (!st.open(w, h, visible, folder)) return false;
        bodies.load(st);
        SkinMeshData grown = bodies.plain[0][1];
        BodyFit fit;
        fit.build(bodies.made[0], st.grownRig(), bodies.marks[0]);
        refitMesh(fit, grown.verts, grown.idx);
        st.outline(grown);
        return true;
    }
    ~App() { if (st.isOpen()) bodies.release(); }

    // ---- who is there --------------------------------------------------------
    BodySpec wanted() const {
        BodySpec s = spec;
        s.height = byAge ? 0.0f : height;
        return s;
    }
    void cut(const std::vector<BodySpec>& specs) {
        cast.clear();
        for (const BodySpec& s : specs) {
            cast.emplace_back(new Actor());
            cast.back()->start(s);
            cast.back()->going = going;
        }
        fill();
    }
    void one() { crowd = 0; cut({ wanted() }); }
    void ages() {
        crowd = 1;
        std::vector<BodySpec> r;
        for (float a : { 2.0f, 4.0f, 6.0f, 8.0f, 10.0f, 12.0f, 14.0f, 16.0f, 20.0f, 45.0f, 75.0f }) {
            BodySpec s = spec;
            s.age = a;
            s.height = 0.0f;
            r.push_back(s);
        }
        cut(r);
    }
    void plan() {
        crowd = 3;
        std::vector<BodySpec> r;
        for (const RowPerson& p : skeletonRow()) r.push_back(p.spec);
        cut(r);
    }
    void street() {
        crowd = 2;
        std::vector<BodySpec> r;
        uint32_t rng = dice;
        for (int i = 0; i < 12; ++i) r.push_back(randomSpec(rng));
        cut(r);
    }
    void random() {
        PeopleMix all;
        all.ageMin = 2.0f;
        uint32_t rng = dice++ * 2654435761u;
        spec = randomSpec(rng, all);
        height = spec.height;
        byAge = false;
        changed(0.45f);
    }
    // A slider has moved: the person on the floor turns into the new one.
    void changed(float seconds) {
        if (crowd != 0 || cast.size() != 1) { if (crowd == 1) ages(); else one(); return; }
        cast[0]->become(wanted(), seconds);
        words(0);
    }
    void fill() {
        st.clear();
        for (size_t i = 0; i < cast.size(); ++i) {
            Actor& a = *cast[i];
            st.add(a.rig, L"");
            for (int k = 0; k < 2; ++k) a.mesh[k] = i < spare[k].size() ? spare[k][i] : -1;
            a.fitted = 0;
            words(i);
        }
    }
    void words(size_t i) {
        const Person& w = cast[i]->who;
        StagePerson& p = st.people[i];
        p.name = (w.spec.female > 0.5f ? L"Ж " : L"М ") + years(w.spec.age);
        p.notes.clear();
        p.notef(L"%.2f м", w.phys.height);
        p.notef(L"%.0f кг", w.phys.mass);
        if (cast.size() == 1) {
            p.notes.clear();
            p.notef(L"рост %.2f м, масса %.1f кг, нога %.0f см, рука %.0f см, голов в росте %.1f", w.phys.height, w.phys.mass,
                    100.0f * w.phys.legLength(), 100.0f * w.phys.armLength(), heads(w));
        }
    }
    static float heads(const Person& w) { return w.plan.height / std::max(kStageHead * w.plan.headSize, 0.01f); }

    // ---- time ----------------------------------------------------------------
    void step(float dt) {
        for (size_t i = 0; i < cast.size(); ++i) {
            Actor& a = *cast[i];
            if (a.going != going) { a.going = going; a.room = 0.0f; a.restart(); }
            a.step(dt, st.armsOut);
        }
    }
    // What the actors did, on the stage.
    void dress() {
        LARGE_INTEGER t0, t1, freq;
        QueryPerformanceFrequency(&freq);
        for (size_t i = 0; i < cast.size(); ++i) {
            Actor& a = *cast[i];
            StagePerson& p = st.people[i];
            const Bodies::Painted* paint = dressed && a.spec.age >= 16.0f ? bodies.paint(st, a.woman()) : nullptr;
            const HeadMarks& marks = bodies.marks[a.woman() ? 1 : 0];
            p.rig = a.rig;
            p.pose = a.pose;
            if (paint) {
                // The shared mesh, bent by matrices: how the game would draw them.
                BodyFit fit;
                fit.build(bodies.made[a.woman() ? 1 : 0], a.rig, marks);
                fit.palette(a.pose, p.bones);
                p.mesh = paint->body;
                p.mesh2 = paint->head;
            } else {
                // The mesh itself moved onto this person, and their own rig under it.
                const bool rough = hurry || cast.size() > 4;
                int& mesh = a.mesh[rough ? 1 : 0];
                if (a.fitted != a.rig.version || a.rough != rough) {
                    QueryPerformanceCounter(&t0);
                    BodyFit fit;
                    fit.build(bodies.made[a.woman() ? 1 : 0], a.rig, marks);
                    fittedMesh = bodies.plain[a.woman() ? 1 : 0][rough ? 1 : 0];
                    refitMesh(fit, fittedMesh.verts, fittedMesh.idx);
                    QueryPerformanceCounter(&t1);
                    bendMs = (float)((double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart);
                    if (mesh >= 0) st.setMesh(mesh, fittedMesh);
                    else { mesh = st.addMesh(fittedMesh); spare[rough ? 1 : 0].push_back(mesh); }
                    a.fitted = a.rig.version;
                    a.rough = rough;
                    QueryPerformanceCounter(&t1);
                    fitMs = (float)((double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart);
                }
                a.pose.skinningMatrices(a.rig.skel, p.bones);
                p.mesh = mesh;
                p.mesh2 = -1;
            }
            p.room = a.going == Stands ? 0.0f : a.room;
            p.ghost = ghost && cast.size() == 1;
        }
        st.showMesh = show != 2;
        st.showBones = st.showJoints = show != 1;
        st.showSockets = sockets;
        static const StageView kViews[] = { StageView::Front, StageView::Side, StageView::Back, StageView::Quarter };
        static const StageFrame kFrames[] = { StageFrame::Bodies, StageFrame::Heads, StageFrame::Hands, StageFrame::Feet };
        st.look(kFrames[frame], kViews[view]);
    }

    // ---- the panel -----------------------------------------------------------
    void panel(DevUI& ui) {
        const float k = ui.scale();
        panelW = 380.0f * k;
        if (panelX <= 0.0f) {
            panelX = (float)st.window().width() - panelW - 10.0f;
            openView = ui.rowHeight() * 30.0f < (float)st.window().height();       // a low window starts with it folded
        }
        ui.beginPanel(L"Человек", &panelX, &panelY, panelW);
        bool moved = false;
        if (ui.section(L"Кто", &openWho)) {
            moved |= ui.slider(L"Возраст", &spec.age, kPlanMinAge, kPlanMaxAge, L"%.1f", 0.5f);
            if (ui.checkbox(L"Рост по возрасту", &byAge)) { if (!byAge && !cast.empty()) height = cast[0]->who.phys.height; moved = true; }
            float h = byAge ? typicalHeight(spec.age, spec.female) : height;
            if (ui.slider(L"Рост, м", &h, kPlanMinHeight, kPlanMaxHeight, L"%.2f", 0.01f)) { height = h; byAge = false; moved = true; }
            moved |= ui.slider(L"Пол: М - Ж", &spec.female, 0.0f, 1.0f, L"%.2f", 0.1f,
                               spec.female < 0.05f ? L"мужской" : spec.female > 0.95f ? L"женский" : nullptr);
            moved |= ui.slider(L"Сложение", &spec.build, kMinBuild, kMaxBuild, L"%+.2f", 0.1f);
        }
        if (ui.section(L"Пропорции, в отклонениях", &openShape)) {
            moved |= ui.slider(L"Ноги", &spec.legs, -2.5f, 2.5f, L"%+.1f", 0.1f);
            moved |= ui.slider(L"Руки", &spec.arms, -2.5f, 2.5f, L"%+.1f", 0.1f);
            moved |= ui.slider(L"Плечи", &spec.shoulders, -2.5f, 2.5f, L"%+.1f", 0.1f);
            moved |= ui.slider(L"Таз", &spec.hips, -2.5f, 2.5f, L"%+.1f", 0.1f);
            moved |= ui.slider(L"Голова", &spec.head, -2.5f, 2.5f, L"%+.1f", 0.1f);
            moved |= ui.slider(L"Кисти", &spec.hands, -2.5f, 2.5f, L"%+.1f", 0.1f);
            moved |= ui.slider(L"Стопы", &spec.feet, -2.5f, 2.5f, L"%+.1f", 0.1f);
        }
        if (ui.section(L"Вид", &openView)) {
            static const wchar_t* const kGoing[] = { L"стоит", L"идёт", L"бежит" };
            static const wchar_t* const kShow[] = { L"тело и кости", L"тело", L"кости" };
            static const wchar_t* const kView[] = { L"спереди", L"сбоку", L"сзади", L"вполоборота" };
            static const wchar_t* const kFrame[] = { L"весь", L"голова", L"кисть", L"стопа" };
            int g = (int)going;
            if (ui.option(L"Что делает", &g, kGoing, 3)) going = (Going)g;
            ui.option(L"Показать", &show, kShow, 3);
            if (ui.option(L"Откуда", &view, kView, 4)) st.turn = 0.0f;
            ui.option(L"Крупно", &frame, kFrame, 4);
            ui.checkbox(L"В одежде, с 16 лет", &dressed);
            ui.checkbox(L"Контур взрослого 1.79", &ghost);
            ui.checkbox(L"Гнёзда и метки", &sockets);
        }
        static const wchar_t* const kWho[] = { L"Один", L"По возрастам", L"Улица" };
        const int w = ui.buttons(kWho, 3);
        static const wchar_t* const kDo[] = { L"Случайный", L"Обычный", L"Снимок" };
        const int d = ui.buttons(kDo, 3);
        ui.endPanel();

        // Changing the cast here would pull the picture out from under the
        // frame that is being drawn: it is done after it.
        todo = w >= 0 ? 1 + w : d >= 0 ? 4 + d : moved ? 7 : todo;
        if (cast.size() == 1) numbers(ui);
        if (!said.empty()) ui.textAt(74.0f, (float)st.window().height() - 3.4f * ui.lineHeight() - 60.0f, said.c_str(), UiColor(0.05f, 0.06f, 0.09f));
    }
    void numbers(DevUI& ui) {
        const Person& w = cast[0]->who;
        const Physique& p = w.phys;
        ui.beginPanel(L"Измерено", &numbersX, &numbersY, 290.0f * ui.scale());
        ui.valuef(L"Рост", L"%.2f м", p.height);
        ui.valuef(L"Масса", L"%.1f кг", p.mass);
        ui.valuef(L"ИМТ", L"%.1f", p.bmi());
        ui.valuef(L"Нога до бедра", L"%.0f см", 100.0f * p.legLength());
        ui.valuef(L"Рука до пальцев", L"%.0f см", 100.0f * p.armLength());
        ui.valuef(L"Голов в росте", L"%.1f", heads(w));
        ui.valuef(L"Центр масс", L"%.0f см", 100.0f * p.comHeight());
        ui.valuef(L"Голова от массы", L"%.0f%%", 100.0f * segmentShares(w.spec.age).head);
        ui.valuef(L"Хват кисти", L"%.0f кг", grip(p));
        ui.valuef(L"Шаг", L"%.2f м/с", 1.45f * p.speedScale());
        ui.valuef(L"Бег", L"%.1f м/с", 6.20f * p.sprintScale());
        if (frameMs > 0.0f) ui.valuef(L"Кадр окна", L"%.0f мс", frameMs);
        ui.endPanel();
    }
    // Force of this body in kilograms of grip: strength per kilogram times the kilograms.
    static float grip(const Physique& p) { return gripStrength(30.0f, 0.0f) * p.strengthPerKg() * p.mass / kRefMass; }

    int todo = 0;
    void act() {
        const int t = todo;
        todo = 0;
        switch (t) {
        case 1: one(); break;
        case 2: frame = 0; ages(); break;
        case 3: frame = 0; ++dice; street(); break;
        case 4: random(); break;
        case 5: { const float a = spec.age, f = spec.female; spec = BodySpec(); spec.age = a; spec.female = f; byAge = true; changed(0.45f); break; }
        case 6: picture(); break;
        case 7: changed(0.0f); break;             // the hand on the slider is smooth enough
        default: break;
        }
    }
    void picture() {
        const auto keep = st.panel;
        const float margin = st.marginRight;
        st.panel = nullptr;
        st.marginRight = 20.0f;
        char name[32];
        std::snprintf(name, sizeof name, "person_%02d", ++pictures);
        st.shot(name);
        st.panel = keep;
        st.marginRight = margin;
        const std::string where = st.folder() + "\\" + name + ".png";
        said = L"снимок: " + std::wstring(where.begin(), where.end());
        saidFor = 6.0f;
    }

    // ---- the window ----------------------------------------------------------
    // Window knows whether the button is down now. A click that comes and goes
    // inside one frame it has never seen, so they are counted at the door; and so
    // is the place where the button came up, or a drag that ends in a slow frame
    // stops half way.
    struct Hand { int clicks = 0; bool up = false; float x = 0.0f, y = 0.0f; };
    static Hand& hand() { static Hand h; return h; }
    static Vec3& lastMouse() { static Vec3 p; return p; }
    static WNDPROC& door() { static WNDPROC p = nullptr; return p; }
    static LRESULT CALLBACK atTheDoor(HWND h, UINT m, WPARAM w, LPARAM l) {
        if (m == WM_LBUTTONDOWN) { ++hand().clicks; hand().up = false; }
        if (m == WM_LBUTTONUP) { hand().up = true; hand().x = lastMouse().x; hand().y = lastMouse().y; }
        if (m == WM_MOUSEMOVE) lastMouse() = Vec3((float)(short)LOWORD(l), (float)(short)HIWORD(l), 0.0f);
        return CallWindowProcW(door(), h, m, w, l);
    }
    void run() {
        door() = (WNDPROC)SetWindowLongPtrW(st.window().hwnd(), GWLP_WNDPROC, (LONG_PTR)&App::atTheDoor);
        bool wasDown = false;
        st.panel = [this](DevUI& ui) { panel(ui); };
        LARGE_INTEGER freq, prev, now;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&prev);
        bool turning = false;
        for (;;) {
            Window& win = st.window();
            win.beginFrame();
            if (!win.pumpMessages() || win.keyPressed(VK_ESCAPE)) return;
            if (win.width() < 200 || win.height() < 200) { Sleep(30); continue; }
            if (win.resized()) { st.gfx().resize(win.width(), win.height()); panelX = 0.0f; }
            QueryPerformanceCounter(&now);
            const float raw = (float)((double)(now.QuadPart - prev.QuadPart) / (double)freq.QuadPart), dt = clampf(raw, 1.0f / 500.0f, 1.0f / 15.0f);
            prev = now;
            frameMs = lerpf(frameMs, 1000.0f * raw, frameMs > 0.0f ? 0.1f : 1.0f);

            DevUIInput in;
            in.mouseX = win.mouseX();
            in.mouseY = win.mouseY();
            in.mouseClicked = hand().clicks > 0 && !wasDown;
            in.mouseDown = win.keyDown(VK_LBUTTON) || in.mouseClicked;
            if (hand().up && (wasDown || in.mouseClicked)) {      // one frame more, where it was let go
                in.mouseX = hand().x;
                in.mouseY = hand().y;
                in.mouseDown = true;
            }
            hand().up = false;
            hand().clicks = 0;
            wasDown = in.mouseDown;
            in.navUp = win.keyPressed(VK_UP);
            in.navDown = win.keyPressed(VK_DOWN);
            in.navLeft = win.keyPressed(VK_LEFT);
            in.navRight = win.keyPressed(VK_RIGHT);
            in.navActivate = win.keyPressed(VK_RETURN);
            in.navFast = win.keyDown(VK_SHIFT);
            // By the panel's own place and not by wantsMouse(): that one is a frame
            // old, and a picture taken in between has no panel in it.
            const bool onPanel = (in.mouseX >= panelX && in.mouseX <= panelX + panelW) || st.ui().wantsMouse();
            if (in.mouseClicked) { turning = !onPanel; lastX = in.mouseX; }
            if (!in.mouseDown) turning = false;
            if (turning) st.turn += (in.mouseX - lastX) * 0.010f;
            lastX = in.mouseX;
            if (win.wheel() != 0.0f && !onPanel) frame = (frame + (win.wheel() > 0.0f ? 1 : 3)) % 4;
            if (win.keyPressed('S')) todo = 6;
            if (win.keyPressed('R')) todo = 4;

            step(dt);
            dress();
            st.marginRight = panelW + 24.0f;
            st.draw(in);
            const bool moved = todo == 7;
            act();
            hurry = moved || (hurry && in.mouseDown);
            if (!said.empty() && (saidFor -= raw) < 0.0f) said.clear();
        }
    }
    float lastX = 0.0f;

    // How long a frame takes, and what of it: the window is only as quick to
    // the mouse as this, and a click shorter than a frame is lost.
    int bench() {
        st.panel = [this](DevUI& ui) { panel(ui); };
        st.marginRight = 404.0f;
        const auto run = [&](const char* name, bool move) {
            LARGE_INTEGER a, b, freq;
            QueryPerformanceFrequency(&freq);
            for (int i = 0; i < 10; ++i) { step(1.0f / 60.0f); dress(); st.draw(DevUIInput()); }
            QueryPerformanceCounter(&a);
            const int n = 40;
            for (int i = 0; i < n; ++i) {
                hurry = move;
                if (move) { spec.age = 10.0f + (float)i; changed(0.0f); }
                step(1.0f / 60.0f);
                dress();
                st.draw(DevUIInput());
            }
            QueryPerformanceCounter(&b);
            std::printf("  %-34s %6.1f ms a frame\n", name, (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)freq.QuadPart / n);
        };
        ghost = false;
        run("standing, no outline", false);
        ghost = true;
        run("standing", false);
        run("a slider on the move", true);
        frame = 3;
        run("standing, foot close up", false);
        frame = 0;
        going = Walks;
        run("walking", false);
        going = Stands;
        ages();
        run("eleven ages", false);
        going = Walks;
        run("eleven ages walking", false);
        return 0;
    }

    // ---- nobody at the mouse ---------------------------------------------------
    // Clicks every row of the panel at four fifths of its slider and says what
    // became of the person: what moved, how fast, and whether the body on the
    // screen is the body that was asked for.
    int selftest() {
        st.panel = [this](DevUI& ui) { panel(ui); };
        st.marginRight = 404.0f;
        int bad = 0;
        const auto check = [&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("  FAIL %s\n", what); } };
        struct Row { const char* name; float BodySpec::* field; bool seen; } rows[] = {
            { "age", &BodySpec::age, false }, { "female", &BodySpec::female, false }, { "build", &BodySpec::build, false },
            { "legs", &BodySpec::legs, false }, { "arms", &BodySpec::arms, false }, { "shoulders", &BodySpec::shoulders, false },
            { "hips", &BodySpec::hips, false }, { "head", &BodySpec::head, false }, { "hands", &BodySpec::hands, false }, { "feet", &BodySpec::feet, false } };
        bool tall = false, buttons[7] = {}, buttonRow[34] = {}, options = false;
        BodySpec from;
        from.age = 9.0f;
        spec = from;
        one();
        step(1.0f / 60.0f);
        dress();
        st.draw(DevUIInput());
        float slowest = 0.0f;
        const float rowH = st.ui().rowHeight(), top = panelY + rowH;
        for (int press = 0; press < 34 * 3; ++press) {
            const int r = press % 34;
            const float across = press < 34 ? 0.90f : press < 68 ? 0.50f : 0.20f;    // sliders and arrows, then the other buttons
            if (across < 0.9f && !buttonRow[r]) continue;
            spec = from; byAge = true; going = Stands; show = view = frame = 0; ghost = true; dressed = sockets = false;
            openWho = openShape = openView = true;
            one();
            step(1.0f / 60.0f);
            dress();
            const BodyPlan was = cast[0]->rig.plan;
            const float massWas = cast[0]->who.phys.mass, heightWas = cast[0]->who.phys.height;
            height = heightWas;
            const std::vector<SkinVertex> bodyWas = fittedMesh.verts;
            DevUIInput in;
            in.mouseX = panelX + panelW * across;
            in.mouseY = top + rowH * ((float)r + 0.5f);
            in.mouseDown = in.mouseClicked = true;
            st.draw(in);
            in.mouseDown = in.mouseClicked = false;
            in.mouseX = in.mouseY = -100.0f;
            LARGE_INTEGER t0, t1, freq;
            QueryPerformanceFrequency(&freq);
            const int asked = todo;
            if (asked > 0 && asked < 7) buttons[asked] = buttonRow[r] = true;
            if (asked != 6) act(); else todo = 0;
            QueryPerformanceCounter(&t0);
            step(1.0f / 60.0f);
            dress();
            QueryPerformanceCounter(&t1);
            const float ms = (float)((double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart), bent = bendMs, fitted = fitMs;
            st.draw(in);
            options = options || going != Stands || show || view || frame;
            if (asked != 7) continue;
            slowest = std::max(slowest, ms);
            for (int i = 0; i < 40; ++i) step(1.0f / 60.0f);
            dress();
            const Actor& a = *cast[0];
            const char* name = "height";
            bool known = false;
            for (Row& x : rows) if (spec.*(x.field) != from.*(x.field)) { x.seen = known = true; name = x.name; }
            if (!known) { tall = tall || !byAge; }
            float moved = 0.0f;                  // the point that went furthest, centimetres
            for (size_t i = 0; i < std::min(bodyWas.size(), fittedMesh.verts.size()); ++i) moved = std::max(moved, 100.0f * length(fittedMesh.verts[i].pos - bodyWas[i].pos));
            std::printf("  %-10s height %.3f -> %.3f  mass %5.1f -> %5.1f  leg %.3f -> %.3f  arm %.3f -> %.3f  shoulders %.3f -> %.3f  body moved %.1f cm, in %.1f ms (refit %.1f, with the card %.1f)\n", name,
                        was.height, a.rig.plan.height, massWas, a.who.phys.mass, was.hipY, a.rig.plan.hipY,
                        was.upperArm + was.forearm + was.hand, a.rig.plan.upperArm + a.rig.plan.forearm + a.rig.plan.hand, 2.0f * was.shoulderX, 2.0f * a.rig.plan.shoulderX, moved, ms, bent, fitted);
            check(std::fabs(a.rig.plan.height - a.who.plan.height) < 1.0e-4f && std::fabs(a.rig.plan.hipY - a.who.plan.hipY) < 1.0e-4f, "the rig got to where the slider is");
            check(a.fitted == a.rig.version, "the body on the screen is of this rig");
            if (known || spec.height > 0.0f || height != heightWas) check(moved > 0.2f, "the body on the screen moved");
        }
        for (const Row& x : rows) check(x.seen, x.name);
        check(tall, "height");
        check(buttons[1] && buttons[2] && buttons[3] && buttons[4] && buttons[5] && buttons[6], "all six buttons");
        check(options, "the options");
        std::printf("  slowest first frame after a slider %.1f ms, a refit %.1f ms\n%s\n", slowest, fitMs, bad ? "FAILED" : "all good");
        return bad ? 1 : 0;
    }
};

int wmain(int argc, wchar_t** argv) {
    App app;
    std::string shotName, folder;
    bool row = false, plan = false, crowd = false, panel = false, test = false, bench = false;
    const auto word = [&](int i) { return i < argc ? std::wstring(argv[i]) : std::wstring(); };
    const auto number = [&](int& i) { ++i; return i < argc ? (float)_wtof(argv[i]) : 0.0f; };
    for (int i = 1; i < argc; ++i) {
        const std::wstring a = word(i);
        if (a == L"-age") app.spec.age = number(i);
        else if (a == L"-height") { app.height = number(i); app.byAge = app.height <= 0.0f; }
        else if (a == L"-female") app.spec.female = number(i);
        else if (a == L"-build") app.spec.build = number(i);
        else if (a == L"-legs") app.spec.legs = number(i);
        else if (a == L"-arms") app.spec.arms = number(i);
        else if (a == L"-shoulders") app.spec.shoulders = number(i);
        else if (a == L"-hips") app.spec.hips = number(i);
        else if (a == L"-head") app.spec.head = number(i);
        else if (a == L"-hands") app.spec.hands = number(i);
        else if (a == L"-feet") app.spec.feet = number(i);
        else if (a == L"-random") {
            PeopleMix all;
            all.ageMin = 2.0f;
            uint32_t rng = (uint32_t)number(i) * 2654435761u;
            app.spec = randomSpec(rng, all);
            app.height = app.spec.height;
            app.byAge = false;
        }
        else if (a == L"-row") row = true;
        else if (a == L"-plan") plan = true;
        else if (a == L"-street") { crowd = true; app.dice = (uint32_t)number(i); }
        else if (a == L"-walk") app.going = Walks;
        else if (a == L"-run") app.going = Runs;
        else if (a == L"-bones") app.show = 2;
        else if (a == L"-mesh") app.show = 1;
        else if (a == L"-noghost") app.ghost = false;
        else if (a == L"-panel") panel = true;
        else if (a == L"-dressed") app.dressed = true;
        else if (a == L"-selftest") test = true;
        else if (a == L"-bench") test = bench = true;
        else if (a == L"-view") { const std::wstring v = word(++i); app.view = v == L"side" ? 1 : v == L"back" ? 2 : v == L"quarter" ? 3 : 0; }
        else if (a == L"-frame") { const std::wstring v = word(++i); app.frame = v == L"head" ? 1 : v == L"hand" ? 2 : v == L"foot" ? 3 : 0; }
        else if (a == L"-shot") { const std::wstring v = word(++i); for (wchar_t c : v) shotName.push_back(c < 128 ? (char)c : '_'); }
        else { std::printf("unknown: %ls (the top of tests/skeleton_view.cpp has the list)\n", a.c_str()); return 2; }
    }
    const bool shoot = !shotName.empty() || test;
    if (shoot) {
        const size_t cutAt = shotName.find_last_of("\\/");
        if (cutAt != std::string::npos) { folder = shotName.substr(0, cutAt); shotName = shotName.substr(cutAt + 1); }
        if (shotName.size() > 4 && shotName.substr(shotName.size() - 4) == ".png") shotName.resize(shotName.size() - 4);
    }
    const int screenW = GetSystemMetrics(SM_CXSCREEN), screenH = GetSystemMetrics(SM_CYSCREEN);
    if (!app.open(shoot ? 1760 : std::min(1760, screenW * 9 / 10), shoot ? 990 : std::min(1000, screenH * 85 / 100), !shoot, folder)) return 1;
    if (row) app.ages();
    else if (plan) app.plan();
    else if (crowd) app.street();
    else app.one();
    if (test) return bench ? app.bench() : app.selftest();
    if (!shoot) { app.run(); return 0; }

    app.step(1.0f / 120.0f);
    for (int i = 0; app.going != Stands && i < 480; ++i) app.step(1.0f / 120.0f);
    app.dress();
    if (panel) {
        app.st.panel = [&app](DevUI& ui) { app.panel(ui); };
        app.st.marginRight = 404.0f;
    }
    return app.st.shot(shotName) ? 0 : 1;
}
