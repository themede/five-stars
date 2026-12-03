// =============================================================================
//  Talk.h - volumes that notice a body, and the conversation that follows.
//
//  The town already has places: a door you can stand next to, a crossing you
//  can wait at, a car you can climb into. None of those are a STORY. Nothing
//  could say "you walked into this room" or hold a line of speech on the
//  screen until the player asked for the next one. Closing the window threw
//  the day away; walking past a person threw the greeting away.
//
//  This is that missing machine:
//
//      Flags       a named blackboard. A choice writes a number; a volume
//                  reads it. Nothing else in the engine has to know the
//                  words "curious" or "wants_car".
//      Trigger     an XZ box or disc. Enter, leave, pulse while inside,
//                  or wait for a use key. A thin hysteresis so a body on
//                  the face does not chatter. A facing test so you talk
//                  to the person you are looking at, not the one behind.
//      TalkPlayer  pages of speech with a typewriter, a hold so a line
//                  cannot be skipped the frame it appears, and optional
//                  replies that write flags.
//      TalkWorld   the three, ticked together. A trigger's action is
//                  "set a flag" or "start this script". That is the
//                  whole of the handshake.
//
//  Units: metres, seconds. Same LH coords as the rest. Containment is XZ
//  by default - a slope must not hide a greeting under the feet. Drawing
//  goes through DevUI so the overlay pass is the only one.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

class DevUI;

// ---------------------------------------------------------------- flags -----
class Flags {
public:
    void clear();
    bool has(const char* name) const;
    int  get(const char* name, int def = 0) const;
    bool truth(const char* name) const { return get(name, 0) != 0; }
    void set(const char* name, int value);
    int  add(const char* name, int delta);
    int  count() const { return m_n; }

private:
    static const int kMax = 48;
    struct Rec { char name[32]; int value; };
    Rec m_rec[kMax] = {};
    int m_n = 0;
    int find(const char* name) const;
};

// -------------------------------------------------------------- trigger -----
enum class VolumeKind   : uint8_t { Box = 0, Sphere };
enum class TriggerMode  : uint8_t { Once = 0, Repeat, While };
enum class TriggerFire  : uint8_t { Auto = 0, Use };
enum class TriggerAct   : uint8_t { None = 0, SetFlag, ClearFlag, AddFlag, StartTalk };

struct TriggerDef {
    char        id[32] = {};
    VolumeKind  kind = VolumeKind::Box;
    Vec3        center;
    Vec3        half = Vec3(1.6f, 1.5f, 1.6f);
    float       radius = 2.2f;
    bool        useY = false;          // false: infinite vertical slab
    TriggerMode mode = TriggerMode::Once;
    TriggerFire fire = TriggerFire::Auto;
    float       cooldown = 0.0f;
    float       period = 1.0f;         // While pulse
    float       hysteresis = 0.18f;
    char        need[32] = {};
    char        forbid[32] = {};
    bool        needFacing = false;
    float       facingDot = 0.25f;
    TriggerAct  act = TriggerAct::None;
    char        actArg[32] = {};
    int         actValue = 1;
    char        prompt[40] = {};
    bool        enabled = true;
};

struct TriggerLive {
    TriggerDef def;
    bool  inside = false;
    bool  used = false;        // Once, consumed forever
    bool  usedStay = false;    // already fired this visit
    float coolLeft = 0.0f;
    float periodLeft = 0.0f;
};

// ------------------------------------------------------------- dialogue -----
struct TalkChoice {
    char label[48] = {};
    char setFlag[32] = {};
    int  setValue = 1;
    int  next = -1;            // -1 end, >=0 jump to that line
};

struct TalkLine {
    char speaker[32] = {};
    char text[256] = {};
    float minHold = 0.28f;
    float cps = 46.0f;         // typewriter, glyphs / second
    int   choiceCount = 0;
    TalkChoice choices[4];
};

struct TalkScript {
    char id[32] = {};
    int  lineCount = 0;
    TalkLine lines[12];
};

class TalkPlayer {
public:
    void clear();
    bool start(const TalkScript& script);
    void update(float dt);

    // E: if the line is still typing, dump it. If it is ready and has no
    // replies, go to the next page or close. Returns true when something
    // actually changed.
    bool advance();
    bool pick(int choice);
    void skip();

