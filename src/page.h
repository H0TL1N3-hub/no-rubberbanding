// The MODS page in the pause (Start) menu. The entry in the list is VISE's own pause API; the page is drawn here, with the fonts of Windows,
// so every script (Cyrillic, Japanese, Korean, Chinese) shows up whatever language the game runs in. While the game is paused VISE does not call the
// script tick, so everything here runs in the overlay's draw callback and never calls a native.
#pragma once
#include "languages.h"
#include "race.h"
namespace page {
using lang::Text;
std::atomic<int> g_version{0};      // changes with every value: the page is drawn again

// ---- rows ----
enum Kind { TOGGLE, SLIDER, LIST };
struct Item { Kind kind; Text name, help; int lo, hi, step, def; };
const Item kItems[] = {{TOGGLE, lang::CAP, lang::CAP_HELP, 0, 1, 1, 1}, {SLIDER, lang::EXTRA, lang::EXTRA_HELP, 0, 100, 5, 0}, {SLIDER, lang::WAIT, lang::WAIT_HELP, 0, 100, 5, 10}, {LIST, lang::LANGUAGE, lang::LANGUAGE_HELP, 0, lang::COUNT, 1, 0}};
constexpr int ITEMS = 4;
int value(int i) { return i == 0 ? race::g_cap.load() : i == 1 ? race::g_extra.load() : i == 2 ? race::g_wait.load() : lang::g_choice.load(); }
void setValue(int i, int v) {
    if (v == value(i)) return;
    if (i == 0) { race::g_cap = v; core::writeInt(L"race", L"speed_cap", v); }
    else if (i == 1) { race::g_extra = v; core::writeInt(L"race", L"extra_power", v); }
    else if (i == 2) { race::g_wait = v; core::writeInt(L"race", L"wait_for_you", v); }
    else lang::choose(v);
    ++g_version;
}
bool busy(int i) { return i == 0 ? race::g_speed == race::OTHER_MOD : (i == 1 || i == 2) && race::g_elastic == race::OTHER_MOD; }
std::wstring shown(int i, int v) {
    if (kItems[i].kind == TOGGLE) return lang::text(v ? lang::YES : lang::NO);
    if (kItems[i].kind == LIST) return v ? lang::kText[v - 1][lang::NAME] : lang::text(lang::AUTO);
    return std::to_wstring(v);
}

// ---- text, through GDI ----
enum Style { TITLE, GROUP, BODY, FOOT, BUTTON, STYLES };
enum Face { LATIN, JAPANESE, KOREAN, SIMPLIFIED, TRADITIONAL, FACES };  // the same character is drawn differently in each Asian language
int faceOf(const std::wstring& s, int language) {
    if (std::none_of(s.begin(), s.end(), [](wchar_t c) { return c >= 0x2E80 || (c >= 0x1100 && c < 0x1200); })) return LATIN;
    return language == lang::JA ? JAPANESE : language == lang::KO ? KOREAN : language == lang::ZH_TW ? TRADITIONAL : SIMPLIFIED;
}
struct Pen {  // draws one string as a coverage mask
    HDC dc = nullptr; HBITMAP bmp = nullptr; HGDIOBJ old = nullptr; uint32_t* px = nullptr; HFONT fonts[STYLES][FACES] = {}; int language = 0;
    static constexpr int W = 1280, H = 460;
    bool open() {
        if (dc) return px != nullptr;
        dc = CreateCompatibleDC(nullptr);
        if (!dc) return false;
        BITMAPINFO b{}; b.bmiHeader = {sizeof b.bmiHeader, W, -H, 1, 32, BI_RGB};
        void* p = nullptr; bmp = CreateDIBSection(dc, &b, DIB_RGB_COLORS, &p, nullptr, 0);
        if (!bmp) return false;
        px = static_cast<uint32_t*>(p); old = SelectObject(dc, bmp);
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
        return true;
    }
    void close() {
        if (!dc) return;
        if (old) SelectObject(dc, old);
        SelectObject(dc, GetStockObject(SYSTEM_FONT));
        for (auto& s : fonts) for (auto& f : s) { if (f) DeleteObject(f); f = nullptr; }
        if (bmp) DeleteObject(bmp);
        DeleteDC(dc); dc = nullptr; bmp = nullptr; old = nullptr; px = nullptr;
    }
    void font(Style s, const std::wstring& t) {
        static const int size[STYLES] = {66, 38, 34, 28, 26}, weight[STYLES] = {700, 700, 600, 700, 700};
        static const wchar_t* const face[FACES] = {L"Segoe UI", L"Yu Gothic UI", L"Malgun Gothic", L"Microsoft YaHei UI", L"Microsoft JhengHei UI"};
        const int k = faceOf(t, language); HFONT& f = fonts[s][k];
        if (!f) f = CreateFontW(-size[s], 0, 0, 0, weight[s], 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face[k]);
        SelectObject(dc, f);
    }
    UINT wrapping() const { return DT_WORDBREAK | (language == lang::KO ? DT_NOFULLWIDTHCHARBREAK : 0); }  // Korean lines break between words
    SIZE measure(Style s, const std::wstring& t, int wrap = 0) {
        font(s, t); RECT r{0, 0, wrap ? wrap : W, H};
        DrawTextW(dc, t.c_str(), int(t.size()), &r, DT_CALCRECT | DT_NOPREFIX | (wrap ? wrapping() : DT_SINGLELINE));
        return {r.right, r.bottom};
    }
    SIZE draw(Style s, const std::wstring& t, UINT flags, int width) {  // left in px, at (0, 0)
        font(s, t); memset(px, 0, size_t(W) * H * 4);
        RECT r{0, 0, width, H}; DrawTextW(dc, t.c_str(), int(t.size()), &r, DT_NOPREFIX | flags); GdiFlush();
        return {std::min(width, W), H};
    }
} g_pen;

// ---- shapes: everything is measured on a 1440 line screen ----
using Color = const uint8_t[3];
Color WHITE = {248, 248, 250}, PINK = {255, 139, 177}, DARK = {30, 28, 42}, LIGHT = {228, 222, 234}, SNOW = {249, 249, 249}, LILAC = {190, 176, 198}, AMBER = {255, 205, 120};
void blendPixel(uint8_t* p, const uint8_t* c, int a) {
    const int back = p[3] * (255 - a) / 255, t = a + back;
    if (!t) return;
    for (int k = 0; k < 3; ++k) p[k] = uint8_t((c[k] * a + p[k] * back) / t);
    p[3] = uint8_t(t);
}
struct Sheet {  // one transparent image
    int w, h; std::vector<uint8_t> px;
    Sheet(int width, int height) : w(width), h(height) {}
    void clear() { px.assign(size_t(w) * h * 4, 0); }
    void dot(int x, int y, Color& c, int a) { if (a > 0 && x >= 0 && y >= 0 && x < w && y < h) blendPixel(&px[(size_t(y) * w + x) * 4], c, std::min(a, 255)); }
    template <class F> void shape(float x0, float y0, float x1, float y1, Color& c, int a, F inside) {
        for (int y = int(std::floor(y0)); y < std::ceil(y1); ++y) for (int x = int(std::floor(x0)); x < std::ceil(x1); ++x) {
            int n = 0; for (int k = 0; k < 16; ++k) n += inside(x + (k % 4 + .5f) / 4, y + (k / 4 + .5f) / 4);
            if (n) dot(x, y, c, a * n / 16);
        }
    }
    void box(float x0, float y0, float x1, float y1, float r, Color& c, int a = 255) {
        shape(x0, y0, x1, y1, c, a, [=](float x, float y) { const float dx = std::max({x0 + r - x, x - x1 + r, 0.f}), dy = std::max({y0 + r - y, y - y1 + r, 0.f}); return x >= x0 && x <= x1 && y >= y0 && y <= y1 && dx * dx + dy * dy <= r * r; });
    }
    void framed(float x0, float y0, float x1, float y1, float r, Color& in, Color& out) { box(x0, y0, x1, y1, r, out); box(x0 + 2, y0 + 2, x1 - 2, y1 - 2, std::max(0.f, r - 2), in); }
    void arrow(float tip, float y, float len, float half, Color& c) {
        const float t = tip - len; shape(std::min(tip, t), y - half, std::max(tip, t), y + half, c, 255, [=](float px_, float py) { const float k = (px_ - t) / len; return k >= 0 && k <= 1 && std::fabs(py - y) <= half * (1 - k); });
    }
    // align: 0 = starts at x, 1 = centred on x, 2 = ends at x. y is the middle of a line, or the top when it wraps. Returns the height.
    int text(Style s, const std::wstring& t, float x, int y, int align, Color& c, int limit = 1200, bool wrap = false) {
        const SIZE m = g_pen.measure(s, t, wrap ? limit : 0);
        const int tw = std::min<int>(wrap ? limit : m.cx + 2, std::min(limit, Pen::W)), th = std::min<int>(m.cy, Pen::H);
        g_pen.draw(s, t, wrap ? g_pen.wrapping() : DT_SINGLELINE | DT_END_ELLIPSIS, tw);
        const int left = int(std::lround(x - (align == 1 ? tw / 2.f : align == 2 ? tw : 0)));
        const int top = wrap ? y : y - th / 2;
        for (int j = 0; j < th; ++j) for (int i = 0; i < tw; ++i)
            if (const int a = g_pen.px[j * Pen::W + i] >> 8 & 255; a && left + i >= 0 && left + i < w && top + j >= 0 && top + j < h) blendPixel(&px[(size_t(top + j) * w + left + i) * 4], c, a);
        return th;
    }
    int width(Style s, const std::wstring& t) { return g_pen.measure(s, t).cx; }
};
constexpr int LEFT_X = 36, LEFT_Y = 40, RIGHT_X = 1000, RIGHT_Y = 236, FOOT_X = 960, FOOT_Y = 1350;  // RIGHT_X and FOOT_X: from the right edge
constexpr float NARROWEST = 2300;                                                                       // both columns fit from this width on
Sheet g_left(1264, 720), g_right(960, 640), g_foot(920, 64);
int g_selected = 0;

void drawRow(Sheet& t, int i, int y, bool on) {
    const Item& it = kItems[i]; const int v = value(i), m = y + 45; const float f = float(m); Color& c = on ? DARK : LIGHT;
    if (on) for (int x = 8; x < 1256; ++x) { const float k = std::clamp(((x - 8) / 1248.f - .5f) / .45f, 0.f, 1.f); for (int j = 0; j < 90; ++j) t.dot(x, y + j, SNOW, int(255 - 150 * k)); }
    else for (int x = 8; x < 1204; ++x) for (int j = 89; j < 91; ++j) t.dot(x, y + j, WHITE, int(60 * (1 - (x - 8) / 1200.f)));
    float end = 830;
    if (it.kind == TOGGLE) {
        t.text(BODY, shown(i, v), 1092, m, 2, c);
        t.framed(1130, f - 20, 1212, f + 20, 20, v ? PINK : LILAC, DARK);
        const float q = v ? 1191.f : 1151.f; t.framed(q - 14, f - 14, q + 14, f + 14, 14, WHITE, DARK); end = 960;
    } else if (it.kind == SLIDER) {
        const float q = 858 + 241 * float(v - it.lo) / (it.hi - it.lo);
        t.framed(858, f - 8, 1099, f + 8, 0, LILAC, DARK);
        if (q > 861) t.framed(858, f - 8, q, f + 8, 0, PINK, DARK);
        t.framed(q - 4, f - 13, q + 4, f + 13, 0, PINK, DARK);
        t.text(BODY, shown(i, v), 1168, m, 1, c);
    } else {
        const int mine = g_pen.language; if (v) g_pen.language = v - 1;  // each language in its own letters
        const std::wstring s = shown(i, v); const int w = t.width(BODY, s);
        t.text(BODY, s, 1180, m, 2, c); t.arrow(1212, f, 12, 10, c); t.arrow(1180.f - w - 32, f, -12, 10, c);
        g_pen.language = mine; end = 1180.f - w - 60;
    }
    t.text(BODY, lang::text(it.name), 30, m, 0, c, int(end) - 30);
}
void drawSheets() {
    g_pen.language = lang::current();
    g_left.clear(); g_right.clear(); g_foot.clear();
    g_left.text(TITLE, L"MODS", 8, 44, 0, WHITE);
    g_left.text(GROUP, L"NO RUBBERBANDING", 8, 236, 0, WHITE);
    for (int i = 0; i < ITEMS; ++i) drawRow(g_left, i, 278 + i * 91, i == g_selected);
    const Item& it = kItems[g_selected];
    g_right.text(GROUP, lang::text(it.name), 14, 40, 0, WHITE, 930);
    for (int x = 12; x < 940; ++x) for (int j = 78; j < 81; ++j) g_right.dot(x, j, PINK, int(255 * (1 - (x - 12) / 930.f)));
    int y = 112;
    y += g_right.text(BODY, lang::text(it.help), 14, y, 0, LIGHT, 740, true) + 26;
    y += g_right.text(BODY, lang::text(lang::DEFAULT) + shown(g_selected, it.def), 14, y, 0, LILAC, 740, true) + 26;
    if (busy(g_selected)) g_right.text(BODY, lang::text(lang::BUSY), 14, y, 0, AMBER, 740, true);
    float x = 906;
    for (const auto& b : {std::pair<const wchar_t*, const wchar_t*>{lang::text(lang::BACK), L"B"}, {lang::text(lang::RESTORE), L"X"}}) {
        g_foot.box(x - 38, 13, x, 51, 19, WHITE); g_foot.text(BUTTON, b.second, x - 19, 32, 1, DARK);
        g_foot.text(FOOT, b.first, x - 50, 32, 2, WHITE); x -= 86 + g_foot.width(FOOT, b.first);
    }
}
void drawBackground(std::vector<uint8_t>& p, int w, int h) {  // a dusk sky, made here: no picture from the game
    p.resize(size_t(w) * h * 4);
    static const float stops[4][4] = {{0, 26, 20, 48}, {.45f, 74, 38, 92}, {.8f, 150, 62, 104}, {1, 92, 40, 84}};
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const float u = float(x) / w, v = float(y) / h, k = std::clamp(v * .8f + u * .2f, 0.f, 1.f);
        int s = 0; while (s < 2 && k > stops[s + 1][0]) ++s;
        const float q = (k - stops[s][0]) / (stops[s + 1][0] - stops[s][0]);
        const float glow = std::max(0.f, 1 - std::hypot((u - .82f) * 1.6f, v - .78f) / .55f), shade = 1 - .35f * std::max(0.f, 1 - u * 1.6f);
        const float add[3] = {70, 40, 24}; const int noise = int((uint32_t(x * 7349 + y * 9151) * 2654435761u) >> 30) - 1;  // hides the steps of the gradient
        for (int c = 0; c < 3; ++c) p[(size_t(y) * w + x) * 4 + c] = uint8_t(std::clamp((stops[s][c + 1] + (stops[s + 1][c + 1] - stops[s][c + 1]) * q + add[c] * glow * glow) * shade + noise, 0.f, 255.f));
        p[(size_t(y) * w + x) * 4 + 3] = 255;
    }
}

