// The race itself. Three things, all of them only for AI cars and only while a race is running:
//  1. Elastic: every frame the game compares each AI car with you. The ones behind get extra engine power and the ones ahead are slowed
//     down, on top of fixed engine and grip bonuses. The numbers live in one table row per car. They are scaled just before the game's
//     own function runs and put back right after it, so nothing in the game stays changed.
//  2. Speed cap: each AI car is held at its own estimated top speed.
//  3. Script boosts: when a race script changes the power or top speed of an AI car, the change is scaled the same way as (1).
// 2 and 3 follow the behaviour documented by Fair Races (MIT, Glenn McClelland). This is an independent implementation.
#pragma once
#include "core.h"
namespace race {
using core::Entity;
// ---- settings ----
std::atomic<int> g_extra{0}, g_wait{10};  // % of what the game does: 0 = none, 100 = original game
std::atomic<int> g_cap{1};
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
struct Saved { float limit1, limit2, gain, loss, fixedPower, power, bonus, special; uint8_t bonusOn; };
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
float progress(const Row& r) { return r.id != 0x1FFFF && r.route ? *reinterpret_cast<const float*>(r.route + 0x160) : -100.f; }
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
        const float p = progress(r[i]); char b[320];
        snprintf(b, sizeof b, "%02d:%02d:%02d;%d;%s;%.1f;%.1f;%.1f;%.1f;%.1f;%.1f;%.3f;%.3f;%d;%.3f;%.3f;%d;%d\r\n", h.wHour, h.wMinute, h.wSecond, i, i == me ? "player" : "ai", p, p - mine,
                 r[i].limit1, r[i].limit2, r[i].gain, r[i].loss, r[i].fixedPower, r[i].power, r[i].bonusOn, r[i].bonus, r[i].special, g_extra.load(), g_wait.load());
        s += b; ++g_recordLines;
    }
    std::lock_guard<std::mutex> lock(g_recordMx);
    if (g_recorded.size() < 200000) g_recorded += s;
}
int change(Saved* s) {
    int n, me; Row* r = table(n, me);
    if (!r) return 0;
    if (g_record) record(r, n, me);
    const float extra = g_extra / 100.f, wait = g_wait / 100.f;
    for (int i = 0; i < n; ++i) s[i] = {r[i].limit1, r[i].limit2, r[i].gain, r[i].loss, r[i].fixedPower, r[i].power, r[i].bonus, r[i].special, r[i].bonusOn};
    for (int i = 0; i < n; ++i) {
        if (i == me) continue;
        r[i].limit1 = 100 + (s[i].limit1 - 100) * wait; r[i].limit2 = 100 + (s[i].limit2 - 100) * wait;  // 100 m/s: the game's own "no limit"
        r[i].loss = s[i].loss * wait;
        r[i].gain = s[i].gain * extra; r[i].fixedPower = s[i].fixedPower * extra; r[i].power = s[i].power * extra;
        r[i].bonus = s[i].bonus * extra; r[i].special = s[i].special * extra;
        if (extra == 0) r[i].bonusOn = 0;
    }
    return n;
}
void restore(const Saved* s, int n) {
    Row* r = reinterpret_cast<Row*>(core::g_base + game::kTable);
    for (int i = 0; i < n; ++i) {
        r[i].limit1 = s[i].limit1; r[i].limit2 = s[i].limit2; r[i].gain = s[i].gain; r[i].loss = s[i].loss; r[i].fixedPower = s[i].fixedPower;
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
};
std::mutex g_mx;                    // cars, player car
std::vector<Car> g_cars;
Entity g_mine;
std::atomic<bool> g_slip{false}, g_slipEnded{false};  // race scripts switch slipstreaming on at the start and off at the end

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
template <int H> void watchDetour(Context* c) {
    Entity e; float v = 0;
    if (!core::t_own && readCar(c, e, v, false)) track(e);
    g_original[H](c);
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
        if (g_cap && !c.capped) {
            const float est = core::toFloat(core::call(game::GET_VEHICLE_ESTIMATED_MAX_SPEED, {c.h.a, c.h.b}).a);
            if (!core::g_failed && est > 5 && est < 250) { n.cap = std::max(est * g_margin / 100.f, float(g_minCap)); if (n.release <= 0) n.release = std::max(est * 1.5f, n.cap); n.capped = true; setMax(c.h, n.cap); }
        }
        std::lock_guard<std::mutex> lock(g_mx);
        for (auto& x : g_cars) if (x.h == c.h) { x.checked = n.checked; x.capped = n.capped; x.cap = n.cap; if (x.release <= 0) x.release = n.release; }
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
    if (first) s.insert(0, "time;car;who;progress_m;gap_to_player_m;limit1;limit2;gain;loss;fixed_power;power;bonus_on;bonus;special;extra_pct;wait_pct\r\n");
    core::write(p, std::move(s), first); first = false;
}
void start() {
    g_cap = core::readInt(L"race", L"speed_cap", 1, 0, 1); g_extra = core::readInt(L"race", L"extra_power", 0, 0, 100); g_wait = core::readInt(L"race", L"wait_for_you", 10, 0, 100);
    g_minCap = core::readInt(L"race", L"min_cap", 40, 10, 150); g_margin = core::readInt(L"race", L"cap_margin", 100, 50, 200);
    g_record = core::readInt(L"log", L"race_log", 0, 0, 1) != 0;
}
void tick() {
    if (g_speed == READY) updateCars();
    if (g_record) writeRecord();
}
void stop() { if (g_speed == READY) releaseAll("plugin unloaded", true); }
}  // namespace race
