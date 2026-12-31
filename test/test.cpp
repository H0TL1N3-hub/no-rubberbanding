// Loads the real plugin with a fake VISE host and a fake game, and checks what it does to a race. No game needed.
#define NOMINMAX
#include <algorithm>
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "vise.h"
#include "game_addresses.h"

static int g_ok = 0, g_bad = 0;
static void ok(const std::string& name, bool good) { printf("%s  %s\n", good ? "PASS" : "FAIL", name.c_str()); good ? ++g_ok : ++g_bad; }
static bool near_(float a, float b) { return std::fabs(a - b) < .01f; }

// ---- fake game ----
struct Context { uint64_t* args; uint64_t* result; int32_t count; };
struct Row { uint8_t _0[0x18]; uint32_t id, _1c; uint8_t* route; uint8_t _28[4]; uint8_t help, _2d[3]; float helpFrom, helpTo, fixedPower, power; uint8_t hold, _41[3]; float holdFrom, limit1, holdTo, limit2;
    uint8_t force, _55[3]; float centre, farBehind, gain, farAhead, loss; uint8_t bonusOn, _6d[3]; float bonus, special; uint8_t _78[0x10]; };
static_assert(sizeof(Row) == 0x88, "row");
static uint8_t* g_game; static uint32_t g_stamp = game::kTimestamp; static Row g_seen[70]; static int g_elasticRuns = 0;
static Row* rows() { return reinterpret_cast<Row*>(g_game + game::kTable); }
static int& count() { return *reinterpret_cast<int*>(g_game + game::kCount); }
static int& me() { return *reinterpret_cast<int*>(g_game + game::kPlayerRow); }
static void elastic() { ++g_elasticRuns; memcpy(g_seen, rows(), sizeof g_seen); }
static std::map<uint64_t, float> g_max, g_cheat, g_top; static std::map<uint64_t, bool> g_gone; static std::map<uint64_t, float> g_est; static int g_maxCalls = 0, g_other = 0;
static float f2(uint64_t v) { float f; memcpy(&f, &v, 4); return f; }
static uint64_t fb(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
template <int N> static void native(Context* c) {
    if (!c || c->count < 0) return;
    if (N == 0) { g_max[c->args[1]] = f2(c->args[2]); ++g_maxCalls; } else if (N == 1) g_cheat[c->args[1]] = f2(c->args[2]); else if (N == 2) g_top[c->args[1]] = f2(c->args[2]); else ++g_other;
}
static uint8_t g_route[16][0x200];
static void params(Context* c) { if (c && c->count >= 0 && c->args[1] >= 101 && c->args[1] < 105) memcpy(&rows()[c->args[1] - 101].help, &c->args[2], 4); }  // cars 101 to 104 have rows 0 to 3
static ULONGLONG g_skip = 0, g_stopped = 0; static ULONGLONG WINAPI clock_() { return (g_stopped ? g_stopped : GetTickCount64()) + g_skip; }  // the plugin's clock, which the tests can move on
struct Fake { const game::Function* f; void* real; void* detour; };
static Fake g_fake[] = {{&game::kElastic, (void*)elastic, 0}, {&game::kMaxSpeed, (void*)native<0>, 0}, {&game::kCheatPower, (void*)native<1>, 0}, {&game::kTopSpeed, (void*)native<2>, 0},
    {&game::kEntityMaxSpeed, (void*)native<0>, 0}, {&game::kSlipstream, (void*)native<3>, 0}, {&game::kWaypointSpeed, (void*)native<3>, 0}, {&game::kRubberParams, (void*)params, 0}};
static void run(const game::Function& f, uint64_t a, uint64_t b = 0, float v = 0, int n = 3) {  // a race script calls a native
    uint64_t args[16] = {a, b, fb(v)}, res[4] = {}; Context c{args, res, n};
    for (auto& x : g_fake) if (x.f == &f) reinterpret_cast<void (*)(Context*)>(x.detour ? x.detour : x.real)(&c);
    if (f2(args[2]) != v) ok("the script's own arguments come back unchanged", false);
}
static void runElastic() { reinterpret_cast<void (*)()>(g_fake[0].detour ? g_fake[0].detour : g_fake[0].real)(); }

// ---- fake VISE ----
static const uint64_t H = 0xAA55; static uint64_t g_myCar = 100; static uint32_t g_language = 0, g_clock = 1; static bool g_natives = true, g_hooks = true, g_menuOpen = false; static int g_refuse = 0, g_pageActive = 0, g_returned = 0;
static uint32_t g_unknown = 0;
static vise_tick_fn g_tick; static void* g_tickUser; static vise_hud_fn g_hud; static vise_pause_entry_desc_v1 g_entry; static std::string g_label; static bool g_hasEntry = false;
static bool is(vise_str_view_t s, const char* t) { return std::string(s.data, s.len) == t; }
static void VISE_CALL hostLog(void*, vise_log_level_t, vise_str_view_t) {}
static vise_status_t VISE_CALL regTick(void*, vise_tick_fn f, void* u, vise_handle_t*) { g_tick = f; g_tickUser = u; return VISE_OK; }
static vise_status_t VISE_CALL unTick(void*, vise_handle_t) { g_tick = nullptr; return VISE_OK; }
static vise_status_t VISE_CALL query(void*, vise_str_view_t n, int32_t* o) { *o = is(n, "natives") ? g_natives : is(n, "hooks") ? g_hooks : is(n, "pause_menu"); return VISE_OK; }
static vise_status_t VISE_CALL invoke(void*, uint64_t h, vise_native_ctx_v1* c) {
    switch (h) {
    case game::PLAYER_PED_ID: c->returns[0] = H; c->returns[1] = 1; break;
    case game::GET_VEHICLE_PED_IS_IN: if (g_myCar) { c->returns[0] = H; c->returns[1] = g_myCar; } break;
    case game::DOES_ENTITY_EXIST: c->returns[0] = !g_gone[c->args[1]]; break;
    case game::GET_VEHICLE_ESTIMATED_MAX_SPEED: c->returns[0] = fb(g_est.count(c->args[1]) ? g_est[c->args[1]] : 60.f); break;
    case game::SET_VEHICLE_MAX_SPEED: { Context x{c->args, c->returns, int32_t(c->arg_count)}; if (c->arg_count != 3) ok("three arguments", false); for (auto& k : g_fake) if (k.f == &game::kMaxSpeed) reinterpret_cast<void (*)(Context*)>(k.detour ? k.detour : k.real)(&x); break; }
    case game::GET_ENTITY_MODEL: c->returns[0] = 0xABC00000 + c->args[1]; break;
    case 0x6F9A64F38E2B40A7: case 0x20D007B80AB8D37F: case 0xAD6886E212DF34E0: case 0x7030AF245D52AA90: case 0x7D0DA88AD501AD08: break;  // loading, faded out, switching, phone: no
    case game::GET_CURRENT_LANGUAGE: c->returns[0] = g_language; break;
    case game::GET_GAME_TIMER: c->returns[0] = g_clock; break;
    default: ++g_unknown; return VISE_ERR_NOT_FOUND;
    }
    return VISE_OK;
}
static vise_status_t VISE_CALL image(void*, vise_target_image_info_v1* i) { i->coff_timestamp = g_stamp; i->base_address = uint64_t(g_game); return VISE_OK; }
static vise_status_t VISE_CALL menuOpen(void*, int32_t* o) { *o = g_menuOpen; return VISE_OK; }
static vise_status_t VISE_CALL regHud(void*, vise_hud_fn f, void*, vise_handle_t*) { g_hud = f; return VISE_OK; }
static vise_status_t VISE_CALL unHud(void*, vise_handle_t) { g_hud = nullptr; return VISE_OK; }
static vise_status_t VISE_CALL regEntry(void*, const vise_pause_entry_desc_v1* d, vise_handle_t*) { g_entry = *d; g_label.assign(d->label.data, d->label.len); g_hasEntry = true; return VISE_OK; }
static vise_status_t VISE_CALL unEntry(void*, vise_handle_t) { g_hasEntry = false; return VISE_OK; }
static vise_status_t VISE_CALL setActive(void*, vise_handle_t, int32_t a) { g_pageActive = a; return VISE_OK; }
static vise_status_t VISE_CALL goBack(void*, vise_handle_t) { g_pageActive = 0; ++g_returned; return VISE_OK; }
static vise_status_t VISE_CALL regHook(void*, const vise_hook_desc_v1* d, vise_handle_t*) {
    if (d->size != sizeof *d || d->flags || d->reserved || d->expected_len != 32) return VISE_ERR_INVALID_ARG;
    if (memcmp(g_game + d->target_rva, d->expected, d->expected_len)) return VISE_ERR_NOT_FOUND;
    for (auto& x : g_fake) if (x.f->rva == d->target_rva) { if (x.f == &game::kElastic && g_refuse) return vise_status_t(g_refuse); if (x.detour) return VISE_ERR_ALREADY_REGISTERED; *d->original = x.real; x.detour = d->detour; return VISE_OK; }
    return VISE_ERR_INVALID_ARG;
}
static vise_status_t VISE_CALL unHook(void*, vise_handle_t) { return VISE_OK; }
static vise_host_api_v1 g_host;

// ---- fake screen ----
struct Img { int w, h; std::vector<uint8_t> px; }; static std::map<uint32_t, Img> g_img; static uint32_t g_next = 1; static int g_vw = 3440, g_vh = 1440, g_mostImages = 0; static bool g_noImages = false; static std::vector<uint8_t> g_screen; static bool g_paint = false;
static uint32_t VISE_CALL mk(void*, uint32_t w, uint32_t h) { if (g_noImages) return 0; if (w > 1024 || h > 1024) { ok("images up to 1024 pixels", false); return 0; } g_img[g_next] = {int(w), int(h), std::vector<uint8_t>(size_t(w) * h * 4)}; g_mostImages = std::max(g_mostImages, int(g_img.size())); return g_next++; }
static int32_t VISE_CALL up(void*, uint32_t id, const uint8_t* p, size_t n, uint32_t stride) { auto& i = g_img[id]; if (n < size_t(stride) * (i.h - 1) + i.w * 4) { ok("image data complete", false); return 0; } for (int y = 0; y < i.h; ++y) memcpy(&i.px[size_t(y) * i.w * 4], p + size_t(y) * stride, size_t(i.w) * 4); return 1; }
static int32_t VISE_CALL dr(void*, uint32_t id, float x, float y, float w, float h, float, float, float, float) {
    if (!g_img.count(id)) return 0;
    if (g_paint) { auto& i = g_img[id]; for (int yy = std::max(0, int(y)); yy < std::min(float(g_vh), y + h); ++yy) for (int xx = std::max(0, int(x)); xx < std::min(float(g_vw), x + w); ++xx) {
        const float fx = std::clamp((xx + .5f - x) * i.w / w - .5f, 0.f, i.w - 1.f), fy = std::clamp((yy + .5f - y) * i.h / h - .5f, 0.f, i.h - 1.f); const int sx = int(fx), sy = int(fy), dx = sx + 1 < i.w, dy = sy + 1 < i.h; const float u = fx - sx, v = fy - sy;  // smooth, as on the graphics card
        const uint8_t *a = &i.px[(size_t(sy) * i.w + sx) * 4], *b = a + dx * 4, *c = a + size_t(dy) * i.w * 4, *e = c + dx * 4; float s[4]; for (int k = 0; k < 4; ++k) s[k] = (a[k] * (1 - u) + b[k] * u) * (1 - v) + (c[k] * (1 - u) + e[k] * u) * v;
        uint8_t* q = &g_screen[(size_t(yy) * g_vw + xx) * 4]; for (int k = 0; k < 3; ++k) q[2 - k] = uint8_t((s[k] * s[3] + q[2 - k] * (255 - s[3])) / 255 + .5f); } }
    return 1;
}
static void VISE_CALL rm_(void*, uint32_t id) { g_img.erase(id); }
static vise_draw_api_v1 g_draw;
static void draw() { g_draw.viewport_width = float(g_vw); g_draw.viewport_height = float(g_vh); if (g_hud) g_hud(nullptr, &g_draw); }
static void savePicture(const std::string& name) {  // a BMP of the whole screen, to look at
    g_screen.assign(size_t(g_vw) * g_vh * 4, 0); g_paint = true; draw(); g_paint = false;
    BITMAPFILEHEADER f{0x4D42, DWORD(54 + g_screen.size()), 0, 0, 54}; BITMAPINFOHEADER b{40, g_vw, -g_vh, 1, 32, BI_RGB}; if (FILE* o = fopen(name.c_str(), "wb")) { fwrite(&f, 14, 1, o); fwrite(&b, 40, 1, o); fwrite(g_screen.data(), 1, g_screen.size(), o); fclose(o); }
}

// ---- helpers ----
static std::wstring g_dir; static HMODULE g_dll; static void (*g_press)(WORD); static int (*g_maskNow)();
static std::string file(const wchar_t* n) { if (!wcsstr(n, L".ini")) Sleep(80); std::string s; if (FILE* f = _wfopen((g_dir + n).c_str(), L"rb")) { char b[4096]; size_t k; while ((k = fread(b, 1, 4096, f)) > 0) s.append(b, k); fclose(f); } return s; }
static void ini(const char* t) { if (FILE* f = _wfopen((g_dir + L"NoRubberbanding.ini").c_str(), L"wb")) { fputs(t, f); fclose(f); } }
static void ticks(int n = 1, double dt = .016) { while (n--) if (g_tick) g_tick(g_tickUser, dt); }
static void unload() { if (g_dll) { auto f = (vise_plugin_shutdown_fn)GetProcAddress(g_dll, "vise_plugin_shutdown"); for (auto& x : g_fake) x.detour = nullptr; f(&g_host); FreeLibrary(g_dll); g_dll = nullptr; } g_tick = nullptr; g_hud = nullptr; g_img.clear(); }
static void patch() {  // inside the plugin: our window is in front and no key is down
    auto* b = (uint8_t*)g_dll; auto* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew); auto* d = (IMAGE_IMPORT_DESCRIPTOR*)(b + nt->OptionalHeader.DataDirectory[1].VirtualAddress); int done = 0;
    for (; d->Name; ++d) { auto* o = (IMAGE_THUNK_DATA*)(b + d->OriginalFirstThunk); auto* f = (IMAGE_THUNK_DATA*)(b + d->FirstThunk);
        for (; o->u1.AddressOfData; ++o, ++f) { if (o->u1.Ordinal >> 63) continue; const char* n = ((IMAGE_IMPORT_BY_NAME*)(b + o->u1.AddressOfData))->Name; void* r = nullptr;
            if (!strcmp(n, "GetWindowThreadProcessId")) r = (void*)+[](HWND, DWORD* q) -> DWORD { *q = GetCurrentProcessId(); return 1; };
            if (!strcmp(n, "GetAsyncKeyState")) r = (void*)+[](int) -> SHORT { return 0; };
            if (!strcmp(n, "GetUserDefaultUILanguage")) ok("the language of Windows is never asked for", false);
            if (!strcmp(n, "GetTickCount64")) r = (void*)clock_;
            if (r) { DWORD v; VirtualProtect(f, 8, PAGE_READWRITE, &v); f->u1.Function = (ULONGLONG)r; VirtualProtect(f, 8, v, &v); ++done; } } }
    if (done != 3) ok("the plugin's questions to Windows are replaced", false); }
