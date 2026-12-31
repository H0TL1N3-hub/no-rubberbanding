// A small mod that only has settings, to test the MODS page shared by several mods. Built three times: see build.bat.
#include "shared_menu.h"
#ifndef ID
#define ID "a-sample"
#define TITLES {L"Sample mod", L"Mod de exemplo"}
#endif
namespace {
using namespace shared_menu;
int g_value[17]; char g_last[600]; vise_handle_t g_tickHandle{}; int g_sets = 0;
struct Line { uint32_t kind; const wchar_t* name; const wchar_t* pt; const wchar_t* group; int lo, hi, step, def; };
const Line kLines[17] = {{HM_TOGGLE, L"First switch", L"Primeira chave", L"FIRST GROUP", 0, 1, 1, 1}, {HM_LIST, L"A list", L"Uma lista", nullptr, 0, 4, 1, 2}, {HM_SLIDER, L"From -50 to 100", L"De -50 a 100", nullptr, -50, 100, 10, 0},
    {HM_TOGGLE, L"On the screen", L"Na tela", L"SECOND GROUP", 0, 1, 1, 0}, {HM_SLIDER, L"Length (cm)", L"Comprimento (cm)", nullptr, 20, 260, 10, 260}, {HM_SLIDER, L"Width (%)", L"Grossura (%)", nullptr, 30, 200, 10, 100},
    {HM_TOGGLE, L"Line 7", L"Linha 7", L"THIRD GROUP", 0, 1, 1, 1}, {HM_TOGGLE, L"Line 8", L"Linha 8", nullptr, 0, 1, 1, 1}, {HM_TOGGLE, L"Line 9", L"Linha 9", nullptr, 0, 1, 1, 1}, {HM_TOGGLE, L"Line 10", L"Linha 10", nullptr, 0, 1, 1, 1},
    {HM_TOGGLE, L"Line 11", L"Linha 11", nullptr, 0, 1, 1, 1}, {HM_TOGGLE, L"Line 12", L"Linha 12", nullptr, 0, 1, 1, 1}, {HM_TOGGLE, L"Line 13", L"Linha 13", nullptr, 0, 1, 1, 1}, {HM_TOGGLE, L"Line 14", L"Linha 14", nullptr, 0, 1, 1, 1},
    {HM_TOGGLE, L"Line 15", L"Linha 15", nullptr, 0, 1, 1, 1}, {HM_TOGGLE, L"Line 16", L"Linha 16", nullptr, 0, 1, 1, 1}, {HM_TOGGLE, L"The last one", L"A última", nullptr, 0, 1, 1, 1}};
const wchar_t* title(void*, const char* l) { static const wchar_t* const t[] = TITLES; return t[!strcmp(l, "pt")]; }
int32_t count(void*) { return 17; }
int32_t item(void*, int32_t i, const char* l, hm_item_v1* o) {
#ifdef BROKEN
    if (i == 1) *reinterpret_cast<volatile int*>(8) = 1;
    if (i == 2) { o->name = reinterpret_cast<const wchar_t*>(16); return 1; }
#endif
    const Line& k = kLines[i]; o->kind = k.kind; o->lo = k.lo; o->hi = k.hi; o->step = k.step; o->def = k.def; o->name = strcmp(l, "pt") ? k.name : k.pt; o->help = L"What this one does."; o->group = k.group; return 1;
}
int32_t get(void*, int32_t i) { return g_value[i]; }
void set(void*, int32_t i, int32_t v) { g_value[i] = v; ++g_sets; }
uint32_t state(void*, int32_t i) { return i == 4 ? HM_BUSY : i == 5 ? HM_LOCKED : 0; }
const wchar_t* valueText(void*, int32_t i, int32_t v, const char*) { static const wchar_t* const t[] = {L"2x", L"5x", L"10x", L"25x", L"100x"}; return i == 1 ? t[v] : nullptr; }
#if defined(NEWER)  // a later version of the file: one more field at the end of the section
struct Later { hm_section_v1 s; void* more; }; const Later kLater = {{sizeof(Later), 0, ID, nullptr, title, count, item, get, set, state, valueText}, (void*)1}; const hm_section_v1* const kMine = &kLater.s;
#elif defined(BROKEN)  // an earlier one: the last field is not there yet
const hm_section_v1 kSection = {offsetof(hm_section_v1, value_text), 0, ID, nullptr, title, count, item, get, set, state, (const wchar_t* (*)(void*, int32_t, int32_t, const char*))8}; const hm_section_v1* const kMine = &kSection;
#else
const hm_section_v1 kSection = {sizeof(hm_section_v1), 0, ID, nullptr, title, count, item, get, set, state, valueText}; const hm_section_v1* const kMine = &kSection;
#endif
void VISE_CALL onTick(void*, double dt) { tick(dt); }
}  // namespace
VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    for (int i = 0; i < 17; ++i) g_value[i] = kLines[i].def;
    Options o; o.host = host; o.section = kMine; o.log = [](const char* t) { strcpy_s(g_last, t); };
    start(o); info->size = sizeof *info; info->abi_major = VISE_ABI_MAJOR; info->abi_minor = 1; info->name = {ID, strlen(ID)}; info->version = {"1", 1}; info->author = {"test", 4};
    return host->register_tick(host->ctx, onTick, nullptr, &g_tickHandle);
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) { host->unregister_tick(host->ctx, g_tickHandle); stop(); }
extern "C" __declspec(dllexport) int Value(int i) { return g_value[i]; }
extern "C" __declspec(dllexport) int Sets() { return g_sets; }
extern "C" __declspec(dllexport) const char* LastLog() { return g_last; }
extern "C" __declspec(dllexport) int LanguageNow() { return language(); }
