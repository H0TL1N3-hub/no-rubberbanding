// Loads the real plugin with a fake VISE host and a fake game, and checks what it does to a race. No game needed.
#define NOMINMAX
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
struct Fake { const game::Function* f; void* real; void* detour; };
static Fake g_fake[] = {{&game::kElastic, (void*)elastic, 0}, {&game::kMaxSpeed, (void*)native<0>, 0}, {&game::kCheatPower, (void*)native<1>, 0}, {&game::kTopSpeed, (void*)native<2>, 0},
    {&game::kEntityMaxSpeed, (void*)native<0>, 0}, {&game::kSlipstream, (void*)native<3>, 0}, {&game::kWaypointSpeed, (void*)native<3>, 0}, {&game::kRubberParams, (void*)native<3>, 0}};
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
        const int sx = std::min(i.w - 1, int((xx - x) * i.w / w)), sy = std::min(i.h - 1, int((yy - y) * i.h / h)); if (sx < 0 || sy < 0) continue; const uint8_t* s = &i.px[(size_t(sy) * i.w + sx) * 4]; uint8_t* d = &g_screen[(size_t(yy) * g_vw + xx) * 4];
        for (int k = 0; k < 3; ++k) d[2 - k] = uint8_t((s[k] * s[3] + d[2 - k] * (255 - s[3])) / 255); } }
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
static LANGID g_windows = 0x409;  // the language of Windows, as the plugin sees it
static void patch() {  // inside the plugin: our window is in front, no key is down, and Windows is in g_windows
    auto* b = (uint8_t*)g_dll; auto* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew); auto* d = (IMAGE_IMPORT_DESCRIPTOR*)(b + nt->OptionalHeader.DataDirectory[1].VirtualAddress); int done = 0;
    for (; d->Name; ++d) { auto* o = (IMAGE_THUNK_DATA*)(b + d->OriginalFirstThunk); auto* f = (IMAGE_THUNK_DATA*)(b + d->FirstThunk);
        for (; o->u1.AddressOfData; ++o, ++f) { if (o->u1.Ordinal >> 63) continue; const char* n = ((IMAGE_IMPORT_BY_NAME*)(b + o->u1.AddressOfData))->Name; void* r = nullptr;
            if (!strcmp(n, "GetWindowThreadProcessId")) r = (void*)+[](HWND, DWORD* q) -> DWORD { *q = GetCurrentProcessId(); return 1; };
            if (!strcmp(n, "GetAsyncKeyState")) r = (void*)+[](int) -> SHORT { return 0; };
            if (!strcmp(n, "GetUserDefaultUILanguage")) r = (void*)+[]() -> LANGID { return g_windows; };
            if (r) { DWORD v; VirtualProtect(f, 8, PAGE_READWRITE, &v); f->u1.Function = (ULONGLONG)r; VirtualProtect(f, 8, v, &v); ++done; } } }
    if (done != 3) ok("the plugin's questions to Windows are replaced", false); }
