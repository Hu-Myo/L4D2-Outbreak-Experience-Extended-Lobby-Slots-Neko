#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "../native_lobby.hpp"

#include <cassert>
#include <cstdio>
#include <cwchar>
#include <filesystem>

namespace extended_lobby {
bool PreviewLaunchAvatars(int, LaunchAvatars&) noexcept { return false; }
void ReportLoadingRoster(int) noexcept {}
}

namespace {

using extended_lobby::native::Panel;

constexpr std::size_t kMatchSessionSlot = 0x53118;
constexpr std::size_t kStockMatchSession = 0x1be50;
constexpr std::size_t kCreateSessionSlot = 0x53114;
constexpr std::size_t kStockCreateSession = 0x1bd90;
constexpr std::size_t kSettingsCommandSlot = 0x174784;
constexpr std::size_t kStockSettingsCommand = 0x56080;

bool OnLobbyCommand(Panel, void*, const char*) noexcept { return false; }
void BeforeCreate(void*) noexcept {}

void __fastcall ExistingMatchHandler(void*, void*, void*) noexcept {
    assert(false && "Installing the lobby controls must only inspect this fixture");
}

struct MappedImage {
    explicit MappedImage(const std::filesystem::path& path)
        : module(LoadLibraryExW(path.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES)) {
        assert(module);
    }

    ~MappedImage() { FreeLibrary(module); }

    unsigned char* Base() const { return reinterpret_cast<unsigned char*>(module); }
    void** Slot(std::size_t offset) const { return reinterpret_cast<void**>(Base() + offset); }

    HMODULE module;
};

}  // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc != 3 || (std::wcscmp(argv[2], L"stock") && std::wcscmp(argv[2], L"occupied"))) {
        std::fputs("Pass the Left 4 Dead 2 installation folder and either stock or occupied.\n", stderr);
        return 2;
    }

    const std::filesystem::path root(argv[1]);
    const MappedImage ui(root / L"bin/gameui.dll");
    const MappedImage matchmaking(root / L"left4dead2/bin/matchmaking.dll");
    assert(GetModuleHandleW(L"gameui.dll") == ui.module);
    assert(GetModuleHandleW(L"matchmaking.dll") == matchmaking.module);

    const auto matchSlot = matchmaking.Slot(kMatchSessionSlot);
    void* expected = matchmaking.Base() + kStockMatchSession;
    assert(*matchSlot == expected);

    const bool occupied = std::wcscmp(argv[2], L"occupied") == 0;
    if (occupied) {
        DWORD previous = 0;
        assert(VirtualProtect(matchSlot, sizeof(*matchSlot), PAGE_READWRITE, &previous));
        expected = reinterpret_cast<void*>(&ExistingMatchHandler);
        *matchSlot = expected;
        DWORD ignored = 0;
        assert(VirtualProtect(matchSlot, sizeof(*matchSlot), previous, &ignored));
    }

    const auto createSlot = matchmaking.Slot(kCreateSessionSlot);
    const auto settingsCommand = ui.Slot(kSettingsCommandSlot);
    assert(*createSlot == matchmaking.Base() + kStockCreateSession);
    assert(*settingsCommand == ui.Base() + kStockSettingsCommand);
    assert(extended_lobby::native::Install(&OnLobbyCommand, &BeforeCreate));
    assert(*createSlot != matchmaking.Base() + kStockCreateSession);
    assert(*settingsCommand != ui.Base() + kStockSettingsCommand);
    assert(*matchSlot == expected);

    std::puts(occupied ? "Lobby controls installed and kept the existing matchmaking handler."
                       : "Lobby controls installed and kept the stock matchmaking handler.");
}
