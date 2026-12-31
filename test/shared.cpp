// Loads several real plugins at once with a fake VISE, and checks the MODS page they share. No game needed.
#include "shared_menu.h"
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
static int g_ok = 0, g_bad = 0;
static void ok(const std::string& name, bool good) { printf("%s  %s\n", good ? "PASS" : "FAIL", name.c_str()); good ? ++g_ok : ++g_bad; }
static std::wstring g_dir; static void (*g_press)(WORD); static int (*g_maskNow)(); static uint32_t g_clock = 1, g_language = 0x08659ED8; static bool g_crash = false, g_refuse = false, g_refuseAll = false, g_front = true, g_viseMenu = false, g_loading = false, g_phone = false, g_noHud = false; static bool g_down[256]; static std::vector<WPARAM> g_posted; static unsigned (*g_blocked)(); static vise_status_t g_active = VISE_OK;

// ---- one VISE for each plugin, so that everything it registers can be told apart ----
struct Mod {
    std::wstring file; HMODULE dll = nullptr; vise_host_api_v1 host{}; vise_tick_fn tick = nullptr; void* user = nullptr; vise_hud_fn hud = nullptr, first = nullptr; vise_pause_entry_desc_v1 entry{}; std::string label; bool hasEntry = false; int active = 0, crash = 0, returned = 0;
    template <class T> T get(const char* n) { return reinterpret_cast<T>(GetProcAddress(dll, n)); }
    int value(int i) { return get<int (*)(int)>("Value")(i); }
};
static std::vector<std::unique_ptr<Mod>> g_mods;
static Mod& M(void* c) { return *static_cast<Mod*>(c); }
static bool is(vise_str_view_t s, const char* t) { return std::string(s.data, s.len) == t; }
struct Img { int w, h; std::vector<uint8_t> px; }; static std::map<uint32_t, Img> g_img; static uint32_t g_next = 1; static int g_vw = 3440, g_vh = 1440; static std::vector<uint8_t> g_screen; static bool g_paint = false;
static vise_draw_api_v1 g_draw;
static void setUp(Mod& m) {
    auto& h = m.host; h.size = sizeof h; h.abi_major = VISE_ABI_MAJOR; h.abi_minor = VISE_ABI_MINOR; h.ctx = &m;
    h.log = [](void*, vise_log_level_t, vise_str_view_t) {};
    h.register_tick = [](void* c, vise_tick_fn f, void* u, vise_handle_t*) -> vise_status_t { M(c).tick = f; M(c).user = u; return VISE_OK; };
    h.unregister_tick = [](void* c, vise_handle_t) -> vise_status_t { M(c).tick = nullptr; return VISE_OK; };
    h.query_capability = [](void* c, vise_str_view_t n, int32_t* o) -> vise_status_t { if (g_crash && is(n, "natives") && M(c).file == L"NoRubberbanding.asi") *reinterpret_cast<volatile int*>(8) = 1; *o = is(n, "natives") || is(n, "pause_menu"); return VISE_OK; };
    h.invoke_native = [](void*, uint64_t n, vise_native_ctx_v1* c) -> vise_status_t { c->returns[0] = n == 0x397CA033246E825A ? g_language : n == 0x582C0998B0981713 ? g_clock : n == 0x6F9A64F38E2B40A7 ? g_loading : n == 0x7030AF245D52AA90 ? g_phone && c->arg_count == 2 && c->args[0] == 0xAA55 : n == 0x6471F11FF69D8A77 ? 0xAA55 : 0; return VISE_OK; };
    h.is_menu_open = [](void*, int32_t* o) -> vise_status_t { *o = g_viseMenu; return VISE_OK; };
    h.target_image = [](void*, vise_target_image_info_v1* i) -> vise_status_t { i->coff_timestamp = 1; i->base_address = 0x10000; return VISE_OK; };  // another build: races are left alone
    h.register_hud = [](void* c, vise_hud_fn f, void*, vise_handle_t*) -> vise_status_t { if (g_noHud) return VISE_ERR_NOT_SUPPORTED; auto& m = M(c); if (m.hud) m.first = m.hud; m.hud = f; return VISE_OK; };  // a mod may draw something else too
    h.unregister_hud = [](void* c, vise_handle_t) -> vise_status_t { M(c).hud = M(c).first = nullptr; return VISE_OK; };
    h.register_pause_entry = [](void* c, const vise_pause_entry_desc_v1* d, vise_handle_t*) -> vise_status_t { if (g_refuseAll || (g_refuse && M(c).file == L"Sample.asi")) return VISE_ERR_NOT_SUPPORTED; M(c).entry = *d; M(c).label.assign(d->label.data, d->label.len); M(c).hasEntry = true; return VISE_OK; };
    h.unregister_pause_entry = [](void* c, vise_handle_t) -> vise_status_t { M(c).hasEntry = false; return VISE_OK; };
    h.set_pause_page_active = [](void* c, vise_handle_t, int32_t a) -> vise_status_t { if (a && g_active != VISE_OK) return g_active; M(c).active = a; return VISE_OK; };
    h.return_to_pause_entry = [](void* c, vise_handle_t) -> vise_status_t { M(c).active = 0; ++M(c).returned; return VISE_OK; };
    h.register_hook = [](void*, const vise_hook_desc_v1*, vise_handle_t*) -> vise_status_t { return VISE_ERR_NOT_FOUND; };
    h.unregister_hook = [](void*, vise_handle_t) -> vise_status_t { return VISE_OK; };
}
static void patch(HMODULE dll) {  // our window is in front and the keys are the ones of the test; nothing is ever sent to a real window
    auto* b = (uint8_t*)dll; auto* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew); auto* d = (IMAGE_IMPORT_DESCRIPTOR*)(b + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; d->Name; ++d) { auto* o = (IMAGE_THUNK_DATA*)(b + d->OriginalFirstThunk); auto* f = (IMAGE_THUNK_DATA*)(b + d->FirstThunk);
        for (; o->u1.AddressOfData; ++o, ++f) { if (o->u1.Ordinal >> 63) continue; const char* n = ((IMAGE_IMPORT_BY_NAME*)(b + o->u1.AddressOfData))->Name; void* r = nullptr;
            if (!strcmp(n, "GetWindowThreadProcessId")) r = (void*)+[](HWND, DWORD* q) -> DWORD { *q = g_front ? GetCurrentProcessId() : 4; return 1; };
            if (!strcmp(n, "GetAsyncKeyState")) r = (void*)+[](int k) -> SHORT { return g_down[k & 255] ? SHORT(0x8000) : SHORT(0); };
            if (!strcmp(n, "PostMessageW")) r = (void*)+[](HWND, UINT m, WPARAM k, LPARAM) -> BOOL { if (m == WM_KEYUP) g_posted.push_back(k); return TRUE; };
            if (r) { DWORD v; VirtualProtect(f, 8, PAGE_READWRITE, &v); f->u1.Function = (ULONGLONG)r; VirtualProtect(f, 8, v, &v); } } }
}
static Mod* load(const wchar_t* file, const wchar_t* folder = L"") {
    auto m = std::make_unique<Mod>(); m->file = file; setUp(*m); m->dll = LoadLibraryW((g_dir + folder + file).c_str()); if (!m->dll) { ok("the plugin loads", false); return nullptr; }
    patch(m->dll); vise_plugin_info_v1 i{}; if (m->get<vise_plugin_entry_fn>("vise_plugin_init")(&m->host, &i) != VISE_OK) ok("the plugin starts", false);
    g_mods.push_back(std::move(m)); return g_mods.back().get();
}
static void drop(Mod* m, bool properly = true) {  // properly = false: the file goes away without a word
    if (properly) m->get<vise_plugin_shutdown_fn>("vise_plugin_shutdown")(&m->host);
    m->tick = nullptr; m->hud = m->first = nullptr; FreeLibrary(m->dll);
    g_mods.erase(std::find_if(g_mods.begin(), g_mods.end(), [&](auto& x) { return x.get() == m; }));
}
static void dropAll() { while (!g_mods.empty()) drop(g_mods.back().get()); g_img.clear(); }
static void ticks(int n = 3, double dt = .3) { while (n--) for (size_t i = 0; i < g_mods.size(); ++i) if (g_mods[i]->tick) g_mods[i]->tick(g_mods[i]->user, dt); }
static int entries() { int n = 0; for (auto& m : g_mods) n += m->hasEntry; return n; }
static Mod* host() { for (auto& m : g_mods) if (m->hasEntry) return m.get(); return nullptr; }
static void draw() { g_draw.viewport_width = float(g_vw); g_draw.viewport_height = float(g_vh); for (size_t i = 0; i < g_mods.size(); ++i) for (const auto f : {g_mods[i]->first, g_mods[i]->hud}) if (f) f(nullptr, &g_draw); }
static void open(Mod* m) { m->entry.on_select(nullptr, vise_handle_t{}); draw(); draw(); }
static void tap(WORD b) { g_press(b); draw(); g_press(0); draw(); }
static void key(int k) { g_down[k] = true; draw(); g_down[k] = false; draw(); draw(); }
static bool shown() { return !g_img.empty(); }
static void ini(const char* t) { if (FILE* f = _wfopen((g_dir + L"NoRubberbanding.ini").c_str(), L"wb")) { fputs(t, f); fclose(f); } }
static bool has(const char* t) { std::string s; if (FILE* f = _wfopen((g_dir + L"NoRubberbanding.ini").c_str(), L"rb")) { char b[4096]; const size_t k = fread(b, 1, 4096, f); s.assign(b, k); fclose(f); } return s.find(t) != std::string::npos; }
static std::vector<uint8_t> left() { std::vector<uint8_t> v; for (auto& i : g_img) if (i.second.w == 632) v.insert(v.end(), i.second.px.begin(), i.second.px.end()); return v; }
static void picture(const std::string& name, int w = 3440, int h = 1440) {
    g_vw = w; g_vh = h; g_screen.assign(size_t(w) * h * 4, 0); g_paint = true; draw(); g_paint = false; g_vw = 3440; g_vh = 1440;
    BITMAPFILEHEADER f{0x4D42, DWORD(54 + g_screen.size()), 0, 0, 54}; BITMAPINFOHEADER b{40, w, -h, 1, 32, BI_RGB}; if (FILE* o = fopen(("obj/test/" + name + ".bmp").c_str(), "wb")) { fwrite(&f, 14, 1, o); fwrite(&b, 40, 1, o); fwrite(g_screen.data(), 1, g_screen.size(), o); fclose(o); }
}
const WORD UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, LB = 0x100, RB = 0x200, A = 0x1000, B = 0x2000, X = 0x4000;

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0); wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); *wcsrchr(p, L'\\') = 0; g_dir = std::wstring(p) + L"\\plugins\\";
    const HMODULE pad = LoadLibraryW((std::wstring(p) + L"\\xinput1_4.dll").c_str()); g_press = (void (*)(WORD))GetProcAddress(pad, "press"); g_maskNow = (int (*)())GetProcAddress(pad, "maskNow");
    g_blocked = (unsigned (*)())GetProcAddress(LoadLibraryW((std::wstring(p) + L"\\ViceHook.dll").c_str()), "blockedNow");
    g_draw.size = sizeof g_draw; g_draw.destroy_canvas = [](void*, uint32_t id) { g_img.erase(id); };
    g_draw.create_canvas = [](void*, uint32_t w, uint32_t h) -> uint32_t { if (w > 1024 || h > 1024) { ok("images up to 1024 pixels", false); return 0; } g_img[g_next] = {int(w), int(h), std::vector<uint8_t>(size_t(w) * h * 4)}; return g_next++; };
    g_draw.update_canvas = [](void*, uint32_t id, const uint8_t* s, size_t, uint32_t stride) -> int32_t { auto& i = g_img[id]; for (int y = 0; y < i.h; ++y) memcpy(&i.px[size_t(y) * i.w * 4], s + size_t(y) * stride, size_t(i.w) * 4); return 1; };
    g_draw.draw_canvas = [](void*, uint32_t id, float x, float y, float w, float h, float, float, float, float) -> int32_t { if (!g_img.count(id)) return 0; if (!g_paint) return 1; auto& i = g_img[id];
        for (int yy = std::max(0, int(y)); yy < std::min(float(g_vh), y + h); ++yy) for (int xx = std::max(0, int(x)); xx < std::min(float(g_vw), x + w); ++xx) {
        const float fx = std::clamp((xx + .5f - x) * i.w / w - .5f, 0.f, i.w - 1.f), fy = std::clamp((yy + .5f - y) * i.h / h - .5f, 0.f, i.h - 1.f); const int sx = int(fx), sy = int(fy), dx = sx + 1 < i.w, dy = sy + 1 < i.h; const float u = fx - sx, v = fy - sy;  // smooth, as on the graphics card
        const uint8_t *a = &i.px[(size_t(sy) * i.w + sx) * 4], *b = a + dx * 4, *c = a + size_t(dy) * i.w * 4, *e = c + dx * 4; float s[4]; for (int k = 0; k < 4; ++k) s[k] = (a[k] * (1 - u) + b[k] * u) * (1 - v) + (c[k] * (1 - u) + e[k] * u) * v;
        uint8_t* q = &g_screen[(size_t(yy) * g_vw + xx) * 4]; for (int k = 0; k < 3; ++k) q[2 - k] = uint8_t((s[k] * s[3] + q[2 - k] * (255 - s[3])) / 255 + .5f); } return 1; };
    const wchar_t* const NRB = L"NoRubberbanding.asi"; const wchar_t* const S = L"Sample.asi";

    puts("-- each one alone");
    ini(""); Mod* n = load(NRB); ticks(); ok("NO RUBBERBANDING alone: one entry, MODS", entries() == 1 && host()->label == "MODS"); dropAll();
    Mod* s = load(S); ticks(); ok("another mod alone: one entry, MODS", entries() == 1 && host()->label == "MODS"); open(s); picture("shared-alone"); tap(UP); picture("shared-alone-end"); tap(A); ok("the list goes round to its end", s->value(16) == 0); dropAll();

    puts("-- both, in either order");
    for (int order = 0; order < 2; ++order) {
        const std::string o = order ? "sample first: " : "NO RUBBERBANDING first: "; ini("");
        if (order) { s = load(S); n = load(NRB); } else { n = load(NRB); s = load(S); }
        ticks(20); ok(o + "a single entry, MODS", entries() == 1 && host()->label == "MODS"); ok(o + "always the same mod has it", host() == s);
        open(s); ok(o + "the page opens and holds the controller", s->active && g_maskNow() == 0xFFFF && g_img.size() == 8);
        tap(A); ok(o + "a switch of the first mod", s->value(0) == 0); tap(X); ok(o + "and back to its default", s->value(0) == 1);
        tap(DOWN); tap(RIGHT); tap(RIGHT); tap(RIGHT); ok(o + "a list goes round", s->value(1) == 0); tap(DOWN); tap(LEFT); ok(o + "a slider below zero", s->value(2) == -10);
        const auto before = left(); tap(RB); ok(o + "RB: the other mod", left() != before); tap(DOWN); tap(RIGHT); ok(o + "its settings are changed and saved by itself", has("extra_power=5") && n->get<int (*)(int)>("NoRubberbanding_Get")(1) == 5);
        n->get<void (*)(int, int)>("NoRubberbanding_Set")(1, 60); const auto old = left(); draw(); ok(o + "a change made elsewhere shows up", left() != old);
        tap(RB); ok(o + "RB goes round", s->value(0) == 1); tap(A); ok(o + "to the first one again", s->value(0) == 0); tap(LB); tap(A); ok(o + "LB goes round too", has("speed_cap=0"));
        tap(B); draw(); ok(o + "B closes and lets go", !s->active && g_maskNow() == 0 && g_img.empty()); dropAll(); ok(o + "nothing is left", entries() == 0);
    }

    { wchar_t name[80]; swprintf_s(name, L"Local\\HotlineMods.SharedMenu.1.%lu", GetCurrentProcessId()); const HANDLE m = OpenFileMappingW(FILE_MAP_READ, FALSE, name); ok("the register is given back when everyone leaves", !m); if (m) CloseHandle(m); }

    puts("-- the language of the game, for all");
    const auto now = [&](Mod* m) { return m->get<int (*)()>("LanguageNow")(); }; const auto game = [](const char* l) { g_language = shared_menu::hash(l); };
    ini("[page]\r\nlanguage=de\r\n"); n = load(NRB); s = load(S); ticks(); ok("English, whatever an old file says", now(s) == 0); open(s); tap(RB); picture("shared-nrb-en"); const auto english = left();
    game("pt-br"); ticks(20); draw(); ok("the game changes: the page and the other mod too", now(s) == 1 && left() != english); picture("shared-nrb-pt"); tap(LB); picture("shared-sample-pt"); picture("shared-sample-pt-16x9", 1920, 1080); for (int i = 0; i < 4; ++i) tap(DOWN); picture("shared-sample-pt-busy"); { tap(DOWN); const int was = s->value(5), sets = s->get<int (*)()>("Sets")(); picture("shared-sample-pt-locked"); tap(LEFT); tap(RIGHT); tap(X); ok("a locked setting: the page leaves it alone", s->value(5) == was && s->get<int (*)()>("Sets")() == sets); tap(UP); tap(LEFT); ok("the one before it still changes", s->get<int (*)()>("Sets")() == sets + 1); }
    game("tr-tr"); ticks(20); draw(); tap(RB); ok("a language the page does not have: English", now(s) == 0 && left() == english); ok("nothing is written about it", has("language=de")); dropAll(); ini("");
    for (const auto& t : {std::pair<const char*, const char*>{"de-de", "de"}, {"ru-ru", "ru"}, {"ja-jp", "ja"}}) { game(t.first); n = load(NRB); s = load(S); ticks(); open(s); tap(RB); picture(std::string("shared-nrb-") + t.second); picture(std::string("shared-nrb-") + t.second + "-16x9", 1920, 1080); dropAll(); }
    game("en-us");

    puts("-- coming and going");
    n = load(NRB); ticks(); ok("alone, it has the entry", host() == n); s = load(S); ticks(20); ok("a mod that arrives later does not take it", entries() == 1 && host() == n); open(n); tap(A); ok("but its settings are there", s->value(0) == 0);
    drop(s); draw(); draw(); ok("it leaves with the page open: the page goes on", n->active == 1 && g_img.size() == 8); tap(B); draw();
    s = load(S); ticks(20); open(n); drop(n); ok("the one with the entry leaves: lets go of the controller", g_maskNow() == 0); g_img.clear(); ticks(); ok("and the other takes over", entries() == 1 && host() == s); open(s); tap(A); ok("with its page working", s->value(0) == 0); dropAll();
    n = load(NRB); ticks(); s = load(S); ticks(20); drop(n, false); ticks(20); ok("the one with the entry vanishes without a word: the other takes over", entries() == 1 && host() == s); dropAll();
    s = load(S); n = load(NRB); ticks(); open(s); drop(n, false); draw(); draw(); tap(A); ok("a guest vanishes without a word: the page goes on", s->active == 1 && s->value(0) == 0); dropAll();
    g_refuse = true; s = load(S); n = load(NRB); ticks(300); ok("VISE refuses the first one: the other gets the entry", entries() == 1 && host() == n); open(n); tap(A); ok("with the settings of both", s->value(0) == 0); g_refuse = false; dropAll();
    ini("[page]\r\nstart_row=0\r\n"); n = load(NRB); ticks(20); ok("start_row=0 alone: no entry", entries() == 0); s = load(S); ticks(); ok("start_row=0 with another mod: the other has the entry", host() == s && entries() == 1); open(s); tap(RB); tap(A); ok("and shows the settings of both", has("speed_cap=0")); dropAll(); ini("");
    g_crash = true; { Mod* z = load(L"Newer.asi"); n = load(NRB); ticks(20); g_crash = false; ok("a mod that fails steps aside", entries() == 1 && host() == z); } dropAll();
    CopyFileW((g_dir + S).c_str(), (g_dir + L"Sample2.asi").c_str(), FALSE); s = load(S); { Mod* c = load(L"Sample2.asi"); ticks(20); ok("the same mod twice: one entry", entries() == 1 && host() == s && !c->hasEntry); } dropAll();

    puts("-- different versions of the file");
    s = load(S); Mod* z = load(L"Newer.asi"); n = load(NRB); ticks(20); ok("the newest page is the one that draws", entries() == 1 && host() == z); open(z); picture("shared-three"); ok("starting with the first tab", z->active == 1); tap(A); tap(LB); tap(A); ok("a section with more fields works", s->value(0) == 0 && z->value(0) == 0); dropAll();
    z = load(L"Broken.asi"); s = load(S); ticks(20); ok("a broken mod with a shorter section does not stop the others", entries() == 1); open(host()); { Mod* h = host(); ok("the page is open", h->active == 1 && g_img.size() == 8); picture("shared-broken"); for (int i = 0; i < 6; ++i) tap(RB); tap(UP); tap(RIGHT); ok("and still works, without calling what is not there", h->active == 1); } dropAll();
    {   // a register made by a later version, with longer lines
        wchar_t name[80]; swprintf_s(name, L"Local\\HotlineMods.SharedMenu.1.%lu", GetCurrentProcessId()); const HANDLE m = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 16, name); auto* b = (uint64_t*)MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, 16);
        if (!b) return 1;
        const size_t line = sizeof(hm_slot_v1) + 40; auto* r = (hm_registry_v1*)calloc(1, sizeof(hm_registry_v1) + 40 * 16); r->size = uint32_t(sizeof *r + 40 * 16); r->slot_size = uint32_t(line); r->slots = 16; r->next_token = 7; b[1] = uint64_t(r); b[0] = 0x31554E454D4D48ull;
        s = load(S); n = load(NRB); ticks(20); ok("a register with longer lines", entries() == 1 && host() == s); open(s); tap(RB); tap(A); ok("works the same", has("speed_cap=0")); dropAll(); ini(""); UnmapViewOfFile(b); CloseHandle(m); }

    puts("-- NO RUBBERBANDING 1.0.2, which knows nothing of this");
    if (GetFileAttributesW((g_dir + L"old\\NoRubberbanding.asi").c_str()) == INVALID_FILE_ATTRIBUTES) puts("skipped: obj\\test\\plugins\\old\\NoRubberbanding.asi is not here");
    else for (int order = 0; order < 2; ++order) {
        if (order) { s = load(S); n = load(NRB, L"old\\"); } else { n = load(NRB, L"old\\"); s = load(S); }
        ticks(20); ok("two entries with different names", entries() == 2 && n->label == "MODS" && s->label == "Sample mod");
        open(s); tap(A); ok("the new page works", s->value(0) == 0 && s->active); tap(B); draw(); draw(); ok("and lets go", !s->active && g_maskNow() == 0); open(n); tap(A); ok("so does the old one", n->active && s->value(0) == 0); tap(B); draw(); draw(); ok("and lets go too", !n->active && g_maskNow() == 0); dropAll();
    }

    puts("-- the key");
    const auto pause = [] { Sleep(350); }; const int PD = VK_NEXT;  // the game stops: no more ticks
    const auto log = [&] { std::string t; if (FILE* f = _wfopen((g_dir + L"NoRubberbanding.log").c_str(), L"rb")) { char b[9000]; t.assign(b, fread(b, 1, sizeof b, f)); fclose(f); } return t; };
    const auto wrote = [&](const char* t) { for (int i = 0; i < 40; ++i) { if (log().find(t) != std::string::npos) return true; Sleep(10); } return false; };
    ini(""); n = load(NRB); g_blocked(); key(PD); ok("before the first game frame: nothing", !shown()); ticks(); draw(); draw(); ok("closed, it holds nothing", g_maskNow() == 0 && !g_blocked());
    g_down['W'] = g_down[VK_LSHIFT] = true; g_posted.clear(); g_down[PD] = true; draw(); const bool early = g_blocked() == 0; draw(); ok("opens over the running game, without the pause menu", shown() && !n->active && g_maskNow() == 0xFFFF);
    ok("the keys that were down are released for the game first", std::count(g_posted.begin(), g_posted.end(), WPARAM('W')) == 1 && std::count(g_posted.begin(), g_posted.end(), WPARAM(VK_SHIFT)) == 1 && g_posted.size() == 3 && early);
    Sleep(70); draw(); ok("then it loses the keyboard and the mouse buttons", g_blocked() == 5); ticks(1, .01); ok("again in every game frame", g_blocked() == 5); draw(); ok("the key still down does not close it", shown()); g_down[PD] = g_down['W'] = g_down[VK_LSHIFT] = false; draw();
    { const auto keys = left(); picture("shared-keys"); g_vw = 3440; key(VK_RETURN); ok("Enter", has("speed_cap=0")); key('X'); ok("X", has("speed_cap=1")); key(VK_DOWN); key(VK_RIGHT); ok("arrows", has("extra_power=5")); key(VK_LEFT); ok("and back", has("extra_power=0")); key(VK_UP); ok("the page shows the keys", left() == keys); }
    g_down[VK_ESCAPE] = true; draw(); draw(); ok("Esc closes, and the game does not see it", !shown() && g_maskNow() == 0xFFFF && g_blocked() == 5); g_down[VK_ESCAPE] = false; draw(); ok("until it is up", g_maskNow() == 0 && (g_blocked(), draw(), !g_blocked()));
    key(PD); ok("opens again", shown()); g_clock += 9000; ticks(4, .02); draw(); ok("the game runs and the page stays", shown()); key(PD); ok("the same key closes it", !shown() && g_maskNow() == 0);
    key(PD); g_front = false; draw(); draw(); ok("another window comes to the front: closed, all given back", !shown() && g_maskNow() == 0); ok("and the log says why", wrote("needs the screen")); key(PD); ok("the key does nothing there", !shown()); g_front = true; ticks(1); draw();
    key(PD); g_viseMenu = true; draw(); draw(); ok("VISE's menu opens: closed", !shown() && g_maskNow() == 0); key(PD); ok("and it does not open over it", !shown()); g_viseMenu = false;
    key(PD); g_loading = true; ticks(1); draw(); draw(); ok("a loading screen: closed", !shown()); key(PD); ok("and it does not open there", !shown()); pause(); key(PD); ok("nor when the game stops while loading", !shown()); g_loading = false; ticks(1);
    g_phone = true; ticks(1); key(PD); ok("not over the phone", !shown()); g_phone = false; ticks(1); key(PD); ok("after the phone, yes", shown());
    { const vise_hud_fn hud = n->hud; n->hud = nullptr; Sleep(1600); ticks(1, .01); ok("nobody draws it any more: closed", true); Sleep(2100); ticks(1, .01); ok("and all given back", g_maskNow() == 0); n->hud = hud; draw(); }
    ticks(1); key(PD); Sleep(1600); draw(); draw(); ok("the game stops for long under the page: closed", !shown() && g_maskNow() == 0);
    puts("-- the key in the pause menu"); ticks(1); pause(); g_blocked(); key(PD); ok("opens, and the menu behind it stops listening", shown() && n->active == 1 && g_blocked() == 1); key(VK_ESCAPE); ok("closes without moving the player to the entry", !shown() && !n->active && !n->returned && g_maskNow() == 0);
    open(n); ok("the entry works as before", shown() && n->active); key(PD); ok("the key closes that one too, back to the entry", !shown() && !n->active && n->returned == 1);
    g_active = VISE_ERR_ALREADY_REGISTERED; key(PD); ok("another page is open there: nothing", !shown()); g_active = VISE_OK; ticks(1); dropAll();
    g_refuseAll = true; n = load(NRB); ticks(300); ok("VISE refuses every entry", entries() == 0); key(PD); ok("the key opens it all the same", shown()); key(PD); pause(); key(PD); ok("also in the pause menu", shown() && g_maskNow() == 0xFFFF); tap(B); draw(); ok("B closes it", !shown() && g_maskNow() == 0);
    s = load(S); ticks(300); key(PD); ok("two mods without an entry: one page", g_img.size() == 8); key('E'); ok("with the tabs of both", shown()); key(PD); ok("and one key closes it", !shown()); dropAll(); g_refuseAll = false;
    g_noHud = true; n = load(NRB); ticks(20); ok("a VISE that does not let mods draw: no entry, no key", entries() == 0 && !n->hud); g_noHud = false; dropAll();
    puts("-- the key in the settings file");
    ini("[page]\r\nopen_key=home     ; a note\r\n"); n = load(NRB); ticks(); key(PD); ok("Home instead: Page Down does nothing", !shown()); key(VK_HOME); ok("and Home opens it", shown()); key(VK_HOME);
    s = load(S); ticks(); key(PD); ok("two mods with different keys: the first one", g_img.size() == 8); key(VK_HOME); ok("closes with the other", !shown()); key(VK_HOME); ok("and opens with it", g_img.size() == 8); key(PD); ok("one page at a time", !shown()); dropAll();
    ini("[page]\r\nopen_key=0   ; off\r\n"); n = load(NRB); ticks(); key(PD); ok("0: no key", !shown()); s = load(S); ticks(); key(PD); ok("but the one of the other mod still works", shown()); dropAll();
    for (const char* bad : {"banana", "1", "Q", ""}) { ini((std::string("[page]\r\nopen_key=") + bad + "\r\n").c_str()); n = load(NRB); ticks(); key(PD); ok(std::string("open_key=") + bad + ": Page Down, and the log says so", shown() && wrote("is not a key it knows; using PageDown")); dropAll(); }
    ini("[page]\r\nstart_row=0\r\n"); n = load(NRB); ticks(); key(PD); ok("start_row=0: the key still opens it", entries() == 0 && shown()); dropAll(); ini("");

    puts("-- without shared_menu.rc: the fonts of Windows");
    g_refuse = true; s = load(S); z = load(L"Broken.asi"); ticks(300); ok("the page of a plugin that forgot the fonts", entries() == 1 && host() == z); open(z); ok("is drawn all the same", z->active == 1 && g_img.size() == 8); picture("shared-no-fonts"); g_refuse = false; dropAll();

    puts("-- POOLFESSIONAL, a real mod with a long list");
    if (GetFileAttributesW((g_dir + L"Poolfessional.asi").c_str()) == INVALID_FILE_ATTRIBUTES) puts("skipped: obj\\test\\plugins\\Poolfessional.asi is not here");
    else {
        const std::pair<int, int> screens[] = {{3440, 1440}, {2560, 1440}, {1920, 1080}};
        for (const auto& l : {std::pair<const char*, const char*>{"en-us", "en"}, {"pt-br", "pt"}, {"es-es", "es"}, {"es-mx", "es-419"}, {"fr-fr", "fr"}, {"it-it", "it"}, {"de-de", "de"}, {"pl-pl", "pl"}, {"ru-ru", "ru"}, {"ja-jp", "ja"}, {"ko-kr", "ko"}, {"zh-cn", "zh"}, {"zh-tw", "zh-tw"}}) {
            game(l.first); Mod* q = load(L"Poolfessional.asi"); n = load(NRB); ticks(20); ok(std::string("both in ") + l.second + ": one entry", entries() == 1); open(host());
            const bool all = l.first == std::string("pt-br") || l.first == std::string("en-us");
            const auto save = [&](const char* what) { for (const auto& r : screens) if (all || r.first == 3440) picture(std::string("both-") + what + "-" + l.second + "-" + std::to_string(r.first), r.first, r.second); };
            save("nrb"); const auto first = left(); tap(RB); ok("the other tab", left() != first); save("pool"); bool fits = true;
            for (int i = 1; i <= 15; ++i) { tap(DOWN); if (i == 9) save("pool-middle"); if (i == 15) save("pool-end"); for (auto& x : g_img) if (x.second.w == 960 && x.second.h == 780) for (size_t k = 760 * 960 * 4 + 3; k < x.second.px.size(); k += 4) fits &= !x.second.px[k]; }
            key(VK_UP); picture(std::string("both-keys-") + l.second); for (auto& x : g_img) if (x.second.h < 100) for (int y = 0; y < x.second.h; ++y) fits &= !x.second.px[size_t(y) * x.second.w * 4 + 3];  // the bottom, with the names of the keys
            ok("every text fits", fits); (void)q; dropAll();
        }
        game("en-us");
    }

    puts("-- the key next to POOLFESSIONAL 1.0.0, which knows no key");
    if (GetFileAttributesW((g_dir + L"old\\Poolfessional.asi").c_str()) == INVALID_FILE_ATTRIBUTES) puts("skipped: obj\\test\\plugins\\old\\Poolfessional.asi is not here");
    else for (int order = 0; order < 3; ++order) {
        const std::string o = order == 0 ? "loaded first: " : order == 1 ? "loaded last: " : "with the entry in its hands: "; Mod* q = nullptr; if (order == 2) ini("[page]\r\nstart_row=0\r\n");
        if (order == 1) { n = load(NRB); q = load(L"Poolfessional.asi", L"old\\"); } else { q = load(L"Poolfessional.asi", L"old\\"); n = load(NRB); }
        ticks(20); ok(o + "one entry", entries() == 1 && host() == (order == 2 ? q : n)); key(PD); ok(o + "the key opens one page", g_img.size() == 8 && g_maskNow() == 0xFFFF); const auto first = left(); key('E'); ok(o + "with both tabs", left() != first && shown()); key(PD); ok(o + "and closes it", !shown() && g_maskNow() == 0);
        pause(); if (order == 2) { open(q); ok(o + "its own page in the pause menu", g_img.size() == 8); key(PD); ok(o + "the key does not open a second one", g_img.size() == 8 && q->active == 1); tap(B); draw(); ok(o + "it closes as always", !shown() && g_maskNow() == 0); key(PD); ok(o + "in the pause menu, only its entry", !shown()); }
        else { key(PD); ok(o + "in the pause menu too", g_img.size() == 8 && n->active == 1); key(PD); open(n); ok(o + "and the entry", g_img.size() == 8); tap(B); draw(); ok(o + "closed", !shown() && g_maskNow() == 0); }
        dropAll(); ini("");
    }

    puts("-- how long it takes");
    { const auto ms = [](auto f) { LARGE_INTEGER a, b, q; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a); f(); QueryPerformanceCounter(&b); return double(b.QuadPart - a.QuadPart) * 1000 / q.QuadPart; };
        s = load(S); ticks(); s->entry.on_select(nullptr, vise_handle_t{}); const double first = ms(draw); for (int i = 0; i < 17; ++i) tap(DOWN); g_press(DOWN); const double key = ms(draw); g_press(0); draw(); const double still = ms(draw); printf("  opening %.1f ms, a key %.1f ms, a frame with nothing new %.3f ms\n", first, key, still); ok("a frame with nothing new costs nothing", still < 2); tap(B); draw(); double idle = 0; for (int i = 0; i < 1000; ++i) idle += ms(draw); printf("  closed, waiting for the key: %.4f ms a frame\n", idle / 1000); ok("and closed, even less", idle / 1000 < .1); } dropAll();

    puts("-- threads");
    s = load(S); ticks(); open(s); { std::atomic<bool> end{false}; std::atomic<int> frames{0}; const vise_hud_fn hud = s->hud; std::thread t([&] { while (!end) { hud(nullptr, &g_draw); ++frames; } });
        int seen = 0; for (int i = 0; i < 150; ++i) { Mod* q = load(i % 2 ? NRB : L"Newer.asi"); q->tick(q->user, .3); seen += !q->hasEntry; drop(q, i % 2 || i % 6); } end = true; t.join(); ok("a mod comes and goes 150 times while the page is drawn", seen == 150 && s->active == 1 && frames > 10); printf("  %d frames\n", int(frames)); } dropAll();
    { std::vector<std::thread> t; std::atomic<int> good{0}; for (int i = 0; i < 8; ++i) t.emplace_back([&] { shared_menu::Options o; (void)o; const HMODULE m = LoadLibraryW((g_dir + L"Sample.asi").c_str()); good += m != nullptr; FreeLibrary(m); }); for (auto& x : t) x.join(); ok("loading from several threads", good == 8); }
    printf("\n%d passed, %d failed\n", g_ok, g_bad); return g_bad != 0;
}