    bool active() const { return m_active; }
    bool canAdvance() const;
    bool hasChoices() const;
    bool lineOpen() const;             // typewriter finished

    const char* id() const { return m_script.id; }
    const char* speaker() const;
    const char* text() const;          // full current line
    void revealed(char* dst, int dstN) const;
    int  shown() const { return m_shown; }
    int  total() const { return m_total; }
    float reveal01() const;
    float hold() const { return m_hold; }
    int  lineIndex() const { return m_line; }
    int  lineCount() const { return m_script.lineCount; }
    int  choiceCount() const;
    const TalkChoice* choice(int i) const;

    // True once after the conversation closes, then clears.
    bool consumeFinished();
    const char* lastId() const { return m_lastId; }

    void draw(DevUI& ui, float screenW, float screenH) const;

private:
    const TalkLine* cur() const;
    void beginLine(int i);
    void applyChoice(const TalkChoice& c);

    TalkScript m_script;
    bool  m_active = false;
    int   m_line = 0;
    int   m_shown = 0;
    int   m_total = 0;
    float m_revealT = 0.0f;
    float m_hold = 0.0f;
    bool  m_finished = false;
    char  m_lastId[32] = {};
    Flags* m_flags = nullptr;
    friend class TalkWorld;
    void bindFlags(Flags* f) { m_flags = f; }
};

// -------------------------------------------------------------- events ------
enum class TalkEventKind : uint8_t {
    Enter = 0, Exit, Pulse, Used, TalkStart, TalkEnd, FlagSet
};

struct TalkEvent {
    TalkEventKind kind = TalkEventKind::Enter;
    char id[32] = {};
    char arg[32] = {};
    int  value = 0;
};

// --------------------------------------------------------------- world ------
class TalkWorld {
public:
    Flags& flags() { return m_flags; }
    const Flags& flags() const { return m_flags; }
    TalkPlayer& player() { return m_talk; }
    const TalkPlayer& player() const { return m_talk; }

    void clear();
    void loadDemo(const Vec3& spawn);

    int  addTrigger(const TriggerDef& t);
    int  addScript(const TalkScript& s);
    int  triggerCount() const { return m_tn; }
    int  scriptCount() const { return m_sn; }
    const TriggerLive& trigger(int i) const { return m_trig[i]; }
    const TalkScript* findScript(const char* id) const;

    void update(const Vec3& pos, float yaw, float dt);
    bool use();
    bool pick(int choice);
    bool talking() const { return m_talk.active(); }

    // Standing in a Use volume that is allowed to fire, and not already talking.
    bool nearUse() const;
    const char* prompt() const;

    int  eventCount() const { return m_en; }
    const TalkEvent& event(int i) const { return m_ev[i]; }
    void clearEvents() { m_en = 0; }
    bool consumeFinished();

    void draw(DevUI& ui, float screenW, float screenH) const;

    // Helpers for tests and authored scenes.
    static TriggerDef makeBox(const char* id, const Vec3& center, const Vec3& half);
    static TriggerDef makeDisc(const char* id, const Vec3& center, float radius);
    static void setId(char* dst, int n, const char* src);

private:
    static const int kMaxT = 32;
    static const int kMaxS = 16;
    static const int kMaxE = 24;

    bool rawInside(const TriggerDef& d, const Vec3& p) const;
    bool stayInside(const TriggerDef& d, const Vec3& p) const;
    bool gated(const TriggerDef& d) const;
    bool facingOk(const TriggerDef& d, const Vec3& pos, float yaw) const;
    bool canAuto(const TriggerLive& L) const;
    void fire(TriggerLive& L, TalkEventKind kind);
    void doAction(const TriggerDef& d);
    bool startTalk(const char* id);
    void pushEvent(TalkEventKind kind, const char* id, const char* arg = "", int value = 0);
    void tickStory();

    Flags m_flags;
    TalkPlayer m_talk;
    TriggerLive m_trig[kMaxT];
    int m_tn = 0;
    TalkScript m_scripts[kMaxS];
    int m_sn = 0;
    TalkEvent m_ev[kMaxE];
    int m_en = 0;
    Vec3  m_pos;
    float m_yaw = 0.0f;
    int   m_useIdx = -1;
    bool  m_talkEnded = false;
};

} // namespace pm
