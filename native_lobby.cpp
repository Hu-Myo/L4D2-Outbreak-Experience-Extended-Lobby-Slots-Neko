#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "native_lobby.hpp"
#include "lobby_avatar_plan.hpp"

#include <cstdio>
#include <cstring>
#include <cwchar>

namespace extended_lobby::native {
namespace {

using PanelCommand = void (__thiscall*)(void*, const char*);
using LayoutPanel = void (__thiscall*)(void*);
using FindPanel = void* (__thiscall*)(void*, const char*, bool);
using GetPanelBounds = void (__thiscall*)(void*, int&, int&, int&, int&);
using SetPanelBounds = void (__thiscall*)(void*, int, int, int, int);
using ReadPanelState = bool (__thiscall*)(void*);
using SetPanelState = void (__thiscall*)(void*, bool);
using CountRosterRows = unsigned short (__thiscall*)(void*);
using ReadKeyValuesName = const char* (__thiscall*)(void*);
using SetValueString = void (__thiscall*)(void*, const char*, const char*);
using LoadKeyValuesFile = bool (__thiscall*)(void*, void*, const char*, const char*);
using AddLocaleFile = bool (__thiscall*)(void*, const char*, const char*, bool);
using FindLocaleText = const wchar_t* (__thiscall*)(void*, const char*);
using SetWideDialogVariable = void (__thiscall*)(void*, const char*, const wchar_t*);
using SessionOperation = void (__thiscall*)(void*, void*);
using InitializeTitleSettings = void (__thiscall*)(void*, void*, const char*);
using AllocateKeyValues = void* (__cdecl*)(int);
using ConstructKeyValues = void (__thiscall*)(void*, const char*, void*, bool);
using CloneKeyValues = void* (__thiscall*)(void*);
using DeleteKeyValues = void (__thiscall*)(void*);
using GetValueString = const char* (__thiscall*)(void*, const char*, const char*);
using GetValueInt = int (__thiscall*)(void*, const char*, int);
using GetValueUint64 = std::uint64_t (__thiscall*)(void*, const char*, std::uint64_t);
using FindValue = void* (__thiscall*)(void*, const char*, bool);
using SetValueInt = void (__thiscall*)(void*, const char*, int);
using MapAvatar = const char* (__cdecl*)(const char*);

constexpr std::size_t kSettingsTable = 0x174604;
constexpr std::size_t kLobbyTable = 0x17215c;
constexpr std::size_t kLobbyEventTable = 0x172144;
constexpr std::size_t kLobbyEventOffset = 0x2c0;
constexpr std::size_t kPlayersListTable = 0x171da4;
constexpr std::size_t kButtonTable = 0x176cec;
constexpr std::size_t kStandardButtonTable = 0x1d06a4;
constexpr std::size_t kLabelTable = 0x1d0284;
constexpr std::size_t kBuildGroupTable = 0x1d978c;
constexpr std::size_t kFrameworkTable = 0x530e4;
constexpr std::size_t kHostTable = 0x54904;
constexpr std::size_t kClientTable = 0x55384;
constexpr std::size_t kSystemHostTable = 0x52c9c;
constexpr std::size_t kTitleSettingsTable = 0x504e0;
constexpr std::size_t kLoadingProgressTable = 0x179e34;
constexpr unsigned kPanelCommand = 96;
constexpr unsigned kApplyLobbyScheme = 88;
constexpr unsigned kApplySettingsScheme = 88;
constexpr unsigned kSettingsClose = 235;
constexpr unsigned kSettingsLayout = 238;
constexpr unsigned kCreateSession = 12;
constexpr unsigned kInitializeTitleSettings = 6;
constexpr auto kOptInKey = "Options/nekoExtendedLobby";
constexpr auto kSelectedSlotsKey = "Options/nekoExtendedLobbySlots";
constexpr auto kCreateControls = "resource/ui/nekoextendedlobby/create.res";
constexpr auto kRosterControls = "resource/ui/nekoextendedlobby/roster.res";
constexpr auto kFallbackPortraits = "resource/ui/nekoextendedlobby/characters.res";
constexpr std::size_t kStockPortraitMapper = 0x117a0;
constexpr std::size_t kStockAvatarNameMapper = 0x11850;
constexpr std::size_t kLoadingPosterCall = 0x67039;
constexpr std::size_t kStockLoadingPoster = 0x65db0;

struct Engine {
    const unsigned char* gameUi = nullptr;
    const unsigned char* matchmaking = nullptr;
    PanelCommand originalSettings = nullptr;
    LayoutPanel originalSettingsLayout = nullptr;
    LayoutPanel originalSettingsClose = nullptr;
    SessionOperation originalSettingsScheme = nullptr;
    PanelCommand originalLobby = nullptr;
    SessionOperation originalLobbyScheme = nullptr;
    SessionOperation originalLobbyEvent = nullptr;
    SessionOperation originalCreate = nullptr;
    InitializeTitleSettings originalInitializeTitleSettings = nullptr;
    SessionOperation updateSession = nullptr;
    AllocateKeyValues allocate = nullptr;
    ConstructKeyValues construct = nullptr;
    CloneKeyValues clone = nullptr;
    DeleteKeyValues destroy = nullptr;
    GetValueString readString = nullptr;
    GetValueInt readInt = nullptr;
    SetValueInt writeInt = nullptr;
    OnCommand onCommand = nullptr;
    BeforeCreate beforeCreate = nullptr;
};

Engine g_engine;
bool g_installed = false;
thread_local bool g_inCreateCommand = false;
thread_local bool g_preparedDraft = false;
thread_local void* g_editableDraft = nullptr;
thread_local bool g_refreshingControls = false;
thread_local bool g_refreshingLobby = false;
thread_local void* g_toggleLabel = nullptr;
thread_local bool g_toggleLabelEnabled = false;
thread_local void* g_rosterLabel = nullptr;
thread_local int g_rosterSlots = 0;
thread_local int g_rosterOccupancy = 0;
thread_local bool g_attemptedLocale = false;
thread_local void* g_attemptedRosterPanel = nullptr;
thread_local void* g_attemptedPortraitPanel = nullptr;

struct PortraitControl {
    const char* existingName;
    const char* fallbackName;
    const char* avatarCommand;
    const char* image;
    const char* name;
};

constexpr PortraitControl kPortraits[] = {
    {"BtnGambler", "NekoExtendedLobbyCharacterGambler", "character_gambler",
     "s_panel_lobby_gambler", "#L4D360UI_Gambler"},
    {"BtnProducer", "NekoExtendedLobbyCharacterProducer", "character_producer",
     "s_panel_lobby_producer", "#L4D360UI_Producer"},
    {"BtnCoach", "NekoExtendedLobbyCharacterCoach", "character_coach",
     "s_panel_lobby_coach", "#L4D360UI_Coach"},
    {"BtnMechanic", "NekoExtendedLobbyCharacterMechanic", "character_mechanic",
     "s_panel_lobby_mechanic", "#L4D360UI_Mechanic"},
    {"BtnNamvet", "NekoExtendedLobbyCharacterNamvet", "character_namvet",
     "select_Bill", "#L4D360UI_NamVet"},
    {"BtnTeenangst", "NekoExtendedLobbyCharacterTeengirl", "character_teengirl",
     "select_Zoey", "#L4D360UI_TeenGirl"},
    {"BtnBiker", "NekoExtendedLobbyCharacterBiker", "character_biker",
     "select_Francis", "#L4D360UI_Biker"},
    {"BtnManager", "NekoExtendedLobbyCharacterManager", "character_manager",
     "select_Louis", "#L4D360UI_Manager"}
};

struct PortraitCommand {
    void* message = nullptr;
    char original[64]{};
};

thread_local void* g_adaptedPortraitPanel = nullptr;
thread_local PortraitCommand g_originalPortraitCommands[sizeof(kPortraits) / sizeof(kPortraits[0])];

bool Readable(const void* pointer, std::size_t length) noexcept {
    MEMORY_BASIC_INFORMATION region{};
    if (!pointer || !VirtualQuery(pointer, &region, sizeof(region)) || region.State != MEM_COMMIT ||
        (region.Protect & (PAGE_GUARD | PAGE_NOACCESS))) return false;
    const auto offset = reinterpret_cast<std::uintptr_t>(pointer) -
                        reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    return offset <= region.RegionSize && length <= region.RegionSize - offset;
}

template <typename T>
T Field(const void* object, std::size_t offset) noexcept {
    if (!object) return {};
    const auto pointer = reinterpret_cast<const void*>(reinterpret_cast<std::uintptr_t>(object) + offset);
    T value{};
    if (Readable(pointer, sizeof(value))) std::memcpy(&value, pointer, sizeof(value));
    return value;
}

template <std::size_t N>
bool Matches(const unsigned char* module, std::size_t offset, const char (&bytes)[N]) noexcept {
    const auto* address = module + offset;
    return Readable(address, N - 1) && std::memcmp(address, bytes, N - 1) == 0;
}

bool MethodIs(const unsigned char* module, std::size_t table, unsigned slot, std::size_t method) noexcept {
    return Field<const void*>(module + table, slot * sizeof(void*)) == module + method;
}

bool Identify(const unsigned char* ui, const unsigned char* mm) noexcept {
    return ui && mm &&
           MethodIs(ui, kSettingsTable, kPanelCommand, 0x56080) &&
           MethodIs(ui, kSettingsTable, kSettingsLayout, 0x542b0) &&
           MethodIs(ui, kSettingsTable, kSettingsClose, 0x53650) &&
           MethodIs(ui, kSettingsTable, kApplySettingsScheme, 0x55a40) &&
           MethodIs(ui, kLobbyTable, kPanelCommand, 0x4f4a0) &&
           MethodIs(ui, kLobbyTable, kApplyLobbyScheme, 0x50d30) &&
           MethodIs(ui, kLobbyEventTable, 0, 0x50e20) &&
           MethodIs(ui, kButtonTable, 255, 0xe5ce0) &&
           MethodIs(ui, kButtonTable, 256, 0xe5f40) &&
           MethodIs(ui, kButtonTable, 212, 0xe2ed0) &&
           MethodIs(ui, kButtonTable, 54, 0xe30e0) &&
           MethodIs(ui, kButtonTable, 55, 0xca840) &&
           MethodIs(ui, kButtonTable, 33, 0xca750) &&
           MethodIs(ui, kLabelTable, 33, 0xca750) &&
           MethodIs(ui, kLabelTable, 6, 0xcb920) &&
           MethodIs(ui, kLabelTable, 7, 0xcb590) &&
           MethodIs(ui, kStandardButtonTable, 280, 0xe5600) &&
           MethodIs(ui, kBuildGroupTable, 5, 0x10c300) &&
           MethodIs(ui, kLoadingProgressTable, 218, 0xf8ae0) &&
           MethodIs(mm, kFrameworkTable, 9, 0x1bd30) &&
           MethodIs(mm, kFrameworkTable, kCreateSession, 0x1bd90) &&
           MethodIs(mm, kTitleSettingsTable, kInitializeTitleSettings, 0x5a00) &&
           MethodIs(mm, kHostTable, 1, 0x231c0) &&
           MethodIs(mm, kHostTable, 2, 0x231d0) &&
           MethodIs(mm, kClientTable, 1, 0x28780) &&
           Matches(ui, 0x56080, "\x55\x8b\xec\x81\xec\xb0\x00\x00\x00") &&
           Matches(ui, 0x542b0, "\x55\x8b\xec\x81\xec\x74\x01\x00\x00") &&
           Matches(ui, 0x53650, "\x56\x8b\xf1\xe8\x58\xd2\xfb\xff") &&
           Matches(ui, 0x55a40, "\x55\x8b\xec\x81\xec\x34\x03\x00\x00") &&
           Matches(ui, 0x4f4a0, "\x55\x8b\xec\x81\xec\x18\x01\x00\x00") &&
           Matches(ui, 0x50d30, "\x55\x8b\xec\x81\xec\x08\x01\x00\x00") &&
           Matches(ui, 0x50e20, "\x55\x8b\xec\x83\xec\x34\x53\x8b\x5d\x08") &&
           Matches(ui, 0x4fa40, "\x55\x8b\xec\x81\xec\x2c\x02\x00\x00") &&
           Matches(ui, 0x4fc30, "\x55\x8b\xec\x81\xec\x30\x01\x00\x00") &&
           Matches(ui, kStockPortraitMapper, "\x55\x8b\xec\x8b\x0d") &&
           Matches(ui, kStockAvatarNameMapper, "\x55\x8b\xec\x8b\x0d") &&
           Matches(ui, 0x4cf7f, "\x50\xe8\x1b\x48\xfc\xff\x8b\x96\x8c\x01") &&
           Matches(ui, 0x4e592, "\x50\xe8\x08\x32\xfc\xff\x8b\x96\x8c\x01") &&
           Matches(ui, 0x4dfe1, "\x51\xe8\xb9\x37\xfc\xff\x8b\x97\x4c\x03") &&
           Matches(ui, 0x4df5e, "\x53\xe8\xec\x38\xfc\xff\x83\xc4\x0c\x50") &&
           Matches(ui, kStockLoadingPoster, "\x55\x8b\xec\x81\xec\x98\x02\x00\x00") &&
           Matches(ui, 0x67037, "\x8b\xce\xe8\x72\xed\xff\xff\xff\x15") &&
           Matches(ui, 0x66056, "\x83\xc7\x20\x83\xfb\x04\x0f\x8c\x6e\xff\xff\xff") &&
           Matches(ui, 0xf8ae0, "\x55\x8b\xec\x8b\x45\x08\x56\x57\x6a\x00\x50\x8b\xf1") &&
           Matches(ui, 0x57e20, "\x66\x8b\x81\x60\x01\x00\x00\xc3") &&
           Matches(ui, 0xc05c0, "\x56\x8b\xf1\x85\xf6\x74\x1b\x8b\x46\x14") &&
           Matches(ui, 0xceb70, "\x55\x8b\xec\x83\xec\x0c\x53\x56\x89\x4d\xf8") &&
           Matches(ui, 0xe5ce0, "\x55\x8b\xec\x8a\x45\x08\x56\x8b\xf1") &&
           Matches(ui, 0xe5f40, "\x0f\xb7\x81\xac\x01\x00\x00\xc1\xe8\x07") &&
           Matches(ui, 0xe2ed0, "\x55\x8b\xec\x53\x56\x57\x8b\x7d\x08\x8b\xf1") &&
           Matches(ui, 0xe30e0, "\x55\x8b\xec\x5d\xe9\xe7\x76\xfe\xff") &&
           Matches(ui, 0xca750, "\x55\x8b\xec\x8b\x45\x08\x8b\x11\x56") &&
           Matches(ui, 0xcb5b4, "\x8b\x47\x2c\x8b\xce\xff\xd0") &&
           Matches(ui, 0xcb944, "\x8b\x47\x34\x8b\xce\xff\xd0") &&
           Matches(ui, 0x10c300, "\x55\x8b\xec\x51\x53\x56\x8b\xf1\x8b\x4d\x08") &&
           Matches(ui, 0xf8f21, "\x8b\x8e\x54\x01\x00\x00\x8b\x01\x8b\x40\x0c") &&
           Matches(ui, 0xc39a0, "\x55\x8b\xec\x83\xec\x3c\x53\x8b\x5d\x0c") &&
           Matches(ui, 0xc0af0, "\x55\x8b\xec\xff\x15") &&
           Matches(ui, 0xc0e40, "\x55\x8b\xec\x8a\x55\x10\x33\xc0\x56\x8b\xf1") &&
           Matches(ui, 0xc2000, "\x56\x8b\xf1\x85\xf6\x74\x31\xe8") &&
           Matches(ui, 0xc1be0, "\x55\x8b\xec") &&
           Matches(ui, 0xe5600, "\x55\x8b\xec\x56\x8b\xf1\x8b\x8e\xb4\x01\x00\x00") &&
           Matches(mm, 0x1bd30, "\x8b\x41\x08\xc3") &&
           Matches(mm, 0x1bd90, "\x55\x8b\xec\x53\x57\x8b\x7d\x08\x8b\xd9\x85\xff") &&
           Matches(mm, 0x5a00, "\x55\x8b\xec\x81\xec\x2c\x01\x00\x00") &&
           Matches(mm, 0x231c0, "\x8b\x41\x08\xc3") &&
           Matches(mm, 0x28780, "\x8b\x41\x08\xc3") &&
           Matches(mm, 0x231d0, "\x55\x8b\xec\x56\x8b\xf1\x8b\x46\x18\x83\xf8\x02") &&
           Matches(mm, 0x305a0, "\x55\x8b\xec\xff\x15") &&
           Matches(mm, 0x309b0, "\x55\x8b\xec\x8a\x55\x10\x33\xc0\x56\x8b\xf1") &&
           Matches(mm, 0x30c10, "\x55\x8b\xec\x8b\x45\x08\x6a\x00\x50\xe8") &&
           Matches(mm, 0x30a40, "\x55\x8b\xec\x81\xec\x10\x01\x00\x00") &&
           Matches(mm, 0x30c90, "\x55\x8b\xec\x8b\x45\x08\x56\x33\xf6\x56\x50\xe8") &&
           Matches(mm, 0x30f40, "\x55\x8b\xec\x8b\x45\x08\x6a\x01\x50\xe8") &&
           Matches(mm, 0x31000, "\x53\x8b\x1d") &&
           Matches(mm, 0x31007, "\x56\x57\x8b\xf9\xff\xd3\x8b\x10") &&
           Matches(mm, 0x31230, "\x56\x8b\xf1\x85\xf6\x74\x31\xe8") &&
           Matches(mm, 0x31ee0, "\x55\x8b\xec\x81\xec\x44\x02\x00\x00");
}

bool TypeIs(const void* object, const unsigned char* module, std::size_t table) noexcept {
    return module && Field<const void*>(object, 0) == module + table;
}

bool Is(const char* a, const char* b) noexcept {
    return a && _stricmp(a, b) == 0;
}

void* CurrentSession() noexcept {
    const auto framework = Field<void*>(g_engine.gameUi, 0x22153c);
    if (!TypeIs(framework, g_engine.matchmaking, kFrameworkTable)) return nullptr;
    return Field<void*>(framework, 8);
}

LobbyAccess AccessOf(void* settings) noexcept {
    const auto access = g_engine.readString(settings, "System/access", "");
    if (Is(access, "friends")) return LobbyAccess::FriendsOnly;
    if (Is(access, "private")) return LobbyAccess::Private;
    if (Is(access, "public")) return LobbyAccess::Public;
    return LobbyAccess::Unknown;
}

bool PrivateCoop(void* settings, LobbyAccess& access) noexcept {
    if (!Readable(settings, 0x2c) || !g_engine.readString ||
        !Is(g_engine.readString(settings, "Game/mode", ""), "coop") ||
        !Is(g_engine.readString(settings, "System/network", ""), "LIVE") ||
        !Is(g_engine.readString(settings, "Options/server", ""), "listen")) return false;
    access = AccessOf(settings);
    return access == LobbyAccess::FriendsOnly || access == LobbyAccess::Private;
}

bool ReadLobbySettings(void* settings, Room& room) noexcept {
    room = {};
    LobbyAccess access;
    if (!PrivateCoop(settings, access) ||
        !Is(g_engine.readString(settings, "Game/state", ""), "lobby") ||
        !Is(g_engine.readString(settings, "System/lock", ""), "")) return false;

    const int slots = g_engine.readInt(settings, "Members/numSlots", 0);
    const int members = g_engine.readInt(settings, "Members/numPlayers", 0);
    if (slots < 2 || slots > 8 || members < 1 || members > 8) return false;
    room = {0, slots, members, access, g_engine.readInt(settings, kOptInKey, 0) == 1};
    return true;
}

void* FindHostSession(std::uint64_t& id) noexcept {
    id = 0;
    const auto session = CurrentSession();
    if (!TypeIs(session, g_engine.matchmaking, kHostTable) || Field<int>(session, 0x18) < 2) return nullptr;
    const auto system = Field<void*>(session, 0x1c);
    if (TypeIs(system, g_engine.matchmaking, kSystemHostTable)) id = Field<std::uint64_t>(system, 0x70);
    return id ? session : nullptr;
}

void* ReadHostRoom(Room& room) noexcept {
    room = {};
    std::uint64_t id = 0;
    const auto session = FindHostSession(id);
    if (!session || !ReadLobbySettings(Field<void*>(session, 8), room)) return nullptr;
    room.id = id;
    return session;
}

void* ReadClientRoom(Room& room) noexcept {
    room = {};
    const auto session = CurrentSession();
    if (!TypeIs(session, g_engine.matchmaking, kClientTable)) return nullptr;
    return ReadLobbySettings(Field<void*>(session, 8), room) && room.extended ? session : nullptr;
}

int AvatarIdentity(const char* avatar) noexcept {
    constexpr std::size_t prefixLength = sizeof("character_") - 1;
    for (std::size_t index = 0; index < sizeof(kPortraits) / sizeof(kPortraits[0]); ++index) {
        if (Is(avatar, kPortraits[index].avatarCommand + prefixLength)) return static_cast<int>(index);
    }
    return -1;
}

const PortraitControl* ActiveLobbyPortrait(const char* avatar) noexcept {
    const int identity = AvatarIdentity(avatar);
    Room room;
    if (identity < 0 || (!(ReadHostRoom(room) && room.extended) && !ReadClientRoom(room))) return nullptr;
    return &kPortraits[identity];
}

const char* __cdecl MapLobbyPortrait(const char* avatar) noexcept {
    if (const auto portrait = ActiveLobbyPortrait(avatar)) return portrait->image;
    return reinterpret_cast<MapAvatar>(g_engine.gameUi + kStockPortraitMapper)(avatar);
}

const char* __cdecl MapLobbyAvatarName(const char* avatar) noexcept {
    if (const auto portrait = ActiveLobbyPortrait(avatar)) return portrait->name;
    return reinterpret_cast<MapAvatar>(g_engine.gameUi + kStockAvatarNameMapper)(avatar);
}

void* ActiveLaunchSettings(std::uint64_t expectedLobbyId = 0) noexcept {
    std::uint64_t id = 0;
    const auto session = FindHostSession(id);
    if (!session || (expectedLobbyId && id != expectedLobbyId)) return nullptr;
    const auto settings = Field<void*>(session, 8);
    LobbyAccess access;
    return PrivateCoop(settings, access) && g_engine.readInt(settings, kOptInKey, 0) == 1 ? settings : nullptr;
}

template <typename VisitPlayer>
bool VisitMemberPlayers(void* settings, VisitPlayer visit) noexcept {
    const auto find = reinterpret_cast<FindValue>(g_engine.matchmaking + 0x30a40);
    const auto members = find(settings, "Members", false);
    if (!members) return false;
    const int machines = g_engine.readInt(members, "numMachines", 0);
    if (machines < 1 || machines > 8) return false;
    int total = 0;
    for (int machineIndex = 0; machineIndex < machines; ++machineIndex) {
        char machineKey[16]{};
        std::snprintf(machineKey, sizeof(machineKey), "machine%d", machineIndex);
        const auto machine = find(members, machineKey, false);
        if (!machine) return false;
        const int count = g_engine.readInt(machine, "numPlayers", 0);
        if (count < 1 || count > 8 - total) return false;
        total += count;
        for (int playerIndex = 0; playerIndex < count; ++playerIndex) {
            char playerKey[16]{};
            std::snprintf(playerKey, sizeof(playerKey), "player%d", playerIndex);
            const auto player = find(machine, playerKey, false);
            if (!player) return false;
            visit(player, AvatarIdentity(g_engine.readString(player, "Game/avatar", "")));
        }
    }
    return total > 0;
}

bool LoadingName(const char* text, wchar_t (&name)[64]) noexcept {
    if (!text || !*text) return false;
    if (*text == '#') {
        const auto localizer = Field<void*>(g_engine.gameUi, 0x221598);
        const auto table = Field<void*>(localizer, 0);
        const auto find = Field<FindLocaleText>(table, 2 * sizeof(void*));
        const auto translated = find ? find(localizer, text) : nullptr;
        if (!translated || !*translated) return false;
        wcsncpy_s(name, translated, _TRUNCATE);
        return true;
    }

    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1,
                                            name, static_cast<int>(sizeof(name) / sizeof(name[0])));
    if (length > 1) return true;
    return MultiByteToWideChar(CP_ACP, 0, text, -1, name,
                               static_cast<int>(sizeof(name) / sizeof(name[0]))) > 1;
}

struct LoadingCast {
    wchar_t text[528]{};
    std::size_t used = 0;

