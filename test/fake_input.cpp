// Stands in for VISE's xinput1_4.dll during the tests.
#include <windows.h>
#include <cstring>
static WORD g_buttons, g_mask;
extern "C" __declspec(dllexport) void press(WORD b) { g_buttons = b; }
extern "C" __declspec(dllexport) int maskNow() { return g_mask; }
extern "C" __declspec(dllexport) DWORD WINAPI vise_xinput_get_raw_state(DWORD i, BYTE* s) { if (i) return 1167; memset(s, 0, 16); memcpy(s + 4, &g_buttons, 2); return 0; }
extern "C" __declspec(dllexport) void WINAPI vise_xinput_set_compat_suppress_mask(WORD m) { g_mask = m; }
