// Log, settings file and native calls, shared by the rest of the plugin.
#pragma once
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>
#include "game_addresses.h"
#include "vise.h"

#define NRB_VERSION "1.0.3"
#define NRB_AUTHOR "Hotline"

namespace core {
const vise_host_api_v1* g_host = nullptr;
HINSTANCE g_module = nullptr;
std::wstring g_folder, g_ini, g_log;
uint8_t* g_base = nullptr;   // start of the game image, only set when the build is the supported one
bool g_failed = false;       // the last native call was refused
thread_local bool t_own = false;  // this thread is inside one of our own native calls: the detours let it through

// Files are written by a thread of their own: a busy disk must never hold the game back.
struct Job { std::wstring path; std::string text; bool fresh; };
struct Writer { std::mutex mx; std::vector<Job> jobs; size_t waiting = 0; HANDLE wake = nullptr, thread = nullptr; bool quit = false; };
Writer* g_writer = nullptr;  // never freed: the thread may outlive everything else when the game closes
void save(const Job& j) {
    FILE* f = _wfopen(j.path.c_str(), j.fresh ? L"wb" : L"ab");
    if (!f) return;
    fwrite(j.text.data(), 1, j.text.size(), f); fclose(f);
}
DWORD WINAPI writerThread(void* p) {
    Writer& w = *static_cast<Writer*>(p);
    for (;;) {
        WaitForSingleObject(w.wake, INFINITE);
        std::vector<Job> jobs; bool quit;
        { std::lock_guard<std::mutex> lock(w.mx); jobs.swap(w.jobs); w.waiting = 0; quit = w.quit; }
        for (const auto& j : jobs) save(j);
        if (quit) return 0;
    }
}
void write(const std::wstring& path, std::string text, bool fresh) {
    if (!g_writer || !g_writer->thread) { save({path, std::move(text), fresh}); return; }
    {
        std::lock_guard<std::mutex> lock(g_writer->mx);
        if (g_writer->waiting > 4000000) return;  // the disk stopped answering: drop the text instead of filling the memory
        g_writer->waiting += text.size(); g_writer->jobs.push_back({path, std::move(text), fresh});
    }
    SetEvent(g_writer->wake);
}
void startWriter() {
    g_writer = new Writer; g_writer->wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (g_writer->wake) g_writer->thread = CreateThread(nullptr, 0, writerThread, g_writer, 0, nullptr);
}
void stopWriter() {  // writes what is left; the thread must be gone before the plugin is unloaded
    if (!g_writer || !g_writer->thread) return;
    { std::lock_guard<std::mutex> lock(g_writer->mx); g_writer->quit = true; }
    SetEvent(g_writer->wake); WaitForSingleObject(g_writer->thread, INFINITE);
    CloseHandle(g_writer->thread); CloseHandle(g_writer->wake); g_writer->thread = nullptr;
}

void log(const char* fmt, ...) {
    SYSTEMTIME t; GetLocalTime(&t);
    char b[700]; const int n = snprintf(b, sizeof b, "[%02d:%02d:%02d] ", t.wHour, t.wMinute, t.wSecond);
    va_list a; va_start(a, fmt); vsnprintf(b + n, sizeof b - n, fmt, a); va_end(a);
    write(g_log, std::string(b) + "\r\n", false);
}
int readInt(const wchar_t* section, const wchar_t* key, int def, int lo, int hi) {
    return std::clamp(int(GetPrivateProfileIntW(section, key, def, g_ini.c_str())), lo, hi);
}
std::wstring withoutNote(std::wstring v) { v.erase(std::min(v.find(L';'), v.size())); v.erase(v.find_last_not_of(L' ') + 1); return v; }
std::wstring readText(const wchar_t* section, const wchar_t* key, const wchar_t* def) {
    wchar_t b[128]; GetPrivateProfileStringW(section, key, def, b, 128, g_ini.c_str()); return withoutNote(b);
}
void writeText(const wchar_t* section, const wchar_t* key, std::wstring v) {  // changes the value and keeps the explanation at the end of the line
    wchar_t old[512]; GetPrivateProfileStringW(section, key, L"", old, 512, g_ini.c_str());
    if (const wchar_t* note = wcschr(old, L';')) { const size_t at = note - old; v.append(at > v.size() ? at - v.size() : 1, L' '); v += note; }
    WritePrivateProfileStringW(section, key, v.c_str(), g_ini.c_str());
}
void writeInt(const wchar_t* section, const wchar_t* key, int v) { writeText(section, key, std::to_wstring(v)); }

struct Entity {  // a game handle: two script cells
    uint64_t a = 0, b = 0;
    bool operator==(const Entity& o) const { return a == o.a && b == o.b; }
    explicit operator bool() const { return a || b; }
};
uint64_t bits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
float toFloat(uint64_t v) { float f; memcpy(&f, &v, 4); return f; }

// Natives may only be called from the script tick.
Entity call(uint64_t hash, std::initializer_list<uint64_t> args) {
    vise_native_ctx_v1 c{};
    c.size = sizeof c;
    for (uint64_t a : args) c.args[c.arg_count++] = a;
    t_own = true;
    const auto s = g_host->invoke_native(g_host->ctx, hash, &c);
    t_own = false;
    g_failed = s != VISE_OK;
    return g_failed ? Entity{} : Entity{c.returns[0], c.returns[1]};
}
bool capability(const char* name) {
    int32_t has = 0;
    return g_host->query_capability(g_host->ctx, vise_str_view_t{name, strlen(name)}, &has) == VISE_OK && has;
}
void start(const vise_host_api_v1* host) {
    g_host = host;
    wchar_t p[MAX_PATH]{}; GetModuleFileNameW(g_module, p, MAX_PATH);
    if (wchar_t* s = wcsrchr(p, L'\\')) s[1] = 0;
    g_folder = p; g_ini = g_folder + L"NoRubberbanding.ini"; g_log = g_folder + L"NoRubberbanding.log";
    DeleteFileW(g_log.c_str());
    startWriter();
}
bool findGame() {  // false: another build of the game, leave it alone
    vise_target_image_info_v1 i{}; i.size = sizeof i;
    if (g_host->target_image(g_host->ctx, &i) != VISE_OK || !i.base_address) { log("the game image was not identified: races are left alone"); return false; }
    if (i.coff_timestamp != game::kTimestamp) { log("unsupported game build (%08X, expected %08X): races are left alone", i.coff_timestamp, game::kTimestamp); return false; }
    g_base = reinterpret_cast<uint8_t*>(i.base_address);
    return true;
}
}  // namespace core