static bool load() {
    unload(); g_label.clear(); g_max.clear(); g_cheat.clear(); g_top.clear(); g_gone.clear(); g_myCar = 100; count() = 0; me() = -1;
    g_dll = LoadLibraryW((g_dir + L"NoRubberbanding.asi").c_str()); if (!g_dll) return false; patch();
    vise_plugin_info_v1 i{}; const bool r = ((vise_plugin_entry_fn)GetProcAddress(g_dll, "vise_plugin_init"))(&g_host, &i) == VISE_OK && std::string(i.author.data, i.author.len) == "Hotline"; ticks(2); return r;
}
static void tap(WORD b) { g_press(b); draw(); g_press(0); draw(); }
static void fillTable() {
    memset(rows(), 0, 4 * sizeof(Row));
    const float where[3] = {900, 1000, 1200};
    for (int i = 0; i < 3; ++i) { Row& r = rows()[i]; r.id = 7 + i; r.route = g_route[i]; memcpy(g_route[i] + 0x160, &where[i], 4); r.hold = r.force = r.bonusOn = 1; r.limit1 = 50; r.limit2 = 25; r.gain = 50; r.loss = -50; r.fixedPower = .3f; r.power = .4f; r.bonus = .5f; r.special = .2f; }
    count() = 3; me() = 1;
}
static void startRace() { run(game::kSlipstream, 1, 0, 0, 1); for (uint64_t c : {100, 101, 102, 103}) run(game::kWaypointSpeed, H, c, 60); }

