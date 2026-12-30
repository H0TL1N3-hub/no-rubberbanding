// NO RUBBERBANDING: fair races for GTA VI on PC, as a VISE plugin. MIT licence, see LICENSE and THIRD_PARTY.md.
#include "page.h"

namespace {
vise_handle_t g_tick{};
int g_phase = 0;  // 0 waiting for the game, 1 running, 2 stopped after an error
void frame(double dt) {
    static bool ready = false; static double language = 0;
    if (!ready) { if (!core::capability("natives")) return; ready = true; race::install(); }
    race::tick();
    page::tick(dt);
    if ((language -= dt) <= 0) { language = 5; const uint32_t l = uint32_t(core::call(game::GET_CURRENT_LANGUAGE, {}).a); if (!core::g_failed) { const int was = lang::current(); lang::follow(l); if (was != lang::current()) ++page::g_version; } }
}
bool frameSafely(double dt) { __try { frame(dt); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void VISE_CALL onTick(void*, double dt) {
    if (g_phase == 2) return;
    if (!frameSafely(dt)) {
        g_phase = 2; race::g_extra = race::g_wait = 100; race::g_cap = 0;  // back to the original game until the next start
        core::log("unexpected error: switched off until the game restarts");
    }
}
}  // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    if (!host || !info || host->abi_major != VISE_ABI_MAJOR || !host->register_tick || !host->invoke_native) return VISE_ERR_ABI_MISMATCH;
    core::start(host);
    core::log("NO RUBBERBANDING " NRB_VERSION " by " NRB_AUTHOR);
    race::start(); lang::start(); page::start();
    const auto s = [](const char* t) { return vise_str_view_t{t, strlen(t)}; };
    info->size = sizeof *info; info->abi_major = VISE_ABI_MAJOR; info->abi_minor = 1;
    info->name = s("NoRubberbanding"); info->version = s(NRB_VERSION); info->author = s(NRB_AUTHOR);
    return host->register_tick(host->ctx, onTick, nullptr, &g_tick);
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    host->unregister_tick(host->ctx, g_tick);
    page::stop();
    race::stop();
    core::stopWriter();
}
BOOL WINAPI DllMain(HINSTANCE self, DWORD why, void*) {
    if (why == DLL_PROCESS_ATTACH) { core::g_module = self; DisableThreadLibraryCalls(self); }
    return TRUE;
}