static bool load() {
    unload(); g_label.clear(); g_max.clear(); g_cheat.clear(); g_top.clear(); g_gone.clear(); g_myCar = 100; count() = 0; me() = -1;
    g_dll = LoadLibraryW((g_dir + L"NoRubberbanding.asi").c_str()); if (!g_dll) return false; patch();
    vise_plugin_info_v1 i{}; const bool r = ((vise_plugin_entry_fn)GetProcAddress(g_dll, "vise_plugin_init"))(&g_host, &i) == VISE_OK && std::string(i.author.data, i.author.len) == "Hotline"; ticks(2); return r;
}
static void tap(WORD b) { g_press(b); draw(); g_press(0); draw(); }
static uint8_t g_route[4][0x200];
static void fillTable() {
    memset(rows(), 0, 4 * sizeof(Row));
    const float where[3] = {900, 1000, 1200};
    for (int i = 0; i < 3; ++i) { Row& r = rows()[i]; r.id = 7 + i; r.route = g_route[i]; memcpy(g_route[i] + 0x160, &where[i], 4); r.hold = r.force = r.bonusOn = 1; r.limit1 = 50; r.limit2 = 25; r.gain = 50; r.loss = -50; r.fixedPower = .3f; r.power = .4f; r.bonus = .5f; r.special = .2f; }
    count() = 3; me() = 1;
}
static void startRace() { run(game::kSlipstream, 1, 0, 0, 1); for (uint64_t c : {100, 101, 102, 103}) run(game::kWaypointSpeed, H, c, 60); }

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
    g_host.abi_minor = 5; load(); ticks(3); ok("old VISE: no crash, no page", !g_hud && g_label.empty()); g_host.abi_minor = VISE_ABI_MINOR;
    { CopyFileW((std::wstring(p) + L"\\xinput1_4.dll").c_str(), (g_dir + L"FairRaces.asi").c_str(), FALSE); const HMODULE fr = LoadLibraryW((g_dir + L"FairRaces.asi").c_str()); load(); fillTable(); runElastic(); startRace(); ticks(); ok("with Fair Races: the cap is left to it, the elastic is ours", g_max.empty() && !g_fake[1].detour && g_seen[0].gain == 0); FreeLibrary(fr); DeleteFileW((g_dir + L"FairRaces.asi").c_str()); }

    { CopyFileW((std::wstring(p) + L"\\xinput1_4.dll").c_str(), (g_dir + L"mods.asi").c_str(), FALSE); const HMODULE m = LoadLibraryW((g_dir + L"mods.asi").c_str()); load(); ok("another MODS entry already there: ours gets its own name", g_label == "NO RUBBERBANDING"); FreeLibrary(m); DeleteFileW((g_dir + L"mods.asi").c_str()); }
    CopyFileW(L"NoRubberbanding.ini", (g_dir + L"NoRubberbanding.ini").c_str(), FALSE); load(); fillTable(); runElastic(); startRace(); ticks(); ok("the settings file that ships gives the defaults", g_label == "MODS" && g_seen[0].gain == 0 && near_(g_seen[2].limit1, 95) && near_(g_max[101], 65) && near_(g_max[102], 40));

    puts("\n-- languages");
    const auto log = [] { return file(L"NoRubberbanding.log"); };
    const auto hash = [](const char* s) { uint32_t h = 0; for (; *s; ++s) { h += uint8_t(*s); h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); };
    ok("the hash is the game's (en = 08659ED8)", hash("en") == 0x08659ED8);
    const auto picks = [&](const char* game, const char* expected) { g_language = hash(game); load(); ok(std::string("the game in ") + game + " picks " + expected, log().find(std::string("automatic is ") + expected + "\r") != std::string::npos); };
    g_windows = 0x416;  // Windows in Portuguese must not matter while the game's language is known
    for (const auto& t : {std::pair<const char*, const char*>{"en-us", "en"}, {"en-in", "en"}, {"pt-br", "pt"}, {"es-es", "es"}, {"es-mx", "es-419"}, {"es-us", "es-419"}, {"es-ar", "es-419"}, {"es-419", "es-419"}, {"fr-ca", "fr"}, {"it-it", "it"}, {"de-at", "de"}, {"pl-pl", "pl"}, {"ru-ru", "ru"},
        {"ja-jp", "ja"}, {"ko-kr", "ko"}, {"zh-cn", "zh"}, {"zh-sg", "zh"}, {"zh-hans", "zh"}, {"zh-tw", "zh-tw"}, {"zh-hk", "zh-tw"}, {"zh-hant", "zh-tw"}}) picks(t.first, t.second);
    for (const auto& t : {std::pair<LANGID, const char*>{0x416, "pt"}, {0xC0A, "es"}, {0x80A, "es-419"}, {0x804, "zh"}, {0x404, "zh-tw"}, {0xC04, "zh-tw"}, {0x411, "ja"}, {0x439, "en"}, {0x401, "en"}}) { g_windows = t.first; picks("xx-yy", t.second); }  // unknown in the game: Windows, then English
    g_windows = 0x409;
    g_language = hash("en-us");

    puts("\n-- page");
    ini(""); load(); ok("entry in the Start menu", g_hasEntry && g_label == "MODS"); draw(); ok("closed: draws nothing", g_img.empty());
    DWORD front = 0; HWND w = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, -50, -50, 10, 10, nullptr, nullptr, nullptr, nullptr); (void)w; (void)front;
    g_entry.on_select(nullptr, vise_handle_t{}); draw(); ok("opens, holds the controller", g_pageActive == 1 && g_maskNow() == 0xFFFF && g_img.size() == 5); ok("nothing reaches the game's menu", g_entry.on_command(nullptr, vise_handle_t{}, nullptr) != 0);
    const char* const codes[] = {"en", "pt", "es", "es-419", "fr", "it", "de", "pl", "ru", "ja", "ko", "zh", "zh-tw"}; std::vector<std::vector<uint8_t>> pages;
    const auto shows = [&](const char* l) { unload(); ini((std::string("[page]\r\nlanguage=") + l + "\r\n").c_str()); load(); g_entry.on_select(nullptr, vise_handle_t{}); draw(); };
    const auto help = [&] { for (auto& i : g_img) if (i.second.w == 960) return i.second.px; return std::vector<uint8_t>(); };
    for (const char* l : codes) {
        shows(l); savePicture(std::string("obj/test/page-") + l + ".bmp"); const auto px = help();
        size_t ink = 0; for (size_t k = 3; k < px.size(); k += 4) ink += px[k] > 128; bool same = false; for (auto& q : pages) same |= q == px; pages.push_back(px); ok(std::string("page drawn in ") + l + ", with its own text", ink > 4000 && !same);
        g_refuse = VISE_ERR_ALREADY_REGISTERED; shows(l); g_refuse = 0; for (int row = 2; row <= 4; ++row) { tap(2); savePicture(std::string("obj/test/row") + char('0' + row) + "-" + l + ".bmp"); }  // the longest texts, with the notice about another mod
    }
    g_language = hash("de-de"); for (const char* l : {"auto", "hi", "ar", "bn", "ur", "nonsense", ""}) { shows(l); ticks(); draw(); ok(std::string("language=") + l + " means automatic", help().size() && log().find("automatic is de") != std::string::npos && help() != pages[0] && help() == pages[6]); }
    for (const auto& t : {std::pair<const char*, int>{"es", 2}, {"zh", 11}, {"PT-BR", 1}, {"es-MX", 3}, {"zh-Hant", 12}}) { shows(t.first); ok(std::string("language=") + t.first + " is accepted", help() == pages[t.second]); }
    g_language = hash("en-us"); shows("de");
    g_vw = 1920; g_vh = 1080; savePicture("obj/test/page-16x9.bmp"); g_vw = 1024; g_vh = 768; savePicture("obj/test/page-4x3.bmp"); g_vw = 3440; g_vh = 1440;
    ok("never more than 5 images", g_mostImages <= 5);
    g_clock += 5000; ticks(); g_clock += 5000; ticks(); draw(); ok("the game leaves the pause: page closes and lets go", !g_pageActive && g_maskNow() == 0 && g_img.empty());
    g_noImages = true; g_entry.on_select(nullptr, vise_handle_t{}); for (int i = 0; i < 70; ++i) draw(); draw(); ok("cannot draw: closes and lets go of the controller", !g_pageActive && g_maskNow() == 0); g_noImages = false;
    unload(); ok("unloading leaves nothing behind", !g_hasEntry && !g_hud && g_maskNow() == 0); ok("only known natives were called", g_unknown == 0);
    ini(""); load();
    const auto has = [](const char* t) { return file(L"NoRubberbanding.ini").find(t) != std::string::npos; }; const WORD UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, A = 0x1000, B = 0x2000, X = 0x4000; (void)UP;
    g_entry.on_select(nullptr, vise_handle_t{}); draw(); draw(); tap(A); ok("A switches the cap off and saves it", has("speed_cap=0")); tap(X); ok("X restores the default", has("speed_cap=1"));
    tap(DOWN); tap(RIGHT); ok("extra power up one step", has("extra_power=5")); tap(LEFT); tap(LEFT); ok("and never below 0", has("extra_power=0")); tap(DOWN); tap(LEFT); ok("waiting down one step", has("wait_for_you=5")); tap(X); ok("default of waiting is 10", has("wait_for_you=10"));
    fillTable(); tap(LEFT); tap(LEFT); runElastic(); ok("the change is live", near_(g_seen[2].limit1, 100));
    tap(DOWN); tap(LEFT); ok("language: back from Auto goes to the last one", has("language=zh-tw")); tap(RIGHT); ok("and forward from the last one is Auto", has("language=auto"));
    tap(B); draw(); ok("B closes and lets go", !g_pageActive && g_maskNow() == 0 && g_img.empty());
    g_menuOpen = true; g_entry.on_select(nullptr, vise_handle_t{}); draw(); tap(A); ok("VISE's own menu on top: buttons do not count", !has("speed_cap=0")); g_menuOpen = false; unload();
    printf("\n%d passed, %d failed\n", g_ok, g_bad);
    return g_bad != 0;
}