// A whole race, a quarter of a second at a time. The cars drive as the test says, except that a car held by the plugin obeys its limit.
struct Track {
    int n = 0, me = 0; float at[16]{}, speed[16]{}, limit = 0, lowest = 999, lead = 0, most = 0; int held = -1, holds = 0, seconds = 0; float heldFor = 0; bool others = false;
    void start(int cars, int player, float first = 100) {
        n = cars; me = player; memset(rows(), 0, 16 * sizeof(Row));
        for (int i = 0; i < n; ++i) { Row& r = rows()[i]; r.id = 50 + i; r.route = g_route[i]; r.force = 1; r.loss = -30; at[i] = first - 5 * i; speed[i] = 40; }
        put(); count() = n; ::me() = me;
    }
    void put() { for (int i = 0; i < n; ++i) memcpy(g_route[i] + 0x160, &at[i], 4); }
    void look() {  // one frame of the game
        put(); std::vector<uint8_t> was((uint8_t*)rows(), (uint8_t*)(rows() + n)); g_skip += 250; runElastic(); if (memcmp(was.data(), rows(), was.size())) others = true;
        int now = -1; for (int i = 0; i < n; ++i) { if (g_seen[i].hold) { if (now >= 0 || i == me) others = true; now = i; limit = g_seen[i].limit1; if (g_seen[i].holdFrom > -1e5f || g_seen[i].limit2 != limit) others = true; } if (i != me && !near_(g_seen[i].loss, -3)) others = true; }
        if (now >= 0 && now != held) ++holds; held = now; if (now >= 0) { heldFor += .25f; lowest = std::min(lowest, limit); }
    }
    void step() { look(); for (int i = 0; i < n; ++i) at[i] += (i == held ? std::min(speed[i], limit) : speed[i]) * .25f; }
    void drive(float s) { for (int k = 0; k < s * 4; ++k) step(); }
};
struct Recorded { std::string name; int n, me; std::vector<std::vector<float>> p; };  // four positions of every car per second
static std::vector<Recorded> recorded() {  // test/races.txt: one line per second, as the race log wrote it
    std::vector<Recorded> all; FILE* f = fopen("test/races.txt", "rb"); if (!f) return all; char name[32]; int n, m, lines;
    while (fscanf(f, " race %31s %d %d %d", name, &n, &m, &lines) == 4) {
        Recorded R{name, n, m}; std::vector<float> a(n + 1), b(n + 1), v(n + 1);
        for (int l = 0; l < lines; ++l, a = b) { for (float& x : b) if (fscanf(f, "%f", &x) != 1) return {}; if (!l) continue;
            const float dt = b[0] - a[0]; for (int i = 1; i <= n; ++i) if (b[i] > a[i] && b[i] - a[i] < 150 * dt) v[i] = (b[i] - a[i]) / dt;
            for (int k = 0; k < dt * 4; ++k) { std::vector<float> q(n); for (int i = 1; i <= n; ++i) q[i - 1] = a[i] + (std::fabs(b[i] - a[i]) < 150 * dt ? (b[i] - a[i]) / dt : v[i]) * k * .25f; R.p.push_back(q); } }
        all.push_back(R); }
    fclose(f); return all;
}
static float replay(const Recorded& R, Track& T, bool obey, float* close = nullptr) {  // the held car drives its recorded race more slowly; the others are as recorded. Gives the first rival's final lead over the next rival
    T = {}; T.start(R.n, R.me); const int N = int(R.p.size()); std::vector<float> when(R.n), shift(R.n); std::vector<std::vector<float>> whole = R.p;
    for (int k = 1; k < N; ++k) for (int i = 0; i < R.n; ++i) { const float d = R.p[k][i] - R.p[k - 1][i]; if (std::fabs(d) > 150) shift[i] -= d; whole[k][i] = R.p[k][i] + shift[i]; }
    float lead = 0;
    for (int k = 0; k < N; ++k) {
        std::vector<float> f(R.n);
        for (int i = 0; i < R.n; ++i) { const int a = std::min(N - 1, int(when[i])), b = std::min(N - 1, a + 1); const float u = R.p[a][i], v = R.p[b][i], w = when[i] - int(when[i]); T.at[i] = std::fabs(v - u) > 150 ? u : u + (v - u) * w; f[i] = whole[a][i] + (whole[b][i] - whole[a][i]) * w; }
        T.look(); f.erase(f.begin() + R.me); std::sort(f.begin(), f.end()); lead = f[R.n - 2] - f[R.n - 3]; T.most = std::max(T.most, lead); if (close && T.heldFor > 60) *close = std::max(*close, lead);
        for (int i = 0; i < R.n; ++i) { const int a = std::min(N - 2, int(when[i])); const float v = (whole[a + 1][i] - whole[a][i]) * 4; when[i] += obey && i == T.held && v > T.limit ? T.limit / v : 1; }
    }
    return lead;
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    SetProcessDPIAware();
    wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); *wcsrchr(p, L'\\') = 0; g_dir = std::wstring(p) + L"\\plugins\\";
    const HMODULE pad = LoadLibraryW((std::wstring(p) + L"\\xinput1_4.dll").c_str()); g_press = (void (*)(WORD))GetProcAddress(pad, "press"); g_maskNow = (int (*)())GetProcAddress(pad, "maskNow");
    g_game = (uint8_t*)VirtualAlloc(nullptr, 0x0A4C0000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    for (auto& x : g_fake) memcpy(g_game + x.f->rva, x.f->first, 32);
    g_host.size = sizeof g_host; g_host.abi_major = VISE_ABI_MAJOR; g_host.abi_minor = VISE_ABI_MINOR; g_host.log = hostLog; g_host.register_tick = regTick; g_host.unregister_tick = unTick; g_host.query_capability = query; g_host.invoke_native = invoke;
    g_host.is_menu_open = menuOpen; g_host.target_image = image; g_host.register_hud = regHud; g_host.unregister_hud = unHud; g_host.register_pause_entry = regEntry; g_host.unregister_pause_entry = unEntry; g_host.set_pause_page_active = setActive;
    g_host.return_to_pause_entry = goBack; g_host.register_hook = regHook; g_host.unregister_hook = unHook;
    g_draw.size = sizeof g_draw; g_draw.create_canvas = mk; g_draw.update_canvas = up; g_draw.draw_canvas = dr; g_draw.destroy_canvas = rm_;
    g_est = {{100, 70.f}, {101, 65.f}, {102, 30.f}, {103, 80.f}};
    { char own[300]; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); snprintf(own, 300, "window in front: %s", pid == GetCurrentProcessId() ? "ours" : "another"); puts(own); }

    puts("\n-- defaults, elastic");
    ini(""); ok("loads and says who made it", load()); int hooked = 0; for (auto& x : g_fake) hooked += x.detour != nullptr; ok("all 8 functions hooked", hooked == 8);
    runElastic(); ok("no race: the game's function still runs", g_elasticRuns == 1);
    fillTable(); Row copy[3]; memcpy(copy, rows(), sizeof copy); runElastic();
    ok("defaults: no extra power", !g_seen[0].gain && !g_seen[2].fixedPower && !g_seen[2].power && !g_seen[2].bonus && !g_seen[2].special && !g_seen[2].bonusOn);
    ok("defaults: 10% of the waiting", near_(g_seen[2].limit1, 95) && near_(g_seen[2].limit2, 92.5f) && near_(g_seen[2].loss, -5));
    ok("your own row is not touched", !memcmp(&g_seen[1], &copy[1], sizeof(Row))); ok("the game's table comes back identical", !memcmp(copy, rows(), sizeof copy));
    rows()[0].route = (uint8_t*)8; runElastic(); ok("bad pointer in the table: nothing breaks", true); fillTable();
    count() = 65; runElastic(); ok("strange table: left alone", near_(g_seen[0].gain, 50)); count() = 0; me() = -1; Sleep(1);

    puts("\n-- speed cap");
    load(); run(game::kMaxSpeed, H, 101, 200); ticks(); ok("outside a race nothing is changed", near_(g_max[101], 200)); run(game::kCheatPower, H, 101, 1.8f); ok("outside a race boosts pass", near_(g_cheat[101], 1.8f)); g_max.clear();
    startRace(); ok("before the check no car is touched", g_max.empty()); ticks();
    ok("rival held at its own top speed", near_(g_max[101], 65) && near_(g_max[103], 80)); ok("slow car: never below the minimum", near_(g_max[102], 40)); ok("your car is never capped", !g_max.count(100));
    { const int n = g_maxCalls; ticks(50); ok("the cap is set once, not every frame", g_maxCalls == n); }
    run(game::kCheatPower, H, 101, 1.8f); ok("race: power boost held at 1.0", near_(g_cheat[101], 1)); run(game::kCheatPower, H, 100, 1.8f); ok("race: your power is left alone", near_(g_cheat[100], 1.8f));
    run(game::kTopSpeed, H, 101, 5); run(game::kTopSpeed, H, 101, 25); ok("race: top speed keeps its first value", near_(g_top[101], 5));
    run(game::kMaxSpeed, H, 103, 120); ok("race: a script cannot lift the cap", near_(g_max[103], 80)); run(game::kEntityMaxSpeed, H, 103, 150); ok("race: nor through the entity native", near_(g_max[103], 80));
    run(game::kMaxSpeed, H, 100, 120); ok("race: your maximum speed is left alone", near_(g_max[100], 120));
    run(game::kCheatPower, H, 999, 2); ok("race: cars that are not racing are left alone", near_(g_cheat[999], 2)); run(game::kCheatPower, H, 101, 3, -1); ok("a call that only asks for the hash passes", near_(g_cheat[101], 1));
    g_gone[102] = true; Sleep(520); ticks(); g_max.clear(); run(game::kSlipstream, 0, 0, 0, 1); ticks();
    ok("race over: car released to 1.5x", near_(g_max[101], 97.5f)); ok("race over: back to what the script last asked", near_(g_max[103], 150)); ok("race over: a car that is gone is not called", !g_max.count(102)); ok("race over: your car untouched", !g_max.count(100));
    run(game::kCheatPower, H, 101, 1.8f); ok("race over: boosts pass again", near_(g_cheat[101], 1.8f));
    g_gone.clear(); g_max.clear(); startRace(); ticks(); ok("second race: capped again", near_(g_max[101], 65)); g_myCar = 101; Sleep(520); ticks(); ok("you take a rival's car: it is released", g_max[101] > 65); run(game::kCheatPower, H, 101, 1.7f); ok("and left alone", near_(g_cheat[101], 1.7f));
    run(game::kSlipstream, 0, 0, 0, 1); ticks(); g_max.clear(); g_myCar = 0; startRace(); ticks(3); ok("your car unknown: no car is touched", g_max.empty()); g_myCar = 100; Sleep(520); ticks(); ok("then the rivals are capped", near_(g_max[101], 65) && !g_max.count(100));
    g_max.clear(); unload(); ok("unloading releases the cars", near_(g_max[101], 97.5f));
    load(); fillTable(); run(game::kRubberParams, H, 101); ticks(); ok("race seen through the table alone", near_(g_max[101], 65)); g_max.clear(); count() = 0; ticks(); ok("and its end too", near_(g_max[101], 97.5f));

    puts("\n-- lone leader");
    { const auto fresh = [](Track& T, int cars, int player, const char* settings = "") { ini(settings); load(); T = {}; T.start(cars, player); }; const auto said = [](const char* t) { return file(L"NoRubberbanding.log").find(t) != std::string::npos; }; Track T;
      const auto times = [](const char* t) { const std::string l = file(L"NoRubberbanding.log"); int n = 0; for (size_t p = l.find(t); p != std::string::npos; p = l.find(t, p + 1)) ++n; return n; };
      const auto end = [&](Track& t) { g_skip += 6000; count() = 0; runElastic(); (void)t; };
      const auto R = recorded(); ok("five recorded races", R.size() == 5);
      const char* const who[] = {"rival 2 runs away", "rival 2 runs away", "rival 6 runs away"};
      for (size_t i = 0; i < R.size(); ++i) {
          ini("[race]\nlone_leader=0\n"); load(); const float free = replay(R[i], T, true); const float most = T.most; ok("recorded race of " + R[i].name + ", switched off: nobody is held", !T.holds && !T.others);
          float close = 0; ini(""); load(); const float now = replay(R[i], T, true, &close); end(T); printf("  %s: most %.0f -> %.0f m, after a minute %.0f m, at the end %.0f -> %.0f m, slowed for %.0f s, never under %.0f m/s\n", R[i].name.c_str(), most, T.most, close, free, now, T.heldFor, T.lowest);
          if (i < 3) ok("runaway of " + R[i].name + ": marked once, only that car, and it stays an ordinary leader", times("runs away") == 1 && said(who[i]) && times("is free again") == 1 && said("in place 1 of 15 rivals") && !T.others && close < 200 && now > 50 && now < 150 && T.lowest > 25); else { ok("race of " + R[i].name + ", a smaller lead: marked once at most, only that car, never crawling", times("runs away") <= 1 && !T.others && T.lowest > 25); ini("[race]\nlone_distance=300\n"); load(); replay(R[i], T, true); ok("and nobody is marked with 300 m in the settings file", !T.holds && !T.others && !said("runs away")); }
      }
      if (R.size() == 5) { ini("[race]\nlone_distance=80\nlone_seconds=3\n"); load(); replay(R[4], T, true); end(T); ok("the race of 03:43 with shorter distances in the settings file: marked once, no coming and going", times("runs away") == 1 && times("is free again") == 1 && T.holds > 0 && !T.others); }
      const auto runaway = [&](Track& t, const char* settings = "") { fresh(t, 6, 5, settings); t.speed[0] = 52; t.drive(38); return t.held == 0; }; const auto lead = [&] { return T.at[0] - *std::max_element(T.at + 1, T.at + 5); };
      fresh(T, 6, 5); T.speed[0] = 52; T.drive(20); ok("alone in front, not yet far", T.held < 0); T.drive(6); ok("then marked", T.held == 0 && times("runs away") == 1); { T.step(); const float was = T.limit; T.step(); ok("and slowed down gently", was - T.limit <= .5f && T.limit > 45); }
      T.drive(120); ok("it settles as an ordinary leader", T.held == 0 && lead() > 50 && lead() < 150); { const float was = T.limit; T.drive(60); ok("and the limit rests: no coming and going", T.holds == 1 && !T.others && std::fabs(T.limit - was) < 2); }
      T.speed[0] = 30; T.drive(60); ok("another rival passes it: no limit", T.held < 0 && lead() < 0); T.speed[0] = 60; T.drive(90); ok("it comes back to the front: limited again, still the same mark", T.held == 0 && lead() < 200 && times("runs away") == 1 && !said("free again"));
      { std::vector<float> all[4]; const char* const what[] = {"behind", "ahead", "standing still", "right behind it"}; for (int k = 0; k < 4; ++k) { g_stopped = 1000000; g_skip = 0; fresh(T, 6, 5); T.speed[0] = 52; T.speed[5] = k == 0 ? 35.f : k == 1 ? 70.f : k == 2 ? 0.f : 51.f; for (int i = 0; i < 800; ++i) { T.step(); all[k].push_back(T.held == 0 ? T.limit : 0); } if (k) ok(std::string("you are ") + what[k] + ": exactly the same limits as with you behind", all[k] == all[0] && T.heldFor > 100); } g_stopped = 0; g_skip = 0; }
      ok("speed_cap=0: works too", runaway(T, "[race]\nspeed_cap=0\n") && !T.others); ok("lone_leader=0: off", !runaway(T, "[race]\nlone_leader=0\n") && !T.holds && !T.others);
      runaway(T); { const Row* q = g_seen; rows()[0].hold = 1; rows()[0].holdFrom = 100; rows()[0].holdTo = 240; rows()[0].limit1 = 50; rows()[0].limit2 = 25; T.put(); g_skip += 250; runElastic(); ok("the game's own limit, which depends on you, gives way to ours and comes back", q[0].holdFrom < -1e5f && near_(q[0].limit1, q[0].limit2) && q[0].limit1 > 26 && near_(rows()[0].holdFrom, 100) && near_(rows()[0].limit1, 50) && near_(rows()[0].limit2, 25)); }
      runaway(T); T.drive(60); { const float was = T.limit; T.speed[1] = 0; T.drive(20); ok("the second rival crashes and stops: the limit does not follow it down", T.held == 0 && std::fabs(T.limit - was) < 5); }
      fresh(T, 6, 5); T.speed[0] = T.speed[1] = 52; T.drive(60); ok("two rivals run away together: nobody is marked", !T.holds); T.speed[1] = 0; T.drive(8); ok("one of them stops: not marked before the time", !said("runs away")); T.drive(40); ok("then the other one is marked", times("runs away") == 1 && said("rival 0 runs away"));
      runaway(T); for (int i = 1; i < 6; ++i) T.speed[i] = 0; T.drive(200); ok("everybody else stops: the leader never crawls", T.held < 0 || T.limit > 25); ok("and nobody else is ever marked", times("runs away") == 1);
      runaway(T); T.speed[0] = 20; T.speed[3] = 60; T.drive(80); ok("a second rival that runs away is not marked", times("runs away") == 1 && T.held < 0);
      fresh(T, 2, 1); T.speed[0] = 52; T.drive(60); ok("only one rival: nobody is held", !T.holds); fresh(T, 3, 2); T.speed[0] = 52; T.drive(60); ok("two rivals: nobody is held", !T.holds); fresh(T, 4, 3); T.speed[0] = 52; T.drive(38); ok("three rivals are enough", T.held == 0);
      fresh(T, 6, 5); T.speed[5] = 90; T.drive(120); ok("you run away: nobody is marked", !T.holds);
      runaway(T); { uint8_t* const was = rows()[0].route; rows()[0].route = nullptr; g_skip += 250; runElastic(); ok("the marked rival is gone for a moment: nothing breaks", !g_seen[0].hold); rows()[0].route = was; T.drive(5); ok("it comes back still marked", T.held == 0 && times("runs away") == 1); }
      fresh(T, 6, 5); T.speed[3] = 52; T.drive(38); ok("runaway in row 3", T.held == 3); memmove(rows() + 1, rows() + 2, 4 * sizeof(Row)); memset(rows() + 5, 0, sizeof(Row)); for (int i = 1; i < 5; ++i) { T.at[i] = T.at[i + 1]; T.speed[i] = T.speed[i + 1]; rows()[i].route = g_route[i]; } T.n = 5; T.me = 4; count() = 5; me() = 4; T.drive(5); ok("a rival leaves and the rows move: the same car is still held", T.held == 2 && !T.others && times("runs away") == 1);
      runaway(T); me() = -1; g_skip += 2000; runElastic(); me() = 5; T.drive(2); ok("your row is gone for two seconds: still marked", T.held == 0 && !said("free again"));
      fresh(T, 6, 5); T.drive(5); T.at[2] += 1900; T.drive(20); ok("a counter one lap ahead is not a runaway", !T.holds); T.at[2] -= 1900; T.drive(20); ok("nor when it comes back", !T.holds);
      fresh(T, 6, 5); T.drive(1); T.at[0] += 800; T.drive(60); ok("a jump in the counter that stays is never marked", !T.holds);
      runaway(T); T.at[0] += 1900; T.look(); ok("the counter of the marked rival is wrong: no limit at that moment", T.held < 0); T.drive(3); T.at[0] -= 1900; T.drive(2); ok("right again: limited again, never unmarked", T.held == 0 && times("runs away") == 1 && !said("free again"));
      fresh(T, 6, 5); T.speed[0] = 52; T.drive(27); T.at[0] -= 1300; T.drive(9); ok("the leader's lap ends first: still known as the leader", T.held == 0 && !T.others); for (int i = 1; i < 6; ++i) { T.at[i] -= 1300; T.step(); } ok("then the laps of the others: the same rival is still held", T.held == 0 && T.holds == 1);
      runaway(T); for (int i = 0; i < 6; ++i) T.at[i] = 100.f - 5 * i; T.drive(20); ok("everybody back at the start line: a new race, no mark", T.held < 0 && said("back at the start line"));
      runaway(T); T.start(6, 5); for (int i = 0; i < 6; ++i) rows()[i].id = 500 + i; T.drive(20); ok("other cars: a new race, no mark", T.held < 0 && said("free again: another race")); T.speed[0] = 52; T.drive(38); ok("and there the next runaway is marked", T.held == 0 && times("runs away") == 2);
      runaway(T); run(game::kSlipstream, 1, 0, 0, 1); ticks(); T.step(); ok("race running", T.held == 0); run(game::kSlipstream, 0, 0, 0, 1); T.step(); ok("race over: free at once, with a summary", T.held < 0 && said("free again: race over") && said("since it was marked: at most") && said("in place 1 of 5 rivals")); T.drive(30); ok("and not held again", T.held < 0 && times("runs away") == 1); count() = 0; ticks();
      runaway(T); end(T); T.start(6, 5); T.drive(3); ok("the race vanishes: nothing is left over", T.held < 0 && said("race over"));
      runaway(T); { const float was = T.limit; g_skip += 60000; T.look(); ok("a long pause changes nothing", T.held == 0 && was - T.limit < 1); }
      fresh(T, 6, 5); T.drive(3); { float bad = NAN; memcpy(g_route[2] + 0x160, &bad, 4); g_skip += 250; runElastic(); T.speed[0] = 52; T.drive(38); ok("a counter that is not a number does no harm", T.held == 0); }
      g_refuse = VISE_ERR_ALREADY_REGISTERED; ok("another plugin has the elastic: nothing to hold with, nothing breaks", !runaway(T)); g_refuse = 0;
      runaway(T); { LARGE_INTEGER f, x, y; T.start(16, 15); QueryPerformanceFrequency(&f); QueryPerformanceCounter(&x); for (int i = 0; i < 1000; ++i) { g_skip += 250; runElastic(); } QueryPerformanceCounter(&y); printf("  16 cars: %.4f ms per frame\n", (y.QuadPart - x.QuadPart) * 1. / f.QuadPart); }
      ini("[log]\nrace_log=1\n"); load(); T = {}; T.start(5, 4); run(game::kSlipstream, 1, 0, 0, 1); for (uint64_t c : {101, 102, 103, 104}) { run(game::kRubberParams, H, c); run(game::kWaypointSpeed, H, c, float(c)); } ticks(2); { int v = 4; memcpy((uint8_t*)&rows()[1] + 0x98, &v, 4); } g_skip += 2000; T.speed[0] = 52; T.drive(38); ticks();
      { const std::string c = file(L"NoRubberbanding-races.csv"); ok("race log: physics, held speed, script speed and model at the end of the line", c.find(";wait_pct;physics;held_at;script_speed;model\r\n") != std::string::npos && c.find(";10;4;0.0;102.0;ABC00066\r\n") != std::string::npos && c.find("101.0;ABC00065\r\n") != std::string::npos);
        size_t at = 0, wrong = 0; while (at < c.size()) { const size_t e = c.find("\r\n", at); wrong += std::count(c.begin() + at, c.begin() + e, ';') != 19; at = e + 2; } ok("every line has its 20 columns", !wrong); bool heldLine = false; for (size_t p = c.find(";0;ai;"); p != std::string::npos; p = c.find(";0;ai;", p + 1)) { const std::string l = c.substr(p, c.find("\r\n", p) - p); heldLine |= l.find(";0.0;101.0;") == std::string::npos && l.find(";101.0;") != std::string::npos; } ok("and the speed of the held rival", heldLine); }
      unload(); DeleteFileW((g_dir + L"NoRubberbanding-races.csv").c_str()); memset(rows(), 0, 17 * sizeof(Row)); count() = 0; me() = -1; g_max.clear(); g_cheat.clear(); }

    puts("\n-- settings file");
    ini("[race]\r\nspeed_cap=0\r\nextra_power=100\r\nwait_for_you=100\r\n"); load(); fillTable(); memcpy(copy, rows(), sizeof copy); runElastic(); ok("100/100 is the original game", !memcmp(g_seen, copy, sizeof copy)); startRace(); ticks(); run(game::kCheatPower, H, 101, 1.8f); ok("cap off and boosts as in the game", g_max.empty() && near_(g_cheat[101], 1.8f));
    ini("[race]\r\nextra_power=50\r\nwait_for_you=0\r\nmin_cap=70\r\ncap_margin=90\r\n"); load(); fillTable(); runElastic(); ok("half way", near_(g_seen[0].gain, 25) && near_(g_seen[2].limit2, 100)); startRace(); ticks(); run(game::kCheatPower, H, 101, 1.8f); ok("margin and minimum", near_(g_max[103], 72) && near_(g_max[101], 70)); ok("half of the script's boost", near_(g_cheat[101], 1.4f));
    ini("[race]\r\nextra_power=-5\r\nwait_for_you=900\r\n[log]\r\nrace_log=1\r\n"); load(); fillTable(); runElastic(); ok("values out of range are corrected", g_seen[0].gain == 0 && near_(g_seen[2].limit1, 50)); ticks(); ok("race log on demand", file(L"NoRubberbanding-races.csv").find(";ai;900.0;-100.0;") != std::string::npos);
    unload(); DeleteFileW((g_dir + L"NoRubberbanding-races.csv").c_str()); ini("[log]\r\nrace_log=1\r\n"); load(); fillTable();
    { runElastic(); LARGE_INTEGER f, x, y; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&x); ticks(1); QueryPerformanceCounter(&y); unload(); const std::string c = file(L"NoRubberbanding-races.csv"); ok("what is left of the race log is written on unload, once, with its header", c.rfind("time;car;", 0) == 0 && c.find("time;car;", 5) == std::string::npos && c.find(";ai;") != std::string::npos); printf("  tick with race log: %.3f ms\n", (y.QuadPart - x.QuadPart) * 1000. / f.QuadPart); }
    DeleteFileW((g_dir + L"NoRubberbanding-races.csv").c_str()); ini(""); load(); fillTable(); runElastic(); ticks(); ok("no race log by default", file(L"NoRubberbanding-races.csv").empty());

    puts("\n-- living with others");
    g_refuse = VISE_ERR_ALREADY_REGISTERED; load(); fillTable(); runElastic(); ok("another plugin has the elastic: left to it", near_(g_seen[0].gain, 50)); startRace(); ticks(); ok("and the cap still works", near_(g_max[101], 65)); ok("the log says so", file(L"NoRubberbanding.log").find("another VISE plugin already uses it") != std::string::npos); g_refuse = 0;
    g_game[game::kElastic.rva] ^= 1; g_game[game::kCheatPower.rva] ^= 1; load(); fillTable(); runElastic(); startRace(); ticks(); ok("changed code is never hooked", near_(g_seen[0].gain, 50) && !g_fake[2].detour && g_fake[1].detour); g_game[game::kElastic.rva] ^= 1; g_game[game::kCheatPower.rva] ^= 1;
    g_stamp = 1; load(); hooked = 0; for (auto& x : g_fake) hooked += x.detour != nullptr; startRace(); ticks(3); ok("another game build: nothing is hooked", !hooked && g_max.empty() && file(L"NoRubberbanding.log").find("unsupported game build") != std::string::npos); g_stamp = game::kTimestamp;
    g_hooks = false; load(); ticks(3); ok("VISE without hooks: says so and stays quiet", file(L"NoRubberbanding.log").find("cannot hook") != std::string::npos); g_hooks = true;
    g_host.abi_minor = 5; load(); ticks(3); ok("old VISE: no crash, no entry", g_label.empty()); g_host.abi_minor = VISE_ABI_MINOR;
    { CopyFileW((std::wstring(p) + L"\\xinput1_4.dll").c_str(), (g_dir + L"FairRaces.asi").c_str(), FALSE); const HMODULE fr = LoadLibraryW((g_dir + L"FairRaces.asi").c_str()); load(); fillTable(); runElastic(); startRace(); ticks(); ok("with Fair Races: the cap is left to it, the elastic is ours", g_max.empty() && !g_fake[1].detour && g_seen[0].gain == 0); FreeLibrary(fr); DeleteFileW((g_dir + L"FairRaces.asi").c_str()); }

    { CopyFileW((std::wstring(p) + L"\\xinput1_4.dll").c_str(), (g_dir + L"mods.asi").c_str(), FALSE); const HMODULE m = LoadLibraryW((g_dir + L"mods.asi").c_str()); load(); ok("another MODS entry already there: ours gets its own name", g_label == "NO RUBBERBANDING"); FreeLibrary(m); DeleteFileW((g_dir + L"mods.asi").c_str()); }
    { g_label.clear(); ini("[page]\nstart_row=0\n"); load(); ticks(3); ok("start_row=0: nothing in the Start menu", g_label.empty());
      const HMODULE m = GetModuleHandleW(L"NoRubberbanding.asi"); const auto get = (int (*)(int))GetProcAddress(m, "NoRubberbanding_Get"); const auto set = (void (*)(int, int))GetProcAddress(m, "NoRubberbanding_Set");
      ok("other menus can read the settings", get && set && get(0) == 1 && get(1) == 0 && get(2) == 10 && get(3) == -1 && get(-1) == -1);
      if (get && set) { set(1, 40); set(2, 900); set(0, 0); set(3, 5); ok("and change them, within the limits", get(0) == 0 && get(1) == 40 && get(2) == 100); const std::string f = file(L"NoRubberbanding.ini"); ok("and it is saved", f.find("extra_power=40") != std::string::npos && f.find("wait_for_you=100") != std::string::npos && f.find("speed_cap=0") != std::string::npos); } }
    CopyFileW(L"NoRubberbanding.ini", (g_dir + L"NoRubberbanding.ini").c_str(), FALSE); load(); fillTable(); runElastic(); startRace(); ticks(); ok("the settings file that ships gives the defaults", g_label == "MODS" && g_seen[0].gain == 0 && near_(g_seen[2].limit1, 95) && near_(g_max[101], 65) && near_(g_max[102], 40)); if (const auto set = (void (*)(int, int))GetProcAddress(GetModuleHandleW(L"NoRubberbanding.asi"), "NoRubberbanding_Set")) { std::string was = file(L"NoRubberbanding.ini"); set(2, 100); Sleep(80); const std::string f = file(L"NoRubberbanding.ini"); const size_t at = was.find("wait_for_you=10 "); if (at != std::string::npos) was.replace(at, 16, "wait_for_you=100"); const auto plain = [](std::string t) { std::string r; for (char c : t) if (c != '\r') r += c; return r; }; ok("a change in the menu keeps the explanations", at != std::string::npos && plain(f) == plain(was)); }

    puts("\n-- languages");
    const auto log = [] { return file(L"NoRubberbanding.log"); };
    const auto hash = [](const char* s) { uint32_t h = 0; for (; *s; ++s) { h += uint8_t(*s); h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); };
    ok("the hash is the game's (en = 08659ED8)", hash("en") == 0x08659ED8);
    const auto picks = [&](const char* game, const char* expected) { g_language = hash(game); load(); ok(std::string("the game in ") + game + " picks " + expected, log().find(std::string("using ") + expected + "\r") != std::string::npos); };
    for (const auto& t : {std::pair<const char*, const char*>{"en-us", "en"}, {"en-in", "en"}, {"pt-br", "pt"}, {"es-es", "es"}, {"es-mx", "es-419"}, {"es-us", "es-419"}, {"es-ar", "es-419"}, {"es-419", "es-419"}, {"fr-ca", "fr"}, {"it-it", "it"}, {"de-at", "de"}, {"pl-pl", "pl"}, {"ru-ru", "ru"},
        {"ja-jp", "ja"}, {"ko-kr", "ko"}, {"zh-cn", "zh"}, {"zh-sg", "zh"}, {"zh-hans", "zh"}, {"zh-tw", "zh-tw"}, {"zh-hk", "zh-tw"}, {"zh-hant", "zh-tw"}}) picks(t.first, t.second);
    for (const char* l : {"xx-yy", "tr-tr", "hi-in"}) { g_language = hash(l); load(); ok(std::string("the game in ") + l + ", which the page does not have: English", log().find("using en (not one of ours)") != std::string::npos); }
    g_language = hash("en-us");

    puts("\n-- page");
    ini(""); load(); ok("entry in the Start menu", g_hasEntry && g_label == "MODS"); draw(); ok("closed: draws nothing", g_img.empty());
    DWORD front = 0; HWND w = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, -50, -50, 10, 10, nullptr, nullptr, nullptr, nullptr); (void)w; (void)front;
    g_entry.on_select(nullptr, vise_handle_t{}); draw(); ok("opens, holds the controller", g_pageActive == 1 && g_maskNow() == 0xFFFF && g_img.size() == 8); ok("nothing reaches the game's menu", g_entry.on_command(nullptr, vise_handle_t{}, nullptr) != 0);
    const char* const codes[] = {"en", "pt", "es", "es-419", "fr", "it", "de", "pl", "ru", "ja", "ko", "zh", "zh-tw"}; std::vector<std::vector<uint8_t>> pages;
    const char* const locales[] = {"en-us", "pt-br", "es-es", "es-mx", "fr-fr", "it-it", "de-de", "pl-pl", "ru-ru", "ja-jp", "ko-kr", "zh-cn", "zh-tw"};
    const auto shows = [&](const char* locale, const char* settings = "") { unload(); g_language = hash(locale); ini(settings); load(); ticks(); g_entry.on_select(nullptr, vise_handle_t{}); draw(); };
    const auto help = [&] { for (auto& i : g_img) if (i.second.w == 960) return i.second.px; return std::vector<uint8_t>(); };
    for (int n = 0; n < 13; ++n) {
        const char* const l = codes[n]; shows(locales[n]); savePicture(std::string("obj/test/page-") + l + ".bmp"); const auto px = help();
        size_t ink = 0; for (size_t k = 3; k < px.size(); k += 4) ink += px[k] > 128; bool same = false; for (auto& q : pages) same |= q == px; pages.push_back(px); ok(std::string("page drawn in ") + l + ", with its own text", ink > 4000 && !same);
        g_refuse = VISE_ERR_ALREADY_REGISTERED; shows(locales[n]); g_refuse = 0; for (int row = 2; row <= 3; ++row) { tap(2); savePicture(std::string("obj/test/row") + char('0' + row) + "-" + l + ".bmp"); const auto q = help(); size_t low = 0; for (size_t k = q.size() - 960 * 20 * 4 + 3; k < q.size(); k += 4) low += q[k]; if (low) ok(std::string("the longest texts fit in ") + l, false); }  // with the notice about another mod
    }
    for (const char* l : {"auto", "pt", "zh-tw", "nonsense", ""}) { const std::string old = std::string("[page]\r\nlanguage=") + l + "\r\n"; shows("de-de", old.c_str()); ok(std::string("an old file with language=") + l + " is ignored", help() == pages[6] && file(L"NoRubberbanding.ini") == old); }
    g_language = hash("ru-ru"); ticks(400); draw(); draw(); ok("the game changes to Russian: so does the page", help() == pages[8]); g_language = hash("xx-yy"); ticks(400); draw(); draw(); ok("and to one it does not have: English", help() == pages[0]);
    shows("de-de");
    g_vw = 1920; g_vh = 1080; savePicture("obj/test/page-16x9.bmp"); g_vw = 1024; g_vh = 768; savePicture("obj/test/page-4x3.bmp"); g_vw = 2560; g_vh = 1440; savePicture("obj/test/page-1440p.bmp"); g_vw = 3440; g_vh = 1440;
    ok("never more than 8 images", g_mostImages <= 8);
    g_clock += 5000; ticks(); g_clock += 5000; ticks(); draw(); ok("the game leaves the pause: page closes and lets go", !g_pageActive && g_maskNow() == 0 && g_img.empty());
    g_noImages = true; g_entry.on_select(nullptr, vise_handle_t{}); for (int i = 0; i < 70; ++i) draw(); draw(); ok("cannot draw: closes and lets go of the controller", !g_pageActive && g_maskNow() == 0); g_noImages = false;
    g_language = hash("en-us"); unload(); ok("unloading leaves nothing behind", !g_hasEntry && !g_hud && g_maskNow() == 0); ok("only known natives were called", g_unknown == 0);
    ini(""); load();
    const auto has = [](const char* t) { return file(L"NoRubberbanding.ini").find(t) != std::string::npos; }; const WORD UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, A = 0x1000, B = 0x2000, X = 0x4000; (void)UP;
    g_entry.on_select(nullptr, vise_handle_t{}); draw(); draw(); tap(A); ok("A switches the cap off and saves it", has("speed_cap=0")); tap(X); ok("X restores the default", has("speed_cap=1"));
    tap(DOWN); tap(RIGHT); ok("extra power up one step", has("extra_power=5")); tap(LEFT); tap(LEFT); ok("and never below 0", has("extra_power=0")); tap(DOWN); tap(LEFT); ok("waiting down one step", has("wait_for_you=5")); tap(X); ok("default of waiting is 10", has("wait_for_you=10"));
    fillTable(); tap(LEFT); tap(LEFT); runElastic(); ok("the change is live", near_(g_seen[2].limit1, 100));
    tap(DOWN); tap(A); ok("three settings and no more: down goes back to the first", has("speed_cap=0")); tap(X);
    tap(B); draw(); ok("B closes and lets go", !g_pageActive && g_maskNow() == 0 && g_img.empty());
    g_menuOpen = true; g_entry.on_select(nullptr, vise_handle_t{}); draw(); tap(A); ok("VISE's own menu on top: buttons do not count", !has("speed_cap=0")); g_menuOpen = false; unload();
    printf("\n%d passed, %d failed\n", g_ok, g_bad);
    return g_bad != 0;
}
