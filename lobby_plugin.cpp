#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cwchar>

#pragma warning(push)
#pragma warning(disable : 4100)
#include "l4n_plugin.h"
#pragma warning(pop)

#include "extended_lobby.hpp"

namespace {

constexpr char kVersion[] = "0.1.0-test";
std::atomic<bool> g_starting{false};

void Log(const char* text) noexcept {
    wchar_t path[MAX_PATH]{};
    const auto length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return;
    auto* filename = std::wcsrchr(path, L'\\');
    if (!filename || wcscpy_s(filename + 1, MAX_PATH - (filename + 1 - path),
                              L"left4dead2\\neko\\extended_lobby_slots.log") != 0) return;

    FILE* file = nullptr;
    if (_wfopen_s(&file, path, L"a") != 0) return;
    SYSTEMTIME time{};
    GetLocalTime(&time);
    std::fprintf(file, "%04u-%02u-%02u %02u:%02u:%02u [%s] %s\n", time.wYear, time.wMonth, time.wDay,
                 time.wHour, time.wMinute, time.wSecond, kVersion, text);
    std::fclose(file);
}

DWORD WINAPI Start(void*) {
    for (int attempt = 0; attempt < 1200; ++attempt) {
        if (GetModuleHandleW(L"gameui.dll") && GetModuleHandleW(L"matchmaking.dll") &&
            GetModuleHandleW(L"engine.dll") && GetModuleHandleW(L"steam_api.dll")) {
            Log(extended_lobby::InstallExtendedLobby(&Log)
                    ? "Extended lobby controls initialized."
                    : "Extended lobby UI or matchmaking layout unavailable.");
            return 0;
        }
        Sleep(50);
    }
    Log("Extended lobby timed out waiting for the main menu.");
    return 0;
}

class Plugin final : public IL4NPlugin {
public:
    const char* GetName() override { return "NekoExtendedLobbySlots"; }
    const char* GetVersion() override { return kVersion; }

    void OnGameLaunch() override {
        if (g_starting.exchange(true)) return;
        HMODULE pinned = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                                reinterpret_cast<LPCWSTR>(&g_starting), &pinned)) return;
        const auto thread = CreateThread(nullptr, 0, &Start, nullptr, 0, nullptr);
        if (thread) CloseHandle(thread);
        else Log("Extended lobby could not start its initialization thread.");
    }
};

} // namespace

extern "C" IL4NPlugin* GetL4NPluginInstance() {
    static Plugin plugin;
    return &plugin;
}

extern "C" int __cdecl NekoConsumeLobbyLaunchV1(extended_lobby::LaunchOptions* out) {
    return out && extended_lobby::ConsumeLaunchOptions(*out) ? 1 : 0;
}