// ---- images on the graphics card: made when the page opens, given back when it closes ----
enum { LEFT_A, LEFT_B, RIGHT, FOOTER, BACKGROUND, IMAGES };
uint32_t g_image[IMAGES] = {};
bool g_noBackground = false;
int g_drawn = -1, g_failures = 0;
bool send(const vise_draw_api_v1* d, int n, const uint8_t* px, int w, int h, int stride) {
    if (!g_image[n] && !(g_image[n] = d->create_canvas(d->ctx, w, h))) return false;
    return d->update_canvas(d->ctx, g_image[n], px, (size_t(h - 1) * stride + w) * 4, stride * 4) > 0;
}
void giveBack(const vise_draw_api_v1* d) {
    for (auto& i : g_image) { if (i && d->destroy_canvas) d->destroy_canvas(d->ctx, i); i = 0; }
    g_noBackground = false; g_pen.close();
}
bool paint(const vise_draw_api_v1* d) {
    const float vw = d->viewport_width, vh = d->viewport_height, e = std::min(vh / 1440, vw / NARROWEST);
    if (!g_pen.open()) return false;
    if (const int v = g_version; v != g_drawn) {
        drawSheets();
        const int half = g_left.w / 2;
        if (!send(d, LEFT_A, g_left.px.data(), half, g_left.h, g_left.w) || !send(d, LEFT_B, g_left.px.data() + half * 4, half, g_left.h, g_left.w) ||
            !send(d, RIGHT, g_right.px.data(), g_right.w, g_right.h, g_right.w) || !send(d, FOOTER, g_foot.px.data(), g_foot.w, g_foot.h, g_foot.w)) return false;
        g_drawn = v;
    }
    if (!g_image[BACKGROUND] && !g_noBackground) { std::vector<uint8_t> p; drawBackground(p, 512, 288); g_noBackground = !send(d, BACKGROUND, p.data(), 512, 288, 512); }
    const auto put = [&](int n, float x, float y, float w, float h) { return g_image[n] && d->draw_canvas(d->ctx, g_image[n], std::round(x), std::round(y), w, h, 1, 1, 1, 1) > 0; };
    if (!put(BACKGROUND, 0, 0, vw, vh) && d->draw_rect) d->draw_rect(d->ctx, 0, 0, vw, vh, .26f, .14f, .32f, 1, 0);
    const float half = g_left.w / 2 * e, lx = std::round(LEFT_X * e);
    bool ok = put(LEFT_A, lx, LEFT_Y * e, half, g_left.h * e) & put(LEFT_B, lx + half, LEFT_Y * e, half, g_left.h * e);
    ok &= put(RIGHT, vw - RIGHT_X * e, RIGHT_Y * e, g_right.w * e, g_right.h * e);
    ok &= put(FOOTER, vw - FOOT_X * e, vh - (1440 - FOOT_Y) * e, g_foot.w * e, g_foot.h * e);
    return ok;
}

