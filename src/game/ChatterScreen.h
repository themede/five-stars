// =============================================================================
//  ChatterScreen.h - what the street says, written over its heads, and the few things
//  the player can say to it.
//
//  Three plates at the most besides the answer to the player. They stand over whoever
//  speaks, get out of each other's way and of everything the play overlay has on the
//  screen, and pale with distance. A plate that finds no room is left out: better one
//  remark the less than one over the map.
//
//      screen.input(chat, way, playerFeet, keys);            // before the weapons' digits
//      if (screen.asking()) ... the digits are ours this frame
//      screen.draw(ui, w, h, view, chat, way);               // with the overlay
// =============================================================================
#pragma once
#include <unordered_map>
#include <vector>
#include "Chatter.h"
#include "ChatterWay.h"
#include "JobBoard.h"

namespace pm {

struct ChatView {
    Vec3  eye, fwd = Vec3(0, 0, 1), right = Vec3(1, 0, 0), up = Vec3(0, 1, 0);
    float tanHalf = 0.5f;              // of half the vertical angle
};
struct ChatKeys {
    bool talk = false, back = false;   // pressed in this frame
    int  digit = 0;                    // 1..9, 0 for none
};
struct ChatBox { float x0, y0, x1, y1; };

// Somebody who has more to say than Chatter knows (SoulTalk.h): the menu is theirs then, and
// Chatter only makes them stand still.
enum class ChatOtherDoes { Stay = 0, Way, Leave };           // Way: Chatter's own page of places
struct ChatOther {
    virtual ~ChatOther() = default;
    virtual bool has(uint32_t key) const = 0;
    virtual void open(uint32_t key) = 0;
    virtual bool on() const = 0;
    virtual std::string title() const = 0;
    virtual std::vector<std::string> rows() const = 0;       // nine at the most
    virtual ChatOtherDoes choose(int row) = 0;
    virtual bool back() = 0;
    virtual void close(bool bye) = 0;
    virtual bool busy() const = 0;                           // still speaking
};

class ChatterScreen {
public:
    bool bubbles = true;               // the option: off leaves only answers to the player
    std::vector<ChatSpeech> also;      // said by others than the folk of Chatter, in this frame
    std::string key = ";";             // as the hint names it
    ChatOther* other = nullptr;

    void input(Chatter& chat, const ChatterWay& way, const Vec3& player, const ChatKeys& k);
    bool asking() const { return m_page != None; }
    // What else stands on the screen in this frame, in pixels; forgotten after draw().
    void keep(const ChatBox& b) { m_extra.push_back(b); }
    void draw(DevUI& ui, float w, float h, const ChatView& v, const Chatter& chat, const ChatterWay& way, std::vector<JobMark>* trace = nullptr);

    // The overlay's own places at this size.
    static void hud(float w, float h, float s, std::vector<ChatBox>& out);
    int left() const { return m_left; }                      // plates left out in the last frame
    int drawn() const { return m_drawn; }

private:
    enum Page { None = 0, Root, Places } m_page = None;
    std::vector<int> m_offer;                                // numbers of ChatterWay::places()
    std::vector<ChatBox> m_extra, m_taken;
    std::unordered_map<uint64_t, int> m_slot;                // where a plate stood last, so that it stays there
    int m_left = 0, m_drawn = 0;
};

} // namespace pm
