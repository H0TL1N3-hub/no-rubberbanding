// Stands in for ViceHook.dll during the tests.
#include <windows.h>
static unsigned g_blocked;
extern "C" __declspec(dllexport) void blockGameInput(unsigned what) { g_blocked |= what; }
extern "C" __declspec(dllexport) unsigned blockedNow() { const unsigned b = g_blocked; g_blocked = 0; return b; }  // and a new game frame starts