// ---- controller and keyboard ----
struct Pad { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };  // XINPUT_STATE
DWORD(WINAPI* g_raw)(DWORD, Pad*) = nullptr;       // VISE's xinput: the pad as it is
void(WINAPI* g_mask)(WORD) = nullptr;              // and what the game sees of it
void (*g_blockKeys)(uint32_t) = nullptr;           // ViceHook, when present
bool g_holding = false;
void findInput() {
    wchar_t p[MAX_PATH]{}; const DWORD n = GetModuleFileNameW(nullptr, p, MAX_PATH);
    wchar_t* const s = n && n < MAX_PATH - 20 ? wcsrchr(p, L'\\') : nullptr;
    if (s) { wcscpy_s(s + 1, 16, L"xinput1_4.dll");
        if (const HMODULE m = GetModuleHandleW(p)) { g_raw = reinterpret_cast<decltype(g_raw)>(GetProcAddress(m, "vise_xinput_get_raw_state")); g_mask = reinterpret_cast<decltype(g_mask)>(GetProcAddress(m, "vise_xinput_set_compat_suppress_mask")); } }
    if (const HMODULE v = GetModuleHandleW(L"ViceHook.dll")) g_blockKeys = reinterpret_cast<decltype(g_blockKeys)>(GetProcAddress(v, "blockGameInput"));
    if (!g_raw || !g_mask) { g_raw = nullptr; g_mask = nullptr; core::log("page: VISE's controller functions were not found; the page answers to the keyboard only"); }
}
void hold() { g_holding = true; if (g_mask) g_mask(0xFFFF); if (g_blockKeys) g_blockKeys(1); }
void letGo() { if (!g_holding) return; g_holding = false; if (g_mask) g_mask(0); }
enum : uint32_t { UP = 1, DOWN = 2, LEFT = 4, RIGHTWARD = 8, KEY_A = 0x1000, KEY_B = 0x2000, KEY_X = 0x4000, NOTHING = 0xFFFFFFFF };
Pad pad() { Pad c{}; for (DWORD i = 0; g_raw && i < 4; ++i) { if (g_raw(i, &c) == 0) return c; c = {}; } return c; }
uint32_t pressed() {
    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    int32_t menu = 0;
    if (pid != GetCurrentProcessId() || (core::g_host->is_menu_open(core::g_host->ctx, &menu) == VISE_OK && menu)) return NOTHING;
    const Pad c = pad(); uint32_t b = c.buttons & 0xF00F;
    if (c.ly > 16000) b |= UP; if (c.ly < -16000) b |= DOWN; if (c.lx < -16000) b |= LEFT; if (c.lx > 16000) b |= RIGHTWARD;
    const struct { int key; uint32_t b; } keys[] = {{VK_UP, UP}, {VK_DOWN, DOWN}, {VK_LEFT, LEFT}, {VK_RIGHT, RIGHTWARD}, {VK_RETURN, KEY_A}, {VK_ESCAPE, KEY_B}, {VK_BACK, KEY_B}, {'X', KEY_X}};
    for (const auto& k : keys) if (GetAsyncKeyState(k.key) & 0x8000) b |= k.b;
    return b;
}

