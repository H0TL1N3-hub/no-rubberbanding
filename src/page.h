// This mod's part of the MODS page in the pause (Start) menu. The page itself is in shared_menu.h, the same for every mod that uses it.
#pragma once
#include "languages.h"
#include "race.h"
namespace page {
struct Item { uint32_t kind; lang::Text name, help; int lo, hi, step, def; };
const Item kItems[] = {{HM_TOGGLE, lang::CAP, lang::CAP_HELP, 0, 1, 1, 1}, {HM_SLIDER, lang::EXTRA, lang::EXTRA_HELP, 0, 100, 5, 0}, {HM_SLIDER, lang::WAIT, lang::WAIT_HELP, 0, 100, 5, 10}};
constexpr int ITEMS = 3;
int value(int i) { return i == 0 ? race::g_cap.load() : i == 1 ? race::g_extra.load() : race::g_wait.load(); }
void setValue(int i, int v) {
    if (i < 0 || i >= ITEMS || v == value(i)) return;
    if (i == 0) { race::g_cap = v; core::writeInt(L"race", L"speed_cap", v); }
    else if (i == 1) { race::g_extra = v; core::writeInt(L"race", L"extra_power", v); }
    else { race::g_wait = v; core::writeInt(L"race", L"wait_for_you", v); }
}
const hm_section_v1 kSection = {sizeof(hm_section_v1), 0, "no-rubberbanding", nullptr,
    [](void*, const char*) -> const wchar_t* { return L"NO RUBBERBANDING"; },
    [](void*) -> int32_t { return ITEMS; },
    [](void*, int32_t i, const char* l, hm_item_v1* o) -> int32_t {
        if (i < 0 || i >= ITEMS) return 0;
        const Item& k = kItems[i]; o->kind = k.kind; o->lo = k.lo; o->hi = k.hi; o->step = k.step; o->def = k.def; o->name = lang::text(k.name, l); o->help = lang::text(k.help, l); o->group = i ? nullptr : lang::text(lang::RACES, l); return 1; },
    [](void*, int32_t i) -> int32_t { return value(i); },
    [](void*, int32_t i, int32_t v) { setValue(i, v); },
    [](void*, int32_t i) -> uint32_t { return (i == 0 ? race::g_speed == race::OTHER_MOD : race::g_elastic == race::OTHER_MOD) ? HM_BUSY : 0; },
    nullptr};
void start() {
    shared_menu::Options o; o.host = core::g_host; o.section = &kSection; o.log = [](const char* t) { core::log("%s", t); };
    o.row = core::readInt(L"page", L"start_row", 1, 0, 1) != 0; o.label = core::readText(L"page", L"menu_label", L""); o.key = core::readText(L"page", L"open_key", L"PageDown");
    shared_menu::start(o);
}
}  // namespace page