    bool Append(const char* source, const char* role = nullptr) noexcept {
        wchar_t name[64]{};
        if (!LoadingName(source, name)) return false;
        wchar_t roleName[64]{};
        if (role && LoadingName(role, roleName) &&
            std::wcslen(name) + std::wcslen(roleName) + 3 < std::size(name)) {
            wcscat_s(name, L" (");
            wcscat_s(name, roleName);
            wcscat_s(name, L")");
        }
        const auto nameSize = std::wcslen(name);
        const auto separator = used ? 2u : 0u;
        if (used + separator + nameSize >= sizeof(text) / sizeof(text[0])) return false;
        if (separator) {
            text[used++] = L',';
            text[used++] = L' ';
        }
        std::wmemcpy(text + used, name, nameSize + 1);
        used += nameSize;
        return true;
    }
};

void SetLoadingRoster(void* panel, int count, const LoadingCast& cast) noexcept {
    const auto setDialogVariable = reinterpret_cast<SetWideDialogVariable>(g_engine.gameUi + 0xf8ae0);
    setDialogVariable(panel, "playernames", cast.text);
    ReportLoadingRoster(count);
}

void UpdateLoadingCast(void* panel) noexcept {
    if (!TypeIs(panel, g_engine.gameUi, kLoadingProgressTable)) return;
    const auto settings = ActiveLaunchSettings();
    if (!settings) return;
    const int slots = g_engine.readInt(settings, "Members/numSlots", 0);
    if (slots < 2 || slots > 8) return;
    const auto poster = Field<void*>(panel, 0x360);
    const bool hasPoster = Readable(poster, 0x2c);

    const int posterSet = hasPoster ? g_engine.readInt(poster, "survivor_set", 2) : 0;
    const bool firstGame = posterSet == 1;
    std::array<int, 4> stockOrder = firstGame ? std::array<int, 4>{4, 5, 7, 6}
                                              : std::array<int, 4>{0, 1, 2, 3};
    char orderText[260]{};
    if (hasPoster)
        strncpy_s(orderText, g_engine.readString(poster, "poster/character_order", ""), _TRUNCATE);
    std::array<int, 4> posterOrder{};
    auto row = posterOrder.begin();
    unsigned seen = 0;
    char* context = nullptr;
    for (auto* item = strtok_s(orderText, ";", &context); item;
         item = strtok_s(nullptr, ";", &context)) {
        const int identity = AvatarIdentity(item);
        if (row == posterOrder.end() || !coop_slots::IsLobbyAvatar(identity) ||
            (identity >= 4) != firstGame || (seen & (1u << identity))) {
            seen = 0;
            break;
        }
        seen |= 1u << identity;
        *row++ = identity;
    }
    if (row == posterOrder.end() && seen) stockOrder = posterOrder;
    // The stock poster has four records, including any names supplied by the engine.
    const auto* stock = static_cast<const unsigned char*>(panel) + 0x2dd;
    char base[4][32]{};
    if (!Readable(stock, sizeof(base))) return;
    std::memcpy(base, stock, sizeof(base));
    char playerNames[coop_slots::kLobbyAvatarCount][64]{};
    LaunchAvatars launch;
    const bool hasLaunchRoster = PreviewLaunchAvatars(posterSet, launch);
    const auto getId = reinterpret_cast<GetValueUint64>(g_engine.matchmaking + 0x30c90);
    unsigned chosen = 0;
    if (hasLaunchRoster) {
        for (std::size_t index = 0; index < launch.count; ++index) {
            const int identity = launch.players[index].assigned;
            if (coop_slots::IsLobbyAvatar(identity)) chosen |= 1u << identity;
        }
    }
    VisitMemberPlayers(settings, [&](void* player, int identity) noexcept {
        if (hasLaunchRoster) {
            const auto xuid = getId(player, "xuid", 0);
            const auto end = launch.players.begin() + launch.count;
            const auto preference = std::find_if(launch.players.begin(), end, [xuid](const auto& item) {
                return item.xuid == xuid;
            });
            if (preference == end) return;
            identity = preference->assigned;
        }
        if (!coop_slots::IsLobbyAvatar(identity) || *playerNames[identity]) return;
        chosen |= 1u << identity;
        strncpy_s(playerNames[identity], g_engine.readString(player, "name", ""), _TRUNCATE);
    });

    const char* stockNames[coop_slots::kLobbyAvatarCount]{};
    unsigned stockPlayers = 0;
    for (std::size_t slot = 0; !hasLaunchRoster && slot < std::size(base); ++slot) {
        auto& name = base[slot];
        name[sizeof(name) - 1] = '\0';
        const int identity = stockOrder[slot];
        bool reused = false;
        if (*name && *name != '#') {
            for (std::size_t other = 0; other < std::size(playerNames); ++other) {
                if (other != static_cast<std::size_t>(identity) && *playerNames[other] &&
                    std::strncmp(name, playerNames[other], sizeof(name) - 1) == 0) reused = true;
            }
            if (!reused) {
                stockPlayers |= 1u << identity;
                stockNames[identity] = name;
            }
        }
    }

    const auto roster = coop_slots::PlanLoadingRoster(firstGame ? 1 : 2, slots, chosen, stockPlayers);
    if (roster.count != slots) return;
    constexpr const char* localizedNames[] = {
        "#L4D360UI_Multiplayer_Spray_Nick", "#L4D360UI_Multiplayer_Spray_Rochelle",
        "#L4D360UI_Multiplayer_Spray_Coach", "#L4D360UI_Multiplayer_Spray_Ellis",
        "#L4D360UI_Multiplayer_Spray_Bill", "#L4D360UI_Multiplayer_Spray_Zoey",
        "#L4D360UI_Multiplayer_Spray_Francis", "#L4D360UI_Multiplayer_Spray_Louis"
    };
    constexpr const char* fallbackNames[] = {"Nick", "Rochelle", "Coach", "Ellis",
                                             "Bill", "Zoey", "Francis", "Louis"};
    LoadingCast cast;
    for (int slot = 0; slot < roster.count; ++slot) {
        const int identity = roster.identities[slot];
        if (!cast.Append(playerNames[identity], localizedNames[identity]) && !cast.Append(stockNames[identity]) &&
            !cast.Append(localizedNames[identity]) &&
            !cast.Append(fallbackNames[identity])) return;
    }
    SetLoadingRoster(panel, roster.count, cast);
}

void __fastcall BuildLoadingPoster(void* panel, void*) noexcept {
    const auto original = reinterpret_cast<LayoutPanel>(g_engine.gameUi + kStockLoadingPoster);
    original(panel);
    UpdateLoadingCast(panel);
}

Panel SettingsCategory(void* self) noexcept {
    return Field<unsigned char>(self, 0x2cc) != 0 || CurrentSession()
        ? Panel::EditSettings : Panel::CreateSettings;
}

void __fastcall SettingsLayout(void* self, void*) noexcept {
    g_engine.originalSettingsLayout(self);
    if (!g_refreshingControls && g_engine.onCommand) {
        g_refreshingControls = true;
        g_engine.onCommand(SettingsCategory(self), self, "NekoExtendedLobbyRefresh");
        g_refreshingControls = false;
    }
}

void __fastcall SettingsClose(void* self, void*) noexcept {
    if (!g_inCreateCommand && g_engine.onCommand) {
        g_engine.onCommand(SettingsCategory(self), self, "NekoExtendedLobbyClose");
    }
    g_toggleLabel = nullptr;
    g_engine.originalSettingsClose(self);
}

void __fastcall SettingsCommand(void* self, void*, const char* command) noexcept {
    const auto category = SettingsCategory(self);
    if (g_engine.onCommand && g_engine.onCommand(category, self, command)) return;

    const bool creates = category == Panel::CreateSettings &&
                         (Is(command, "Create") || Is(command, "Done") || Is(command, "StartLobby"));
    const bool previousCommand = g_inCreateCommand;
    const bool preparedPreviously = g_preparedDraft;
    if (creates) {
        g_inCreateCommand = true;
        g_preparedDraft = false;
    }
    g_engine.originalSettings(self, command);
    g_inCreateCommand = previousCommand;
    g_preparedDraft = preparedPreviously;
}

void __fastcall LobbyCommand(void* self, void*, const char* command) noexcept {
    if (g_engine.onCommand && g_engine.onCommand(Panel::Lobby, self, command)) return;
    g_engine.originalLobby(self, command);
}

void Prepare(void* settings) noexcept {
    if (g_inCreateCommand && !g_preparedDraft && settings && g_engine.beforeCreate) {
        g_preparedDraft = true;
        g_engine.beforeCreate(settings);
    }
}

void __fastcall CreateSession(void* self, void*, void* settings) noexcept {
    LobbyAccess access;
    if (!g_inCreateCommand || g_preparedDraft || !PrivateCoop(settings, access)) {
        Prepare(settings);
        g_engine.originalCreate(self, settings);
        return;
    }

    // The native online host copies the incoming settings during construction.
    // Keep the GameSettings panel's draft untouched across cancel and retry.
    const auto draft = g_engine.clone(settings);
    if (!draft) {
        Prepare(settings);
        g_engine.originalCreate(self, settings);
        return;
    }

    g_editableDraft = draft;
    Prepare(draft);
    g_editableDraft = nullptr;
    g_engine.originalCreate(self, draft);
    g_engine.destroy(draft);
}

void __fastcall TitleSettings(void* self, void*, void* settings, const char* role) noexcept {
    g_engine.originalInitializeTitleSettings(self, settings, role);
    LobbyAccess access;
    if (!g_inCreateCommand || !g_preparedDraft || !Is(role, "host") ||
        !PrivateCoop(settings, access) || g_engine.readInt(settings, kOptInKey, 0) != 1) return;

    // Native initialization sets a mode default before it starts creating the Steam lobby.
    const int slots = g_engine.readInt(settings, kSelectedSlotsKey, 0);
    if (slots >= 4 && slots <= 8) g_engine.writeInt(settings, "Members/numSlots", slots);
}

struct Hook {
    void** slot;
    void* stock;
    void* replacement;
};

bool Replace(const Hook& hook, bool install) noexcept {
    DWORD previousProtection = 0;
    if (!VirtualProtect(hook.slot, sizeof(*hook.slot), PAGE_READWRITE, &previousProtection)) return false;
    void* expected = install ? hook.stock : hook.replacement;
    void* value = install ? hook.replacement : hook.stock;
    const bool replaced = InterlockedCompareExchangePointer(hook.slot, value, expected) == expected;
    DWORD ignored = 0;
    VirtualProtect(hook.slot, sizeof(*hook.slot), previousProtection, &ignored);
    return replaced;
}

template <typename Original, typename Replacement>
Hook MakeHook(const unsigned char* module, std::size_t table, unsigned index,
              Original stock, Replacement replacement) noexcept {
    auto** slot = reinterpret_cast<void**>(const_cast<unsigned char*>(module + table + index * sizeof(void*)));
    return {slot, reinterpret_cast<void*>(stock), reinterpret_cast<void*>(replacement)};
}

struct AvatarCall {
    std::size_t instruction;
    std::size_t original;
    MapAvatar replacement;
};

// These are the two roster image calls and the character menu's name/image
// calls. The shared renderers and their GameSettings callers stay untouched.
constexpr AvatarCall kAvatarCalls[] = {
    {0x4cf80, kStockPortraitMapper, &MapLobbyPortrait},
    {0x4e593, kStockPortraitMapper, &MapLobbyPortrait},
    {0x4dfe2, kStockPortraitMapper, &MapLobbyPortrait},
    {0x4df5f, kStockAvatarNameMapper, &MapLobbyAvatarName}
};

bool ReplaceDirectCall(const unsigned char* module, std::size_t offset, std::size_t original,
                       std::uintptr_t replacementAddress, bool install) noexcept {
    const auto instruction = reinterpret_cast<std::uintptr_t>(module + offset);
    const auto next = instruction + 5;
    const auto from = reinterpret_cast<std::uintptr_t>(module + original);
    const auto to = replacementAddress;
    const auto expectedOperand = static_cast<std::uint32_t>((install ? from : to) - next);
    const auto replacementOperand = static_cast<std::uint32_t>((install ? to : from) - next);
    if (Field<unsigned char>(module, offset) != 0xe8) return false;

    // Swap a naturally aligned word atomically while preserving its adjacent
    // instructions. None of these relative operands crosses a word boundary.
    const auto wordAddress = (instruction + 1) & ~std::uintptr_t{7};
    const auto operandOffset = instruction + 1 - wordAddress;
    static_assert(sizeof(LONG64) == 8);
    if (operandOffset + sizeof(expectedOperand) > sizeof(LONG64)) return false;
    auto* word = reinterpret_cast<LONG64*>(wordAddress);
    if (!Readable(word, sizeof(*word))) return false;
    const auto expected = Field<LONG64>(word, 0);
    std::uint32_t currentOperand{};
    std::memcpy(&currentOperand, reinterpret_cast<const unsigned char*>(&expected) + operandOffset,
                sizeof(currentOperand));
    if (currentOperand != expectedOperand) return false;
    auto replacement = expected;
    std::memcpy(reinterpret_cast<unsigned char*>(&replacement) + operandOffset,
                &replacementOperand, sizeof(replacementOperand));

    DWORD previousProtection = 0;
    if (!VirtualProtect(word, sizeof(*word), PAGE_EXECUTE_READWRITE, &previousProtection)) return false;
    const bool replaced = InterlockedCompareExchange64(word, replacement, expected) == expected;
    if (replaced) FlushInstructionCache(GetCurrentProcess(), word, sizeof(*word));
    DWORD ignored = 0;
    VirtualProtect(word, sizeof(*word), previousProtection, &ignored);
    return replaced;
}

bool ReplaceAvatarCall(const unsigned char* module, const AvatarCall& call, bool install) noexcept {
    return ReplaceDirectCall(module, call.instruction, call.original,
                             reinterpret_cast<std::uintptr_t>(call.replacement), install);
}

void* FindControl(void* panel, const char* name, std::size_t expectedTable) noexcept {
    const auto find = reinterpret_cast<FindPanel>(g_engine.gameUi + 0xceb70);
    const auto control = find(panel, name, false);
    return TypeIs(control, g_engine.gameUi, expectedTable) ? control : nullptr;
}

void SelectButton(void* button, bool selected) noexcept {
    const auto isSelected = reinterpret_cast<ReadPanelState>(g_engine.gameUi + 0xe5f40);
    if (isSelected(button) != selected) {
        const auto setSelected = reinterpret_cast<SetPanelState>(g_engine.gameUi + 0xe5ce0);
        setSelected(button, selected);
    }
}

void EnableButton(void* button, bool enabled) noexcept {
    const auto isEnabled = reinterpret_cast<ReadPanelState>(g_engine.gameUi + 0xca840);
    if (isEnabled(button) != enabled) {
        const auto setEnabled = reinterpret_cast<SetPanelState>(g_engine.gameUi + 0xe30e0);
        setEnabled(button, enabled);
    }
}

void EnsureLocale() noexcept {
    if (g_attemptedLocale) return;
    const auto localizer = Field<void*>(g_engine.gameUi, 0x221598);
    const auto table = Field<void*>(localizer, 0);
    const auto addFile = Field<AddLocaleFile>(table, 0);
    if (!addFile) return;
    g_attemptedLocale = true;
    addFile(localizer, "resource/neko_extended_lobby_%language%.txt", nullptr, false);
}

const char* LocalizedOr(const char* token, const char* fallback) noexcept {
    const auto localizer = Field<void*>(g_engine.gameUi, 0x221598);
    const auto table = Field<void*>(localizer, 0);
    const auto find = Field<FindLocaleText>(table, 2 * sizeof(void*));
    return find && find(localizer, token) ? token : fallback;
}

void AddControlGroup(void* panel, const char* path) noexcept {
    const auto group = Field<void*>(panel, 0x154);
    if (!TypeIs(group, g_engine.gameUi, kBuildGroupTable) || Field<void*>(group, 0x70) != panel) return;
    const auto filesystem = static_cast<unsigned char*>(Field<void*>(g_engine.gameUi, 0x221504));
    if (!Readable(filesystem, 2 * sizeof(void*))) return;
    EnsureLocale();

    const auto allocate = reinterpret_cast<AllocateKeyValues>(g_engine.gameUi + 0xc0af0);
    const auto construct = reinterpret_cast<ConstructKeyValues>(g_engine.gameUi + 0xc0e40);
    const auto load = reinterpret_cast<LoadKeyValuesFile>(g_engine.gameUi + 0xc39a0);
    const auto apply = reinterpret_cast<SessionOperation>(g_engine.gameUi + 0x10c300);
    const auto destroy = reinterpret_cast<DeleteKeyValues>(g_engine.gameUi + 0xc2000);
    const auto keys = allocate(0x2c);
    if (!keys) return;
    construct(keys, path, nullptr, false);
    if (load(keys, filesystem + sizeof(void*), path, "GAME")) {
        // BuildGroup::ApplySettings touches only named child controls. Applying the
        // independent resource through LoadControlSettings would delete stock/VPK controls.
        apply(group, keys);
    }
    destroy(keys);
}

void __fastcall SettingsScheme(void* self, void*, void* scheme) noexcept {
    g_engine.originalSettingsScheme(self, scheme);
    if (SettingsCategory(self) != Panel::CreateSettings) return;
    const auto draft = Field<void*>(self, 0x2c4);
    if (!Readable(draft, 0x2c) || !Is(g_engine.readString(draft, "Game/mode", ""), "coop")) return;
    if (!FindControl(self, "NekoExtendedLobbyToggle", kButtonTable)) AddControlGroup(self, kCreateControls);
    g_toggleLabel = nullptr;
    if (g_engine.onCommand) g_engine.onCommand(Panel::CreateSettings, self, "NekoExtendedLobbyRefresh");
}

void* PortraitMessage(void* lobby, const PortraitControl& portrait) noexcept {
    const auto button = FindControl(lobby, portrait.existingName, kStandardButtonTable);
    auto* message = Field<void*>(button, 0x1b4);
    const auto getName = reinterpret_cast<ReadKeyValuesName>(g_engine.gameUi + 0xc05c0);
    return Readable(message, 0x2c) && Is(getName(message), "Command") ? message : nullptr;
}

void RestorePortraitCommands(void* lobby) noexcept {
    if (g_adaptedPortraitPanel != lobby) return;
    const auto writeString = reinterpret_cast<SetValueString>(g_engine.gameUi + 0xc1be0);
    for (std::size_t index = 0; index < sizeof(kPortraits) / sizeof(kPortraits[0]); ++index) {
        auto& original = g_originalPortraitCommands[index];
        if (original.message && PortraitMessage(lobby, kPortraits[index]) == original.message &&
            Is(g_engine.readString(original.message, "command", ""), kPortraits[index].avatarCommand)) {
            writeString(original.message, "command", original.original);
        }
        original = {};
    }
    g_adaptedPortraitPanel = nullptr;
}

void ConfigurePortraits(void* lobby) noexcept {
    if (g_adaptedPortraitPanel == lobby) return;
    for (auto& original : g_originalPortraitCommands) original = {};
    g_adaptedPortraitPanel = lobby;

    bool missingPortrait = false;
    const auto writeString = reinterpret_cast<SetValueString>(g_engine.gameUi + 0xc1be0);
    for (std::size_t index = 0; index < sizeof(kPortraits) / sizeof(kPortraits[0]); ++index) {
        const auto& portrait = kPortraits[index];
        const auto message = PortraitMessage(lobby, portrait);
        if (!message) {
            missingPortrait = true;
            continue;
        }
        const auto current = g_engine.readString(message, "command", "");
        if (Is(current, portrait.avatarCommand) || _strnicmp(current, "character_", 10) != 0) continue;
        auto& original = g_originalPortraitCommands[index];
        if (strcpy_s(original.original, current) == 0) {
            original.message = message;
            writeString(message, "command", portrait.avatarCommand);
        }
    }

    if (!missingPortrait || g_attemptedPortraitPanel == lobby) return;
    g_attemptedPortraitPanel = lobby;
    AddControlGroup(lobby, kFallbackPortraits);
    const auto setVisible = reinterpret_cast<SetPanelState>(g_engine.gameUi + 0xca750);
    for (const auto& portrait : kPortraits) {
        if (!PortraitMessage(lobby, portrait)) continue;
        if (const auto button = FindControl(lobby, portrait.fallbackName, kStandardButtonTable)) {
            setVisible(button, false);
        }
        char imageName[64]{};
        std::snprintf(imageName, sizeof(imageName), "%sPortrait", portrait.fallbackName);
        const auto find = reinterpret_cast<FindPanel>(g_engine.gameUi + 0xceb70);
        if (const auto image = find(lobby, imageName, false)) setVisible(image, false);
    }
}

void AnchorRosterControls(void* lobby, int slots) noexcept {
    const auto list = Field<void*>(lobby, 0x620);
    if (!TypeIs(list, g_engine.gameUi, kPlayersListTable)) return;
    void* controls[] = {
        FindControl(lobby, "NekoExtendedLobbyRosterCaption", kLabelTable),
        FindControl(lobby, "NekoExtendedLobbyDecrease", kButtonTable),
        FindControl(lobby, "NekoExtendedLobbyRosterLabel", kLabelTable),
        FindControl(lobby, "NekoExtendedLobbyIncrease", kButtonTable)
    };
    for (const auto control : controls) {
        if (!control) return;
    }
    struct Bounds { int x, y, width, height; };
    const auto getBounds = reinterpret_cast<GetPanelBounds>(g_engine.gameUi + 0xcb590);
    const auto read = [getBounds](void* panel) noexcept {
        Bounds bounds{};
        getBounds(panel, bounds.x, bounds.y, bounds.width, bounds.height);
        return bounds;
    };
    const auto roster = read(list);
    const auto caption = read(controls[0]);
    const auto last = read(controls[3]);
    const auto frame = read(lobby);
    if (caption.height <= 0 || roster.width <= 0 || frame.width <= 0 || frame.height <= 0) return;

    // Stock roster rows are 28 units tall in SurvivorListItem.res. Leave room
    // for VGUI list padding and use the controls' current proportional scale.
    const int belowRows = roster.y + (caption.height * (slots * 28 + 10) + 8) / 16;
    const bool fitsBelow = belowRows + caption.height <= frame.height;
    const int x = fitsBelow ? roster.x : roster.x + roster.width + caption.height / 2;
    const int y = fitsBelow ? belowRows : roster.y;
    const int deltaX = x - caption.x;
    const int deltaY = y - caption.y;
    if (y < 0 || x < 0 || last.x + deltaX + last.width > frame.width || (!deltaX && !deltaY)) return;

    const auto setBounds = reinterpret_cast<SetPanelBounds>(g_engine.gameUi + 0xcb920);
    for (const auto control : controls) {
        const auto bounds = read(control);
        setBounds(control, bounds.x + deltaX, bounds.y + deltaY, bounds.width, bounds.height);
    }
}

void RefreshLobbyPresentation(void* lobby, bool rebuildRoster) noexcept {
    if (g_refreshingLobby || !TypeIs(lobby, g_engine.gameUi, kLobbyTable)) return;
    Room room;
    const auto host = ReadHostRoom(room);
    const auto session = host ? host : ReadClientRoom(room);
    if (!session || !room.extended || Field<void*>(lobby, 0x2f0) != Field<void*>(session, 8)) return;

    g_refreshingLobby = true;
    ConfigurePortraits(lobby);
    const auto list = Field<void*>(lobby, 0x620);
    if (rebuildRoster && TypeIs(list, g_engine.gameUi, kPlayersListTable)) {
        const auto count = reinterpret_cast<CountRosterRows>(g_engine.gameUi + 0x57e20);
        if (count(list) != room.slots) {
            const auto rebuild = reinterpret_cast<LayoutPanel>(g_engine.gameUi + 0x4fa40);
            const auto refresh = reinterpret_cast<LayoutPanel>(g_engine.gameUi + 0x4fc30);
            rebuild(lobby);
            refresh(lobby);
        }
    }

    // The stock lobby applies its two-team readiness rule to any capacity above four.
    // The original host StartGame command and our lock and Steam checks still apply.
    if (host && room.slots > 4) {
        if (const auto start = FindControl(lobby, "BtnStartGame", kButtonTable)) EnableButton(start, true);
    }
    g_refreshingLobby = false;
}

void __fastcall LobbyScheme(void* self, void*, void* scheme) noexcept {
    RestorePortraitCommands(self);
    g_engine.originalLobbyScheme(self, scheme);
    g_rosterLabel = nullptr;
    g_attemptedRosterPanel = nullptr;
    g_attemptedPortraitPanel = nullptr;
    RefreshLobbyPresentation(self, true);
    if (g_engine.onCommand) g_engine.onCommand(Panel::Lobby, self, "NekoExtendedLobbyRefresh");
}

void __fastcall LobbyEvent(void* listener, void*, void* event) noexcept {
    const auto getName = reinterpret_cast<ReadKeyValuesName>(g_engine.gameUi + 0xc05c0);
    const auto name = Readable(event, 0x2c) ? getName(event) : nullptr;
    const auto state = Is(name, "OnMatchSessionUpdate") ? g_engine.readString(event, "state", "") : nullptr;
    const bool updated = Is(state, "updated");
    const bool ready = Is(state, "ready");
    const bool memberChanged = Is(name, "OnPlayerUpdated") || Is(name, "OnPlayerRemoved");
    const bool rebuildRoster = updated && g_engine.readInt(event, "Update/Members/numSlots", 0) != 0;
    auto* lobby = static_cast<unsigned char*>(listener) - kLobbyEventOffset;
    if (Is(state, "closed") && TypeIs(lobby, g_engine.gameUi, kLobbyTable)) RestorePortraitCommands(lobby);
    g_engine.originalLobbyEvent(listener, event);
    if (!g_refreshingLobby && (updated || ready || memberChanged)) {
        RefreshLobbyPresentation(lobby, ready || rebuildRoster);
        if (g_engine.onCommand && TypeIs(lobby, g_engine.gameUi, kLobbyTable)) {
            g_engine.onCommand(Panel::Lobby, lobby, "NekoExtendedLobbyRefresh");
        }
    }
}

} // namespace

