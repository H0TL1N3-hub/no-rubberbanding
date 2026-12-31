// The race itself. Four things, all of them only for AI cars and only while a race is running:
//  1. Elastic: every frame the game compares each AI car with you. The ones behind get extra engine power and the ones ahead are slowed
//     down, on top of fixed engine and grip bonuses. The numbers live in one table row per car. They are scaled just before the game's
//     own function runs and put back right after it, so nothing in the game stays changed.
//  2. Speed cap: each AI car is held at its own estimated top speed.
//  3. Script boosts: when a race script changes the power or top speed of an AI car, the change is scaled the same way as (1).
//  4. Lone leader: now and then one rival runs away from the other rivals, for a reason still unknown. It is marked until the race is over, and
//     the farther ahead of them it is, the lower its speed limit, set with the limit the game itself has in the table. Only rivals are compared:
//     what you do changes nothing. No other car is touched.
// 2 and 3 follow the behaviour documented by Fair Races (MIT, Glenn McClelland). This is an independent implementation.
#pragma once
#include "core.h"
namespace race {
using core::Entity;
// ---- settings ----
std::atomic<int> g_extra{0}, g_wait{10};  // % of what the game does: 0 = none, 100 = original game
std::atomic<int> g_cap{1}, g_lone{1};
int g_minCap = 40, g_margin = 100;        // m/s, %
bool g_record = false;
enum State { WAITING, READY, OTHER_MOD, FAILED };
std::atomic<int> g_elastic{WAITING}, g_speed{WAITING};

// ---- 1. elastic ----
constexpr int ROW = 0x88, MAX_CARS = 64;
#pragma pack(push, 1)
struct Row {
    uint8_t _0[0x18]; uint32_t id; uint32_t _1c; uint8_t* route; uint8_t _28[4];
    uint8_t help; uint8_t _2d[3]; float helpFrom, helpTo, fixedPower, power;        // power fades out between helpFrom and helpTo metres; fixedPower is constant
    uint8_t hold; uint8_t _41[3]; float holdFrom, limit1, holdTo, limit2;           // cars ahead of you: speed limits in m/s
    uint8_t force; uint8_t _55[3]; float centre, farBehind, gain, farAhead, loss;
    uint8_t bonusOn; uint8_t _6d[3]; float bonus, special; uint8_t _78[0x10];
};
#pragma pack(pop)
static_assert(sizeof(Row) == ROW && offsetof(Row, route) == 0x20 && offsetof(Row, help) == 0x2C && offsetof(Row, power) == 0x3C && offsetof(Row, hold) == 0x40 &&
              offsetof(Row, force) == 0x54 && offsetof(Row, loss) == 0x68 && offsetof(Row, bonusOn) == 0x6C && offsetof(Row, special) == 0x74, "row layout");
struct Saved { float holdFrom, limit1, limit2, gain, loss, fixedPower, power, bonus, special; uint8_t bonusOn, hold; };
void (*g_elasticOriginal)() = nullptr;
std::mutex g_recordMx;
std::string g_recorded;   // filled inside the hook, written to disk by the tick
ULONGLONG g_recordNext = 0;
int g_recordLines = 0;

Row* table(int& n, int& me) {
    n = *reinterpret_cast<int*>(core::g_base + game::kCount); me = *reinterpret_cast<int*>(core::g_base + game::kPlayerRow);
    return n > 1 && n <= MAX_CARS && me >= 0 && me < n ? reinterpret_cast<Row*>(core::g_base + game::kTable) : nullptr;
}
bool tableInUse() { __try { int n, me; return table(n, me) != nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
std::atomic<bool> g_slip{false}, g_slipEnded{false};  // race scripts switch slipstreaming on at the start and off at the end
float progress(const Row& r) { return r.id != 0x1FFFF && r.route ? *reinterpret_cast<const float*>(r.route + 0x160) : -100.f; }
int physics(const Row* r, int i) { int v; memcpy(&v, reinterpret_cast<const uint8_t*>(r + i) + 0x98, 4); return v; }  // how much detail the game gives the car: 1 full, 4 simplified (far from you)

// ---- 4. lone leader ----
float ALONE = 150, WAIT = 10;  // metres ahead of the next rival, and for how many seconds, to be marked (settings file)
constexpr float NONSENSE = 1500, OPEN = 100;                // metres: cannot be true; m/s: the game's own "no limit"
constexpr float FAR_AHEAD = 150, AHEAD = 100, CLOSE = 50;   // metres ahead of the next rival: lowest limit, limit at the pace of the others, no limit
constexpr float LOWEST = .85f, HIGHEST = 1.3f, FLOOR = .6f; // limit when far ahead and when nearly close, of the pace of the others; never less than this part of its own pace
constexpr float BRAKE = 1.5f, RISE = 3, ROOM = 5;           // how fast the limit changes, in m/s per second; m/s above the car's speed from where it comes down
constexpr int GROUP = 5; constexpr uint32_t NOBODY = 0x1FFFF;
struct Runner { uint32_t id; float at, shift, laps, speed, pace; bool here; };  // at: the game's counter; at + shift: metres since the start, without jumps
struct Lone { Runner c[MAX_CARS]; int n, best, held, place, rivals; uint32_t marked; float alone, limit, floor, most, slowed; ULONGLONG last; };  // held: row of the marked car, -1: none
Lone g_run = {{}, 0, -1, -1, 0, 0, NOBODY};
void forgetRunners(const char* why) {
    Lone& g = g_run;
    if (g.marked != NOBODY) {
        core::log("rival %d is free again: %s", g.best, why);
        core::log("rival %d since it was marked: at most %.0f m ahead of the other rivals, slowed down for %.0f s, last seen in place %d of %d rivals", g.best, g.most, g.slowed, g.place, g.rivals);
    }
    g.n = 0; g.best = g.held = -1; g.marked = NOBODY; g.alone = 0;
}
float limitAt(float lead, float pace) {
    if (lead < CLOSE) return OPEN;
    const float part = lead >= FAR_AHEAD ? LOWEST : lead >= AHEAD ? 1 - (1 - LOWEST) * (lead - AHEAD) / (FAR_AHEAD - AHEAD) : 1 + (HIGHEST - 1) * (AHEAD - lead) / (AHEAD - CLOSE);
    return std::clamp(pace * part, g_run.floor, OPEN);
}
void newRows(const Row* r, int n) {  // a car left the table or the rows moved: every car keeps what is known about it. Mostly new cars: another race
    static Runner was[MAX_CARS]; Lone& g = g_run;
    const int old = g.n; std::copy_n(g.c, old, was);
    int kept = 0;
    for (int i = 0; i < n; ++i) {
        const Runner* k = std::find_if(was, was + old, [&](const Runner& c) { return c.id == r[i].id && c.id != NOBODY; });
        const float p = progress(r[i]);
        if (k != was + old) { g.c[i] = *k; ++kept; } else g.c[i] = {r[i].id, std::isfinite(p) ? p : 0};
    }
    if (kept * 2 < std::max(n, old)) { forgetRunners("another race"); for (int i = 0; i < n; ++i) { const float p = progress(r[i]); g.c[i] = {r[i].id, std::isfinite(p) ? p : 0}; } }
    g.n = n; g.held = -1; g.alone = 0;
    for (int i = 0; i < n; ++i) if (g.marked != NOBODY && g.c[i].id == g.marked) g.held = i;
}
void watchLeader(const Row* r, int n, int me) {  // marks the rival that runs away and moves its limit, four times a second
    Lone& g = g_run;
    if (!g_lone || g_slipEnded) { if (g.n) forgetRunners("race over"); return; }
    const ULONGLONG t = GetTickCount64();
    bool same = g.n == n;
    for (int i = 0; same && i < n; ++i) same = g.c[i].id == r[i].id;
    if (!same) { if (!g.n) g.last = t; newRows(r, n); }
    if (t - g.last < 250) return;
    const float passed = (t - g.last) / 1000.f, dt = std::min(passed, .5f), jump = 150 + 100 * std::min(passed, 5.f); g.last = t;  // a pause does not count
    int jumps = 0;
    for (int i = 0; i < n; ++i) {
        Runner& c = g.c[i]; const float p = progress(r[i]);
        c.here = r[i].route && r[i].id != NOBODY && std::isfinite(p);
        if (!c.here) continue;
        const float d = p - c.at; c.at = p;
        if (std::fabs(d) > jump) {  // the counter goes back to the start line after a lap and sometimes is a whole lap wrong for a moment: no car moved that far
            if (d < 0 && p > -400 && std::fabs(c.shift - c.laps) < 150) c.laps -= d;
            c.shift -= d; ++jumps; continue;
        }
        if (passed < 1) { c.speed += (d / dt - c.speed) * dt / 1.5f; c.pace += (d / dt - c.pace) * dt / 10; }
    }
    if (jumps * 10 > n * 9) { forgetRunners("everybody is back at the start line"); return; }  // the next frame starts from zero
    int order[MAX_CARS], rivals = 0;
    const auto at = [&](int i) { return g.c[i].at + g.c[i].shift; };
    const auto sure = [&](int i) { return std::fabs(g.c[i].shift - g.c[i].laps) < 150; };
    for (int i = 0; i < n; ++i) if (i != me && g.c[i].here) order[rivals++] = i;
    std::sort(order, order + rivals, [&](int a, int b) { return at(a) > at(b); });
    if (g.marked == NOBODY) {
        if (rivals < 3) { g.alone = 0; return; }
        const int first = order[0]; const float lead = at(first) - at(order[1]);
        if (first != g.best) { g.best = first; g.alone = 0; }
        g.alone = lead > ALONE && lead < NONSENSE && sure(first) ? g.alone + dt : 0;
        if (g.alone < WAIT) return;
        g.held = first; g.marked = g.c[first].id; g.floor = g.c[first].pace * FLOOR; g.limit = OPEN; g.most = g.slowed = 0;
        core::log("rival %d runs away, %.0f m ahead of the next rival: slowed down when it is far ahead, until the race is over", first, lead);
    }
    int* const own = std::find(order, order + rivals, g.held);
    if (own == order + rivals || rivals < 2) { g.limit = OPEN; return; }  // not in the race at this moment
    g.place = int(own - order) + 1; g.rivals = rivals;
    std::rotate(own, own + 1, order + rivals);  // the others, from the first to the last
    const float lead = at(g.held) - at(order[0]);
    if (lead >= NONSENSE || !sure(g.held)) { g.limit = OPEN; return; }  // the counter is wrong at this moment
    float pace[GROUP]; const int k = std::min(rivals - 1, GROUP);
    for (int i = 0; i < k; ++i) pace[i] = g.c[order[i]].pace;
    std::sort(pace, pace + k);  // the middle one: a rival that crashes does not count
    const float wanted = limitAt(lead, pace[k / 2]);
    g.limit = wanted < g.limit ? std::max(wanted, std::min(g.limit, g.c[g.held].speed + ROOM) - BRAKE * dt) : std::min(wanted, g.limit + RISE * dt);
    g.most = std::max(g.most, lead); if (g.limit < OPEN) g.slowed += dt;
}

// What the race log needs from the script side of a car. The game copies the car's settings from the script into its row, unused bytes included:
// with the race log on, a number goes in one of them, and so the row tells which car it is.
struct Known { uint8_t tag; float asked; uint32_t model; };
Known known(uint8_t tag);
void record(const Row* r, int n, int me) {
    const ULONGLONG t = GetTickCount64();
    if (t < g_recordNext || g_recordLines > 60000) return;
    g_recordNext = t + 1000;
    const float mine = progress(r[me]);
    if (!(mine > 0)) return;
    SYSTEMTIME h; GetLocalTime(&h);
    std::string s;
    for (int i = 0; i < n; ++i) {
        if (!r[i].route) continue;
        const float p = progress(r[i]); const Known k = known(r[i]._2d[0]); char b[384];
        snprintf(b, sizeof b, "%02d:%02d:%02d;%d;%s;%.1f;%.1f;%.1f;%.1f;%.1f;%.1f;%.3f;%.3f;%d;%.3f;%.3f;%d;%d;%d;%.1f;%.1f;%08X\r\n", h.wHour, h.wMinute, h.wSecond, i, i == me ? "player" : "ai", p, p - mine,
                 r[i].limit1, r[i].limit2, r[i].gain, r[i].loss, r[i].fixedPower, r[i].power, r[i].bonusOn, r[i].bonus, r[i].special, g_extra.load(), g_wait.load(),
                 physics(r, i), i == g_run.held && g_run.limit < OPEN ? g_run.limit : 0.f, k.asked, k.model);
        s += b; ++g_recordLines;
    }
    std::lock_guard<std::mutex> lock(g_recordMx);
    if (g_recorded.size() < 200000) g_recorded += s;
}
int change(Saved* s) {
    int n, me; Row* r = table(n, me);
    if (!r) { if (g_run.n && GetTickCount64() - g_run.last > 5000) forgetRunners("race over"); return 0; }  // it can be gone for a moment
    watchLeader(r, n, me);
    if (g_record) record(r, n, me);
    const float extra = g_extra / 100.f, wait = g_wait / 100.f;
    for (int i = 0; i < n; ++i) s[i] = {r[i].holdFrom, r[i].limit1, r[i].limit2, r[i].gain, r[i].loss, r[i].fixedPower, r[i].power, r[i].bonus, r[i].special, r[i].bonusOn, r[i].hold};
    for (int i = 0; i < n; ++i) {
        if (i == me) continue;
        r[i].limit1 = 100 + (s[i].limit1 - 100) * wait; r[i].limit2 = 100 + (s[i].limit2 - 100) * wait;  // 100 m/s: the game's own "no limit"
        r[i].loss = s[i].loss * wait;
        r[i].gain = s[i].gain * extra; r[i].fixedPower = s[i].fixedPower * extra; r[i].power = s[i].power * extra;
        r[i].bonus = s[i].bonus * extra; r[i].special = s[i].special * extra;
        if (extra == 0) r[i].bonusOn = 0;
        if (i == g_run.held && g_run.limit < OPEN) { r[i].hold = 1; r[i].holdFrom = -1e6f; r[i].limit1 = r[i].limit2 = g_run.limit; }  // from any distance to you, ahead or behind, and always the same
    }
    return n;
}
void restore(const Saved* s, int n) {
    Row* r = reinterpret_cast<Row*>(core::g_base + game::kTable);
    for (int i = 0; i < n; ++i) {
        r[i].hold = s[i].hold; r[i].holdFrom = s[i].holdFrom; r[i].limit1 = s[i].limit1; r[i].limit2 = s[i].limit2; r[i].gain = s[i].gain; r[i].loss = s[i].loss; r[i].fixedPower = s[i].fixedPower;
        r[i].power = s[i].power; r[i].bonus = s[i].bonus; r[i].special = s[i].special; r[i].bonusOn = s[i].bonusOn;
    }
}
int changeSafely(Saved* s) { __try { return change(s); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; } }
void restoreSafely(const Saved* s, int n) { __try { restore(s, n); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
void elasticDetour() {
    Saved s[MAX_CARS];
    const int n = changeSafely(s);
    g_elasticOriginal();
    if (n) restoreSafely(s, n);
}

// ---- 2 and 3. the AI cars of the current race ----
struct Car {
    Entity h;
    bool checked = false;           // the tick made sure it exists and is not yours; nothing is done to a car before that
    bool capped = false;
    float cap = 0, release = 0;     // m/s; release: what the car goes back to
    float first[2] = {};            // first value a script gave it: top speed change, max speed
    uint8_t tag = 0; float asked = 0; uint32_t model = 0;  // for the race log: its number, the speed the script last asked for, its model
};
std::mutex g_mx;                    // cars, player car
std::vector<Car> g_cars;
Entity g_mine;

struct Context { uint64_t* args; uint64_t* result; int32_t count; };  // what the game hands to a native
using Native = void (*)(Context*);
enum Hook { PARAMS, WAYPOINT, SLIP, CHEAT, TOP, MAXSPEED, ENTITYMAX, HOOKS };
Native g_original[HOOKS] = {};

bool readCar(const Context* c, Entity& e, float& v, bool value) {
    __try {
        if (!c || c->count < 0 || !c->args) return false;   // a negative count only asks the native for its hash
        e.a = c->args[0]; e.b = c->args[1]; if (value) memcpy(&v, &c->args[2], 4);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void track(const Entity& e) {
    std::lock_guard<std::mutex> lock(g_mx);
    if (!e || e == g_mine || g_cars.size() >= MAX_CARS) return;
    for (const auto& c : g_cars) if (c.h == e) return;
    Car c; c.h = e; g_cars.push_back(c);
}
Known known(uint8_t tag) {
    std::lock_guard<std::mutex> lock(g_mx);
    if (tag) for (const auto& c : g_cars) if (c.tag == tag) return {tag, c.asked, c.model};
    return {};
}
uint8_t note(const Entity& e, float asked) {  // the car's number; asked < 0: nothing was asked
    static uint8_t last = 0;
    std::lock_guard<std::mutex> lock(g_mx);
    for (auto& c : g_cars) if (c.h == e) { if (!c.tag) c.tag = last = last == 255 ? 1 : last + 1; if (asked >= 0) c.asked = asked; return c.tag; }
    return 0;
}
bool swapTag(Context* c, uint8_t& tag) { __try { std::swap(reinterpret_cast<uint8_t*>(&c->args[2])[1], tag); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
template <int H> void watchDetour(Context* c) {
    Entity e; float v = 0; uint8_t tag = 0;
    if (!core::t_own && readCar(c, e, v, H == WAYPOINT)) { track(e); if (g_record) tag = note(e, H == WAYPOINT && std::isfinite(v) ? v : -1); }
    const bool tagged = H == PARAMS && tag && swapTag(c, tag);
    g_original[H](c);
    if (tagged) swapTag(c, tag);
}
void slipDetour(Context* c) {
    Entity e; float v = 0;
    if (!core::t_own && readCar(c, e, v, false)) { const bool on = (e.a & 0xFF) != 0; g_slipEnded = !on; g_slip = on; }
    g_original[SLIP](c);
}
float blend(float from, float to) { return from + (to - from) * (g_extra / 100.f); }
bool held(int h, const Entity& e, float v, float& out) {
    if (!std::isfinite(v)) return false;
    std::lock_guard<std::mutex> lock(g_mx);
    for (auto& c : g_cars) {
        if (!(c.h == e)) continue;
        if (!c.checked) return false;
        out = v;
        if (h == CHEAT) out = blend(1.f, v);
        else {
            float& first = c.first[h == TOP ? 0 : 1];
            if (v > 0) { if (first == 0) first = v; out = blend(first, v); }
            if (h != TOP) {
                if (v > 0) c.release = v;                                   // the game has its own idea of the limit: give that back at the end
                if (c.capped && (out <= 0 || out > c.cap)) out = c.cap;
            }
        }
        return out != v;
    }
    return false;
}
bool writeValue(Context* c, float v) { __try { memcpy(&c->args[2], &v, 4); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
template <int H> void holdDetour(Context* c) {
    Entity e; float v = 0, w = 0;
    const bool changed = !core::t_own && readCar(c, e, v, true) && held(H, e, v, w) && writeValue(c, w);
    g_original[H](c);
    if (changed) writeValue(c, v);
}

bool exists(const Entity& e) { return core::call(game::DOES_ENTITY_EXIST, {e.a, e.b}).a & 0xFF; }
void setMax(const Entity& e, float v) { core::call(game::SET_VEHICLE_MAX_SPEED, {e.a, e.b, core::bits(v)}); }
void releaseAll(const char* why, bool forget) {
    std::vector<Car> cars;
    { std::lock_guard<std::mutex> lock(g_mx); cars = g_cars; if (forget) { g_cars.clear(); g_mine = {}; } else for (auto& c : g_cars) c.capped = false; }
    int n = 0;
    for (const auto& c : cars) if (c.capped && exists(c.h)) { setMax(c.h, c.release); ++n; }
    if (n) core::log("%s: %d cars released", why, n);
}
bool racing() {
    static bool seen = false; static ULONGLONG gone = 0;
    const bool used = tableInUse(); const ULONGLONG t = GetTickCount64();
    if (used) { seen = true; gone = 0; }
    else {
        if (!g_slip) g_slipEnded = false;
        if (seen && !gone) gone = t;
        if (gone && t - gone > 5000) { seen = false; gone = 0; g_slip = false; }  // the race vanished (quit, reload) without its usual ending
    }
    return g_slip || (used && !g_slipEnded);
}
void updateCars() {
    static bool was = false; static ULONGLONG next = 0;
    const bool now = racing();
    if (was && !now) releaseAll("race over", true);
    if (was != now) { was = now; if (now) core::log("race started: cap %s, extra power %d%%, wait for you %d%%", g_cap ? "on" : "off", g_extra.load(), g_wait.load()); }
    if (!now) {
        static ULONGLONG idle = 0; const ULONGLONG t = GetTickCount64();  // cars seen just before a race are kept for a moment, others are forgotten
        std::lock_guard<std::mutex> lock(g_mx);
        if (g_cars.empty()) idle = t; else if (t - idle > 10000) { g_cars.clear(); idle = t; }
        return;
    }
    const ULONGLONG t = GetTickCount64();
    static int capWas = 1;
    if (!g_cap && capWas) releaseAll("speed cap switched off", false);
    capWas = g_cap;
    std::vector<Car> cars;
    { std::lock_guard<std::mutex> lock(g_mx); cars = g_cars; }
    const bool all = t >= next, fresh = std::any_of(cars.begin(), cars.end(), [](const Car& c) { return !c.checked || (g_cap && !c.capped); });
    if (!all && !fresh) return;
    if (all) next = t + 500;
    const Entity ped = core::call(game::PLAYER_PED_ID, {});
    if (!ped) return;
    const Entity mine = core::call(game::GET_VEHICLE_PED_IS_IN, {ped.a, ped.b, 0});
    if (mine) { std::lock_guard<std::mutex> lock(g_mx); g_mine = mine; }
    for (const auto& c : cars) {
        Car n = c;
        if (mine && c.h == mine) {  // your car, or an AI car you just took: hands off
            if (c.capped) setMax(c.h, c.release);
            std::lock_guard<std::mutex> lock(g_mx);
            g_cars.erase(std::remove_if(g_cars.begin(), g_cars.end(), [&](const Car& x) { return x.h == c.h; }), g_cars.end());
            continue;
        }
        if (all || !c.checked) {
            const bool there = exists(c.h);
            if (core::g_failed) return;
            if (!there) { std::lock_guard<std::mutex> lock(g_mx); g_cars.erase(std::remove_if(g_cars.begin(), g_cars.end(), [&](const Car& x) { return x.h == c.h; }), g_cars.end()); continue; }
        }
        if (!mine) continue;  // until your car is known, no car is touched
        n.checked = true;
        if (g_record && !c.model) n.model = uint32_t(core::call(game::GET_ENTITY_MODEL, {c.h.a, c.h.b}).a);
        if (g_cap && !c.capped) {
            const float est = core::toFloat(core::call(game::GET_VEHICLE_ESTIMATED_MAX_SPEED, {c.h.a, c.h.b}).a);
            if (!core::g_failed && est > 5 && est < 250) { n.cap = std::max(est * g_margin / 100.f, float(g_minCap)); if (n.release <= 0) n.release = std::max(est * 1.5f, n.cap); n.capped = true; setMax(c.h, n.cap); }
        }
        std::lock_guard<std::mutex> lock(g_mx);
        for (auto& x : g_cars) if (x.h == c.h) { x.checked = n.checked; x.capped = n.capped; x.cap = n.cap; x.model = n.model; if (x.release <= 0) x.release = n.release; }
    }
}

// ---- hooks ----
int hook(const game::Function& f, void* detour, void** original) {
    const auto* h = core::g_host;
    vise_hook_desc_v1 d{};
    d.size = sizeof d; d.target_rva = f.rva; d.detour = detour; d.original = original; d.expected = f.first; d.expected_len = sizeof f.first;
    vise_handle_t handle{};
    int s = VISE_ERR_UNAVAILABLE;
    for (int i = 0; i < 5 && s == VISE_ERR_UNAVAILABLE; ++i) s = h->register_hook(h->ctx, &d, &handle);
    if (s != VISE_OK) core::log("%s: not hooked (%s)", f.name, s == VISE_ERR_ALREADY_REGISTERED ? "another VISE plugin already uses it" : s == VISE_ERR_NOT_FOUND ? "its code is not the expected one, probably changed by another mod" : std::to_string(s).c_str());
    return s;
}
void install() {
    const auto* h = core::g_host;
    if (h->abi_minor < 6 || h->size < offsetof(vise_host_api_v1, unregister_hook) + sizeof(void*) || !h->register_hook || !core::capability("hooks")) {
        core::log("this VISE cannot hook functions (0.9.8 is the tested version): races are left alone"); g_elastic = g_speed = FAILED; return;
    }
    if (!core::findGame()) { g_elastic = g_speed = FAILED; return; }
    const int s = hook(game::kElastic, reinterpret_cast<void*>(elasticDetour), reinterpret_cast<void**>(&g_elasticOriginal));
    g_elastic = s == VISE_OK ? READY : s == VISE_ERR_ALREADY_REGISTERED || s == VISE_ERR_NOT_FOUND || s == VISE_ERR_NOT_SUPPORTED ? OTHER_MOD : FAILED;
    if (g_elastic != READY) core::log("extra power and waiting are left to the other mod; the sliders here have no effect on them");
    if (GetModuleHandleW(L"FairRaces.asi")) {
        core::log("Fair Races is loaded: the speed cap is left to it. Both do the same job, so one of them can be removed");
        g_speed = OTHER_MOD; return;
    }
    const struct { const game::Function& f; Native detour; int id; } list[] = {
        {game::kSlipstream, slipDetour, SLIP}, {game::kWaypointSpeed, watchDetour<WAYPOINT>, WAYPOINT}, {game::kRubberParams, watchDetour<PARAMS>, PARAMS},
        {game::kCheatPower, holdDetour<CHEAT>, CHEAT}, {game::kTopSpeed, holdDetour<TOP>, TOP}, {game::kMaxSpeed, holdDetour<MAXSPEED>, MAXSPEED}, {game::kEntityMaxSpeed, holdDetour<ENTITYMAX>, ENTITYMAX}};
    int ok = 0; bool cars = false;
    for (const auto& x : list) if (hook(x.f, reinterpret_cast<void*>(x.detour), reinterpret_cast<void**>(&g_original[x.id])) == VISE_OK) { ++ok; cars |= x.id == WAYPOINT || x.id == PARAMS; }
    g_speed = cars ? READY : OTHER_MOD;
    core::log("ready: elastic %s, %d of %d speed functions", g_elastic == READY ? "yes" : "no", ok, int(std::size(list)));
}
void writeRecord() {
    std::string s;
    { std::lock_guard<std::mutex> lock(g_recordMx); s.swap(g_recorded); }
    if (s.empty()) return;
    const std::wstring p = core::g_folder + L"NoRubberbanding-races.csv";
    static bool first = true;
    if (first) s.insert(0, "time;car;who;progress_m;gap_to_player_m;limit1;limit2;gain;loss;fixed_power;power;bonus_on;bonus;special;extra_pct;wait_pct;physics;held_at;script_speed;model\r\n");
    core::write(p, std::move(s), first); first = false;
}
void start() {
    g_cap = core::readInt(L"race", L"speed_cap", 1, 0, 1); g_extra = core::readInt(L"race", L"extra_power", 0, 0, 100); g_wait = core::readInt(L"race", L"wait_for_you", 10, 0, 100);
    g_lone = core::readInt(L"race", L"lone_leader", 1, 0, 1);
    ALONE = float(core::readInt(L"race", L"lone_distance", 150, 30, 1000)); WAIT = float(core::readInt(L"race", L"lone_seconds", 10, 1, 60));
    g_minCap = core::readInt(L"race", L"min_cap", 40, 10, 150); g_margin = core::readInt(L"race", L"cap_margin", 100, 50, 200);
    g_record = core::readInt(L"log", L"race_log", 0, 0, 1) != 0;
}
void tick() {
    if (g_speed == READY) updateCars();
    if (g_record) writeRecord();
}
void stop() { if (g_speed == READY) releaseAll("plugin unloaded", true); }
}  // namespace race
