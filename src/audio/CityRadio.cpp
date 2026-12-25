// CityRadio.cpp - see CityRadio.h. A deck plays one station: it asks the guide what is
// on, has it written, strikes the notes as they come due, and sends the band through a
// limiter and then through whatever loudspeaker it is heard from.
#include "CityRadio.h"
#include "CityRadioKit.h"
#include <algorithm>
#include <cstring>
#include <xmmintrin.h>

namespace pm {
using namespace cityradio;

static_assert(CityRadio::kStations == cityradio::kStations, "one list of stations");

namespace {
struct Speaker { float low, high, wide, boom, hall; };             // Hz, Hz, share, share, share
Speaker speaker(RadioWhere w) {
    switch (w) {
    case RadioWhere::Cabin:   return { 45.0f, 10500.0f, 0.80f, 0.30f, 0.0f };
    case RadioWhere::Passing: return { 40.0f, 700.0f, 0.0f, 0.60f, 0.0f };
    case RadioWhere::Shop:    return { 300.0f, 4200.0f, 0.0f, 0.0f, 0.45f };
    default:                  return { 330.0f, 6000.0f, 0.3f, 0.0f, 0.0f };
    }
}
inline float slide(float hz) { return 1.0f - std::exp(-6.2831853f * hz / (float)kRate); }
}

struct CityRadio::Deck {
    Guide guide;
    Band  band;
    Piece piece;
    int   station = -1, index = 0, pos = 0, length = 0;
    size_t next = 0;
    double startAt = 0.0;                         // the piece's first second, by the world's clock
    // What is on the way out, so that a change of station is a turn of the knob and not a cut.
    float open = 0.0f;                            // 0 shut .. 1 open
    // The limiter looks one block ahead.
    float lateL[kBlock] = {}, lateR[kBlock] = {};
    float pull = 1.0f, wanted = 1.0f;
    float dcL = 0, dcR = 0, dullL = 0, dullR = 0;
    // The loudspeaker.
    float left = 0, right = 0;
    float hpL = 0, hpR = 0, hpL2 = 0, hpR2 = 0, lpL = 0, lpR = 0, lpL2 = 0, lpR2 = 0, boomL = 0, boomR = 0;
    float cut = 8000.0f;
    float hall[4096] = {};
    int   hallAt = 0;
    float outL[kBlock] = {}, outR[kBlock] = {};

    void begin(int item, int from) {
        index = item;
        piece = guide.plan(item);
        if (piece.kind == ItemKind::Music) writePiece(piece); else writeTalk(piece, station);
        length = piece.samples();
        pos = from; next = 0;
        while (next < piece.notes.size() && piece.notes[next].at < from) {
            const Note& n = piece.notes[next++];
            if (n.at + n.hold > from) band.strike(n, piece.parts[n.part], 0, from - n.at);
        }
    }
    void tune(int st, double clock) {
        station = st;
        guide.tune(st);
        band.silence();
        const Guide::Spot s = guide.at(clock);
        startAt = s.start;
        begin(s.index, std::max((int)((clock - s.start) * kRate), 0));
    }
    double clock() const { return startAt + (double)pos / kRate; }

    // One block of the station itself, evened out: outL and outR.
    void play() {
        while (next < piece.notes.size() && piece.notes[next].at < pos + kBlock) {
            const Note& n = piece.notes[next++];
            band.strike(n, piece.parts[n.part], std::max(n.at - pos, 0));
        }
        float l[kBlock], r[kBlock];
        band.play(l, r, kBlock, piece.room, piece.air);
        pos += kBlock;
        if (pos >= length) { startAt += (double)length / kRate; begin(index + 1, pos - length); }
        const float gain = cityradio::station(station).level, dull = slide(lerpf(17000.0f, 6500.0f, piece.dust)), dc = slide(18.0f);
        float peak = 1e-6f;
        for (int i = 0; i < kBlock; ++i) {
            dcL += dc * (l[i] - dcL); dcR += dc * (r[i] - dcR);
            dullL += dull * (l[i] - dcL - dullL); dullR += dull * (r[i] - dcR - dullR);
            l[i] = gain * dullL; r[i] = gain * dullR;
            peak = std::fmax(peak, std::fmax(std::fabs(l[i]), std::fabs(r[i])));
        }
        // The block that goes out now is the one before. By its end the gain has to suit
        // both it and the new one; a gain that lets go does so slowly.
        const float need = std::fmin(1.0f, 0.90f / peak);
        const float to = std::fmin(std::fmin(wanted, need), pull + 0.0035f);
        for (int i = 0; i < kBlock; ++i) {
            const float g = pull + (to - pull) * (float)(i + 1) / (float)kBlock;
            outL[i] = lateL[i] * g; outR[i] = lateR[i] * g;
        }
        std::memcpy(lateL, l, sizeof l); std::memcpy(lateR, r, sizeof r);
        pull = to; wanted = need;
    }