bool Install(OnCommand onCommand, BeforeCreate beforeCreate) noexcept {
    if (g_installed) return true;
    if (!onCommand || !beforeCreate) return false;
    static_assert(sizeof(void*) == 4, "The game client uses the x86 ABI.");
    const auto* ui = reinterpret_cast<const unsigned char*>(GetModuleHandleW(L"gameui.dll"));
    const auto* mm = reinterpret_cast<const unsigned char*>(GetModuleHandleW(L"matchmaking.dll"));
    if (!Identify(ui, mm)) return false;

    g_engine = {ui, mm, reinterpret_cast<PanelCommand>(ui + 0x56080),
                reinterpret_cast<LayoutPanel>(ui + 0x542b0),
                reinterpret_cast<LayoutPanel>(ui + 0x53650),
                reinterpret_cast<SessionOperation>(ui + 0x55a40),
                reinterpret_cast<PanelCommand>(ui + 0x4f4a0),
                reinterpret_cast<SessionOperation>(ui + 0x50d30),
                reinterpret_cast<SessionOperation>(ui + 0x50e20),
                reinterpret_cast<SessionOperation>(mm + 0x1bd90),
                reinterpret_cast<InitializeTitleSettings>(mm + 0x5a00),
                reinterpret_cast<SessionOperation>(mm + 0x231d0),
                reinterpret_cast<AllocateKeyValues>(mm + 0x305a0),
                reinterpret_cast<ConstructKeyValues>(mm + 0x309b0),
                reinterpret_cast<CloneKeyValues>(mm + 0x31000),
                reinterpret_cast<DeleteKeyValues>(mm + 0x31230),
                reinterpret_cast<GetValueString>(mm + 0x31ee0),
                reinterpret_cast<GetValueInt>(mm + 0x30c10),
                reinterpret_cast<SetValueInt>(mm + 0x30f40), onCommand, beforeCreate};

    // Local private and friends-only lobbies use CreateSession. Leave the separate
    // MatchSession entry alone so ordinary searches and optional matchmaking mods own it.
    const Hook hooks[] = {
        MakeHook(mm, kTitleSettingsTable, kInitializeTitleSettings,
                 g_engine.originalInitializeTitleSettings, &TitleSettings),
        MakeHook(mm, kFrameworkTable, kCreateSession, g_engine.originalCreate, &CreateSession),
        MakeHook(ui, kLobbyTable, kPanelCommand, g_engine.originalLobby, &LobbyCommand),
        MakeHook(ui, kLobbyTable, kApplyLobbyScheme, g_engine.originalLobbyScheme, &LobbyScheme),
        MakeHook(ui, kLobbyEventTable, 0, g_engine.originalLobbyEvent, &LobbyEvent),
        MakeHook(ui, kSettingsTable, kSettingsLayout, g_engine.originalSettingsLayout, &SettingsLayout),
        MakeHook(ui, kSettingsTable, kSettingsClose, g_engine.originalSettingsClose, &SettingsClose),
        MakeHook(ui, kSettingsTable, kApplySettingsScheme, g_engine.originalSettingsScheme, &SettingsScheme),
        MakeHook(ui, kSettingsTable, kPanelCommand, g_engine.originalSettings, &SettingsCommand)
    };
    std::size_t installed = 0;
    for (const auto& hook : hooks) {
        if (!Replace(hook, true)) {
            while (installed > 0) Replace(hooks[--installed], false);
            return false;
        }
        ++installed;
    }
    std::size_t redirected = 0;
    for (const auto& call : kAvatarCalls) {
        if (!ReplaceAvatarCall(ui, call, true)) {
            while (redirected > 0) ReplaceAvatarCall(ui, kAvatarCalls[--redirected], false);
            while (installed > 0) Replace(hooks[--installed], false);
            return false;
        }
        ++redirected;
    }
    if (!ReplaceDirectCall(ui, kLoadingPosterCall, kStockLoadingPoster,
                           reinterpret_cast<std::uintptr_t>(&BuildLoadingPoster), true)) {
        while (redirected > 0) ReplaceAvatarCall(ui, kAvatarCalls[--redirected], false);
        while (installed > 0) Replace(hooks[--installed], false);
        return false;
    }
    g_installed = true;
    return true;
}