// ---- open and close ----
vise_handle_t g_entry{}, g_hud{};
bool g_hasEntry = false, g_hasHud = false, g_canPause = false;
std::atomic<bool> g_open{false};
std::atomic<ULONGLONG> g_closing{0}, g_seen{0};
std::atomic<int> g_clock{-1};
uint32_t g_keys = 0, g_moving = 0; ULONGLONG g_repeat = 0;
void close() {
    if (!g_open.exchange(false)) return;
    g_closing = GetTickCount64();
    const auto* h = core::g_host;
    if (h->return_to_pause_entry(h->ctx, g_entry) != VISE_OK) h->set_pause_page_active(h->ctx, g_entry, 0);
}
int32_t VISE_CALL onSelect(void*, vise_handle_t entry) {
    if (g_open) return 1;
    const auto s = core::g_host->set_pause_page_active(core::g_host->ctx, entry, 1);
    if (s != VISE_OK) { core::log("page: VISE did not open it (%d)", int(s)); return 1; }
    g_seen = GetTickCount64(); g_clock = -1; g_closing = 0; g_keys = NOTHING; g_moving = 0; g_failures = 0; g_drawn = -1;
    g_open = true;
    return 1;
}
int32_t VISE_CALL onCommand(void*, vise_handle_t, const vise_pause_command_v1*) { return g_open || g_closing; }  // while open, nothing reaches the game's menu
void step(int i, int d) {
    const Item& it = kItems[i]; const int v = value(i);
    if (it.kind == SLIDER) setValue(i, std::clamp(v + d * it.step, it.lo, it.hi));
    else setValue(i, (v + d + it.hi + 1) % (it.hi + 1));
}
void input() {
    const uint32_t b = pressed(), fresh = b & ~g_keys; const ULONGLONG t = GetTickCount64();
    g_keys = b;
    if (b == NOTHING) { g_moving = 0; return; }
    uint32_t go = fresh & UP ? UP : fresh & DOWN ? DOWN : fresh & LEFT ? LEFT : fresh & RIGHTWARD ? RIGHTWARD : 0;
    if (go) { g_moving = go; g_repeat = t + 400; }
    else if (g_moving && b & g_moving) { if (t >= g_repeat) { go = g_moving; g_repeat = t + 90; } }
    else g_moving = 0;
    if (fresh & KEY_B) return close();
    const Item& it = kItems[g_selected];
    if (go & (UP | DOWN)) { g_selected = (g_selected + (go == DOWN ? 1 : ITEMS - 1)) % ITEMS; ++g_version; }
    else if (go) { if (it.kind == SLIDER || fresh & go) step(g_selected, go == RIGHTWARD ? 1 : -1); }
    else if (fresh & KEY_X) setValue(g_selected, it.def);
    else if (fresh & KEY_A && it.kind != SLIDER) step(g_selected, 1);
}
void frame(const vise_draw_api_v1* d) {
    g_seen = GetTickCount64();
    hold(); input();
    if (!g_open) return;
    if (paint(d)) g_failures = 0;
    else if (++g_failures > 60) { core::log("page: it cannot be drawn; closed"); close(); }  // never keep the controller without a page on screen
}
bool frameSafely(const vise_draw_api_v1* d) { __try { frame(d); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void VISE_CALL onDraw(void*, const vise_draw_api_v1* d) {
    if (g_open) {
        if (d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas || !d->update_canvas || !d->draw_canvas) { core::log("page: this VISE cannot draw it"); close(); }
        else if (!frameSafely(d)) { core::log("page: error while drawing; closed"); close(); }
        if (g_open) return;
    }
    if (g_closing) {  // the B that closed the page must not reach the game
        if (!(pad().buttons) || GetTickCount64() - g_closing > 1500) { g_closing = 0; letGo(); }
        else hold();
    } else if (g_holding) letGo();
    if (g_image[0] || g_image[BACKGROUND]) giveBack(d);
}

void start() {
    const auto* h = core::g_host;
    g_canPause = h->abi_minor >= 10 && h->size >= offsetof(vise_host_api_v1, return_to_pause_entry) + sizeof(void*) && h->register_pause_entry && h->unregister_pause_entry && h->set_pause_page_active && h->return_to_pause_entry && h->register_hud && h->unregister_hud;
    if (!g_canPause) { core::log("page: this VISE has no pause pages; use NoRubberbanding.ini"); return; }
    g_hasHud = h->register_hud(h->ctx, onDraw, nullptr, &g_hud) == VISE_OK;
}
void addEntry() {
    findInput();
    std::wstring w = core::readText(L"page", L"menu_label", L"");
    if (w.empty()) w = GetModuleHandleW(L"mods.asi") ? L"NO RUBBERBANDING" : L"MODS";
    char label[256]{}; WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, label, 255, nullptr, nullptr);
    vise_pause_entry_desc_v1 p{}; p.size = sizeof p; p.flags = VISE_PAUSE_ENTRY_FLAG_TOP_LEVEL; p.label = {label, strlen(label)}; p.on_select = onSelect; p.on_command = onCommand;
    const auto* h = core::g_host;
    auto s = h->register_pause_entry(h->ctx, &p, &g_entry);
    if (s != VISE_OK) { p.flags = 0; s = h->register_pause_entry(h->ctx, &p, &g_entry); core::log(s == VISE_OK ? "page: listed under VISE Plugins" : "page: VISE refused the entry (%d)", int(s)); }
    else core::log("page: \"%s\" is in the Start menu", label);
    g_hasEntry = s == VISE_OK;
}
void tick(double dt) {
    static double wait = 0; static int tries = 0;
    if (g_canPause && g_hasHud && !g_hasEntry && tries < 10 && (wait -= dt) <= 0) {  // VISE refuses entries before the first frames
        wait = 5; ++tries;
        if (core::capability("pause_menu")) addEntry(); else if (tries == 10) core::log("page: VISE did not find the pause menu; use NoRubberbanding.ini");
    }
    if (!g_open) return;
    // The game clock stands still in the pause menu. If it runs, the game left the menu under us.
    const int now = int(uint32_t(core::call(game::GET_GAME_TIMER, {}).a));
    if (core::g_failed) return;
    if (g_clock < 0) g_clock = now;
    else if (now - g_clock > 1500 || GetTickCount64() - g_seen > 1500) { core::log("page: the game left the pause menu; closed"); close(); }
}
void stop() {
    const auto* h = core::g_host;
    if (!g_canPause) return;
    close(); g_closing = 0; letGo();
    if (g_hasEntry) h->unregister_pause_entry(h->ctx, g_entry);
    if (g_hasHud) h->unregister_hud(h->ctx, g_hud);
    g_hasEntry = g_hasHud = false; g_pen.close();
}
}  // namespace page