    // Adds a block as it is heard from where it stands.
    void add(const Order& o, float* mixL, float* mixR) {
        const bool other = o.station != station || (station >= 0 && std::fabs(o.clock - clock()) > 2.5);
        if (station < 0) {
            if (o.station < 0) return;
            tune(o.station, o.clock);
            open = 0.0f;
        }
        const float before = open;
        const bool closing = other && o.station != station;
        const bool jump = other && !closing;
        open = moveTowards(open, closing || jump ? 0.0f : 1.0f, (float)kBlock / (0.05f * kRate));
        if (open <= 0.0f && before <= 0.0f && (closing || jump)) {
            left = right = 0.0f;
            if (o.station < 0) { station = -1; band.silence(); return; }
            tune(o.station, o.clock);
            return;
        }
        play();
        const Speaker s = speaker(o.where);
        cut += 0.05f * (std::fmin(o.cut, s.high) - cut);
        const float hp = slide(s.low), lp = slide(cut), bo = slide(130.0f);
        const float toL = o.station == station ? o.left : left, toR = o.station == station ? o.right : right;
        for (int i = 0; i < kBlock; ++i) {
            const float t = (float)(i + 1) / (float)kBlock;
            const float mid = 0.5f * (outL[i] + outR[i]), side = 0.5f * (outL[i] - outR[i]) * s.wide;
            float l = mid + side, r = mid - side;
            boomL += bo * (l - boomL); boomR += bo * (r - boomR);
            l += s.boom * boomL; r += s.boom * boomR;
            hpL += hp * (l - hpL); hpR += hp * (r - hpR);
            l -= hpL; r -= hpR;
            hpL2 += hp * (l - hpL2); hpR2 += hp * (r - hpR2);
            lpL += lp * (l - hpL2 - lpL); lpR += lp * (r - hpR2 - lpR);
            lpL2 += lp * (lpL - lpL2); lpR2 += lp * (lpR - lpR2);
            l = lpL2; r = lpR2;
            if (s.hall > 0.0f) {                  // tiles and a glass counter
                const float a = hall[(hallAt - 1013) & 4095], b = hall[(hallAt - 1627) & 4095], c = hall[(hallAt - 2459) & 4095];
                hall[hallAt & 4095] = l + 0.30f * (a - b) + 0.22f * c + 1e-16f;
                l += s.hall * (a + 0.7f * c); r += s.hall * (b + 0.7f * c);
            } else hall[hallAt & 4095] = 0.0f;
            ++hallAt;
            const float shutter = before + (open - before) * t;
            mixL[i] += l * (left + (toL - left) * t) * shutter;
            mixR[i] += r * (right + (toR - right) * t) * shutter;
        }
        left = toL; right = toR;
    }
};

struct CityRadio::Guides {
    Guide of[cityradio::kStations];
    Piece piece;                                  // what the player's own station is playing, planned
    int   station = -1, index = -1;
    double start = 0.0;
    Guides() { for (int i = 0; i < cityradio::kStations; ++i) of[i].tune(i); }
    CityRadioNow tell(int st, double clock) {
        CityRadioNow n;
        const Guide::Spot s = of[st].at(clock);
        if (st != station || s.index != index) { piece = of[st].plan(s.index); station = st; index = s.index; }
        n.station = st;
        n.kind = (CityRadioTalk)(int)piece.kind;
        n.title = piece.title; n.by = piece.by;
        n.at = clock - s.start; n.length = s.length;
        n.part = piece.sectionAt(n.at);
        for (const Line& l : piece.lines) if (n.at >= l.at && n.at < l.at + l.len + 0.25) { n.who = l.who; n.line = l.text; }
        return n;
    }
};

const char* CityRadio::call(int i) { return i < 0 || i >= kStations ? "OFF" : cityradio::station(i).call; }
const char* CityRadio::name(int i) { return i < 0 || i >= kStations ? "off" : cityradio::station(i).name; }
const char* CityRadio::motto(int i) { return i < 0 || i >= kStations ? "" : cityradio::station(i).line; }
const char* CityRadio::host(int i) { return i < 0 || i >= kStations ? "" : cityradio::station(i).host; }
const char* CityRadio::style(int i) {
    static const char* const kStyle[kStations] = { "hard bop", "soul", "disco", "beats", "salsa", "chamber music", "ambient" };
    return i < 0 || i >= kStations ? "" : kStyle[i];
}
int CityRadio::stationOfCar(int id) {
    Rng r((uint32_t)id * 40503u + 17u);
    if (!r.chance(0.22f)) return -1;
    static const int kLoud[] = { 1, 2, 2, 3, 3, 3, 4, 4, 0 };          // nobody blasts a quartet out of a window
    return r.pick(kLoud);
}
int CityRadio::stationOfShop(const char* name) {
    uint32_t h = 2166136261u;
    for (const char* s = name; s && *s; ++s) h = (h ^ (uint32_t)(unsigned char)*s) * 16777619u;
    return Rng(h).below(kStations);
}

CityRadio::CityRadio() : m_guides(new Guides) {}
CityRadio::~CityRadio() = default;
void CityRadio::init() {
    (void)tables();
    // The first note of all evens up the instruments; better now than on the air.
    std::unique_ptr<Band> warm(new Band);
    warm->strike(Note{}, Part{}, 0);
    for (auto& d : m_deck) d.reset(new Deck);
}

void CityRadio::update(const CityRadioFeed& f) {
    Orders& o = m_hand.write();
    o = Orders{};
    o.frame = ++m_frame;
    const float mine = saturate(f.gain);
    if (f.station >= 0 && f.station < kStations && mine > 0.0f) {
        o.own.station = f.station; o.own.clock = f.clock; o.own.where = f.where;
        o.own.left = o.own.right = 0.80f * mine;
    }
    if (f.station >= 0 && f.station < kStations) m_now = m_guides->tell(f.station, f.clock); else m_now = CityRadioNow{};
    // The loudest of the others; the one that is on has to be beaten clearly.
    const CityRadioSource* best = nullptr;
    float loudest = 0.012f, bestGain = 0;
    for (int i = 0; i < f.otherCount; ++i) {
        const CityRadioSource& s = f.others[i];
        if (s.station < 0 || s.station >= kStations) continue;
        const float d = length(s.pos - f.ear), reach = s.where == RadioWhere::Passing ? 5.0f : 4.0f;
        const float edge = saturate((s.where == RadioWhere::Passing ? 48.0f - d : 30.0f - d) * 0.12f);       // gone, not cut, at the end
        const float g = s.gain * edge * reach * reach / (reach * reach + d * d) * (1.0f - 0.75f * saturate(f.shut));
        const float w = g * (s.id == m_outside ? 1.5f : 1.0f);
        if (w > loudest) { loudest = w; bestGain = g; best = &s; }
    }
    m_outside = best ? best->id : -1;
    if (best) {
        const Vec3 to = best->pos - f.ear;
        const float d = length(to), side = d > 0.3f ? clampf(dot(to, f.right) / d, -1.0f, 1.0f) * saturate(d * 0.4f) : 0.0f;
        const float a = 0.7853982f * (1.0f + 0.85f * side);
        o.other.station = best->station; o.other.clock = f.clock; o.other.where = best->where;
        o.other.left = bestGain * std::cos(a); o.other.right = bestGain * std::sin(a);
        // A car's windows are up, or down; the air takes the top off with distance.
        const float window = best->where == RadioWhere::Passing ? ((best->id * 7 & 31) < 9 ? 3200.0f : 380.0f) : 5200.0f;
        o.other.cut = std::fmin(window, 9000.0f / (1.0f + 0.05f * d)) * (1.0f - 0.6f * saturate(f.shut));
    }
    m_hand.publish();
}
CityRadioNow CityRadio::at(int station, double clock) {
    if (station < 0 || station >= kStations) return CityRadioNow{};
    Guides g;
    return g.tell(station, clock);
}

void CityRadio::mix(float* stereo, int frames) {
    std::memset(stereo, 0, sizeof(float) * 2 * (size_t)frames);
    if (!m_deck[0]) return;
    const unsigned was = _MM_GET_FLUSH_ZERO_MODE();
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    const Orders o = m_hand.read();
    float l[kBlock], r[kBlock];
    for (int i = 0; i < frames;) {
        if (m_restAt >= kBlock) {
            std::memset(l, 0, sizeof l); std::memset(r, 0, sizeof r);
            m_deck[0]->add(o.own, l, r);
            m_deck[1]->add(o.other, l, r);
            for (int k = 0; k < kBlock; ++k) { m_rest[2 * k] = l[k]; m_rest[2 * k + 1] = r[k]; }
            m_restAt = 0;
        }
        const int n = std::min(frames - i, kBlock - m_restAt);
        std::memcpy(stereo + 2 * i, m_rest + 2 * m_restAt, sizeof(float) * 2 * (size_t)n);
        i += n; m_restAt += n;
    }
    _MM_SET_FLUSH_ZERO_MODE(was);
}
void CityRadio::mixInto(short* stereo, int frames) {
    float block[512];
    while (frames > 0) {
        const int n = std::min(frames, 256);
        mix(block, n);
        for (int i = 0; i < 2 * n; ++i) {
            // Straight through up to three quarters, then a knee that ends at full scale.
            float x = (float)stereo[i] * (1.0f / 32768.0f) + volume * block[i];
            const float a = std::fabs(x);
            if (a > 0.75f) x = std::copysign(0.75f + 0.249f * (1.0f - std::exp(-(a - 0.75f) / 0.249f)), x);
            stereo[i] = (short)std::lround(x * 32767.0f);
        }
        stereo += 2 * n; frames -= n;
    }
}

} // namespace pm