bool ReadRoom(Room& room) noexcept {
    return ReadHostRoom(room) != nullptr;
}

bool ReadGuestRoom(Room& room) noexcept {
    return ReadClientRoom(room) != nullptr;
}

bool ReadLaunchAvatars(std::uint64_t expectedLobbyId, LaunchAvatars& out) noexcept {
    out = {};
    Room room;
    const auto session = ReadHostRoom(room);
    if (!session || !room.extended || room.id != expectedLobbyId) return false;

    LaunchAvatars captured;
    const auto getId = reinterpret_cast<GetValueUint64>(g_engine.matchmaking + 0x30c90);
    // StartGame captures this before the stock game converts random choices
    // to temporary avatar values. The "character_" control stores no avatar.
    if (!VisitMemberPlayers(Field<void*>(session, 8), [&](void* player, int identity) noexcept {
        const auto xuid = getId(player, "xuid", 0);
        if (!xuid) return;
        for (std::size_t index = 0; index < captured.count; ++index) {
            if (captured.players[index].xuid == xuid) return;
        }
        captured.players[captured.count++] = {xuid, identity};
    }) || captured.count == 0) return false;

    out = captured;
    return true;
}

bool IsActiveLaunchLobby(std::uint64_t expectedLobbyId) noexcept {
    return expectedLobbyId && ActiveLaunchSettings(expectedLobbyId);
}

bool ApplyLayout(std::uint64_t expectedLobbyId, int slots) noexcept {
    Room room;
    const auto session = ReadHostRoom(room);
    if (!session || !room.extended || room.id != expectedLobbyId ||
        slots < 2 || slots > 8 || slots < room.members) return false;
    if (slots == room.slots) return true;

    const auto patch = g_engine.allocate(0x2c);
    if (!patch) return false;
    g_engine.construct(patch, "Update", nullptr, false);
    g_engine.writeInt(patch, "Update/Members/numSlots", slots);
    g_engine.updateSession(session, patch);
    g_engine.destroy(patch);
    return ReadRoom(room) && room.id == expectedLobbyId && room.slots == slots;
}

bool IsPrivateCoopDraft(void* draftSettings) noexcept {
    LobbyAccess access;
    return PrivateCoop(draftSettings, access);
}

bool SetDraftLimit(void* draftSettings, int slots) noexcept {
    if (draftSettings != g_editableDraft || !g_inCreateCommand || !g_preparedDraft ||
        !IsPrivateCoopDraft(draftSettings) || slots < 4 || slots > 8) {
        return false;
    }
    g_engine.writeInt(draftSettings, "Members/numSlots", slots);
    g_engine.writeInt(draftSettings, kOptInKey, 1);
    g_engine.writeInt(draftSettings, kSelectedSlotsKey, slots);
    return g_engine.readInt(draftSettings, "Members/numSlots", 0) == slots &&
           g_engine.readInt(draftSettings, kOptInKey, 0) == 1 &&
           g_engine.readInt(draftSettings, kSelectedSlotsKey, 0) == slots;
}

void UpdatePanel(void* panel, bool optedIn) noexcept {
    if (!TypeIs(panel, g_engine.gameUi, kSettingsTable)) return;
    const bool creating = SettingsCategory(panel) == Panel::CreateSettings;
    if (auto* toggle = FindControl(panel, "NekoExtendedLobbyToggle", kButtonTable)) {
        const auto setVisible = reinterpret_cast<SetPanelState>(g_engine.gameUi + 0xca750);
        setVisible(toggle, creating);
        SelectButton(toggle, optedIn);
        if (g_toggleLabel != toggle || g_toggleLabelEnabled != optedIn) {
            const auto setText = reinterpret_cast<PanelCommand>(g_engine.gameUi + 0xe2ed0);
            setText(toggle, optedIn ? LocalizedOr("#Neko_ExtendedLobby_Enabled", "Extended lobby on")
                                    : LocalizedOr("#Neko_ExtendedLobby_Disabled", "Extended lobby off"));
            g_toggleLabel = toggle;
            g_toggleLabelEnabled = optedIn;
        }
    }
}

void UpdateRosterControls(void* lobby, bool canResize, int slots, int occupancy) noexcept {
    if (!TypeIs(lobby, g_engine.gameUi, kLobbyTable)) return;
    const bool visible = slots >= 2 && slots <= 8 && occupancy >= 1 && occupancy <= 8;
    const bool showButtons = visible && canResize && TypeIs(CurrentSession(), g_engine.matchmaking, kHostTable);
    if (visible && g_attemptedRosterPanel != lobby && !FindControl(lobby, "NekoExtendedLobbyRosterLabel", kLabelTable)) {
        g_attemptedRosterPanel = lobby;
        AddControlGroup(lobby, kRosterControls);
        if (const auto caption = FindControl(lobby, "NekoExtendedLobbyRosterCaption", kLabelTable)) {
            const auto setText = reinterpret_cast<PanelCommand>(g_engine.gameUi + 0xe2ed0);
            setText(caption, LocalizedOr("#Neko_ExtendedLobby_Slots", "Lobby slots"));
        }
    }
    const auto setVisible = reinterpret_cast<SetPanelState>(g_engine.gameUi + 0xca750);
    if (const auto decrease = FindControl(lobby, "NekoExtendedLobbyDecrease", kButtonTable)) {
        setVisible(decrease, showButtons);
        EnableButton(decrease, showButtons && slots > 2 && slots > occupancy);
    }
    if (const auto increase = FindControl(lobby, "NekoExtendedLobbyIncrease", kButtonTable)) {
        setVisible(increase, showButtons);
        EnableButton(increase, showButtons && slots < 8);
    }
    if (const auto caption = FindControl(lobby, "NekoExtendedLobbyRosterCaption", kLabelTable)) {
        setVisible(caption, visible);
    }
    const auto label = FindControl(lobby, "NekoExtendedLobbyRosterLabel", kLabelTable);
    if (!label) return;
    setVisible(label, visible);
    if (visible && (g_rosterLabel != label || g_rosterSlots != slots || g_rosterOccupancy != occupancy)) {
        if (g_rosterLabel != label || g_rosterSlots != slots) AnchorRosterControls(lobby, slots);
        char text[16]{};
        std::snprintf(text, sizeof(text), "%d / %d", occupancy, slots);
        const auto setText = reinterpret_cast<PanelCommand>(g_engine.gameUi + 0xe2ed0);
        setText(label, text);
        g_rosterLabel = label;
        g_rosterSlots = slots;
        g_rosterOccupancy = occupancy;
    }
}

} // namespace extended_lobby::native
