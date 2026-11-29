#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "../extended_lobby.hpp"
#include "../native_lobby.hpp"

#include <cassert>
#include <cstdio>

namespace {

using namespace extended_lobby;
using namespace extended_lobby::native;

struct DraftSettings {
    bool local = true;
    bool extended = false;
    int slots = 4;
};

OnCommand onCommand;
BeforeCreate beforeCreate;
Room room{0x123456789ull, 4, 1, LobbyAccess::FriendsOnly, false};
int steamSlots = 4;
bool owner = true;
bool guest = false;
bool nativeAccepts = true;
bool steamAccepts = true;
bool delayed = false;
bool avatarAvailable = true;
LaunchAvatars avatarFixture;
int nativeWrites = 0;
int shownSlots = 0;
int shownMembers = 0;
bool controlsEnabled = false;

} // namespace

namespace extended_lobby::native {

bool Install(OnCommand command, BeforeCreate create) noexcept {
    onCommand = command;
    beforeCreate = create;
    return true;
}

bool ReadRoom(Room& out) noexcept {
    out = room;
    return !guest;
}

bool ReadGuestRoom(Room& out) noexcept {
    out = room;
    return guest;
}

bool IsActiveLaunchLobby(std::uint64_t id) noexcept {
    return !guest && room.extended && id == room.id;
}

bool ReadLaunchAvatars(std::uint64_t id, LaunchAvatars& out) noexcept {
    if (!IsActiveLaunchLobby(id) || !avatarAvailable) return false;
    if (avatarFixture.count) {
        out = avatarFixture;
        return true;
    }
    out.players[0] = {0x0110000100000001ull, 4};
    out.count = 1;
    return true;
}

bool ApplyLayout(std::uint64_t id, int slots) noexcept {
    ++nativeWrites;
    if (!nativeAccepts || slots < room.members || id != room.id) return false;
    room.slots = slots;
    return true;
}

bool IsPrivateCoopDraft(void* settings) noexcept {
    return static_cast<DraftSettings*>(settings)->local;
}

bool SetDraftLimit(void* settings, int slots) noexcept {
    auto& draft = *static_cast<DraftSettings*>(settings);
    draft.extended = true;
    draft.slots = slots;
    return true;
}

void UpdatePanel(void*, bool) noexcept {}

void UpdateRosterControls(void*, bool enabled, int slots, int members) noexcept {
    controlsEnabled = enabled;
    shownSlots = slots;
    shownMembers = members;
}

} // namespace extended_lobby::native

namespace extended_lobby {

SteamLobby ConnectSteamLobby() noexcept { return SteamLobby{}; }

SteamResult SteamLobby::Read(LobbyRef lobby, SteamLobbyState& state) const noexcept {
    if (!owner || lobby.id != room.id) return SteamResult::NotOwner;
    state = {room.members, steamSlots};
    return SteamResult::Ok;
}

SteamResult SteamLobby::SetLimit(LobbyRef lobby, int expected, int size, SteamLobbyState& state) const noexcept {
    const auto outcome = Read(lobby, state);
    if (outcome != SteamResult::Ok) return outcome;
    if (expected != state.limit) return SteamResult::StaleLimit;
    if (!steamAccepts) return SteamResult::Rejected;
    if (delayed) return SteamResult::ChangeUnconfirmed;
    steamSlots = size;
    state.limit = size;
    return SteamResult::Ok;
}

} // namespace extended_lobby

int wmain(int argc, wchar_t** argv) {
    assert(InstallExtendedLobby(nullptr));
    int createPanel = 0;
    DraftSettings draft;
    beforeCreate(&draft);
    assert(!draft.extended && draft.slots == 4);
    assert(onCommand(Panel::CreateSettings, &createPanel, "ExtendedLobbyToggle"));
    beforeCreate(&draft);
    assert(draft.extended && draft.slots == 4);
    DraftSettings nextRoom;
    beforeCreate(&nextRoom);
    assert(!nextRoom.extended && nextRoom.slots == 4);

    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyIncrease"));
    assert(room.slots == 4 && steamSlots == 4 && nativeWrites == 0);
    assert(!controlsEnabled && shownSlots == 0);
    room.extended = true;
    for (int slots = 3; slots >= 2; --slots) {
        assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyDecrease"));
        assert(room.slots == slots && steamSlots == slots);
    }
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyDecrease"));
    assert(room.slots == 2 && steamSlots == 2 && nativeWrites == 2);
    for (int slots = 3; slots <= 8; ++slots) {
        assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyIncrease"));
        assert(room.slots == slots && steamSlots == slots);
        assert(controlsEnabled && shownSlots == slots && shownMembers == 1);
    }
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyIncrease"));
    assert(room.slots == 8 && steamSlots == 8 && nativeWrites == 8);
    room.members = 8;
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyDecrease"));
    assert(room.slots == 8 && steamSlots == 8 && nativeWrites == 8 && shownMembers == 8);
    room.members = 5;
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyDecrease"));
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyDecrease"));
    assert(room.slots == 6 && steamSlots == 6 && nativeWrites == 10);

    steamAccepts = false;
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyIncrease"));
    assert(room.slots == 6 && steamSlots == 6 && nativeWrites == 12);
    steamAccepts = true;
    nativeAccepts = false;
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyIncrease"));
    assert(room.slots == 6 && steamSlots == 6 && nativeWrites == 13);
    nativeAccepts = true;
    delayed = true;
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyIncrease"));
    assert(room.slots == 7 && steamSlots == 6);
    assert(onCommand(Panel::Lobby, nullptr, "StartGame"));
    LaunchOptions launch;
    assert(!ConsumeLaunchOptions(launch));
    steamSlots = 7;
    delayed = false;
    assert(!onCommand(Panel::Lobby, nullptr, "StartGame"));
    assert(ConsumeLaunchOptions(launch));
    assert(launch.slots == 7 && launch.avatars.count == 1 && launch.avatars.players[0].identity == 4);
    assert(!ConsumeLaunchOptions(launch));
    assert(!onCommand(Panel::Lobby, nullptr, "StartGame"));
    ++room.id;
    LaunchAvatars preview;
    assert(!PreviewLaunchAvatars(1, preview));
    assert(!ConsumeLaunchOptions(launch));

    owner = false;
    assert(onCommand(Panel::Lobby, nullptr, "StartGame"));
    assert(!ConsumeLaunchOptions(launch));
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyIncrease"));
    assert(steamSlots == 7 && room.slots == 7 && !controlsEnabled);
    guest = true;
    assert(onCommand(Panel::Lobby, nullptr, "NekoExtendedLobbyRefresh"));
    assert(!controlsEnabled && shownSlots == 7 && shownMembers == room.members);
    const int writesBeforeGuestCommands = nativeWrites;
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyDecrease"));
    assert(onCommand(Panel::Lobby, nullptr, "ExtendedLobbyIncrease"));
    assert(nativeWrites == writesBeforeGuestCommands && room.slots == 7 && steamSlots == 7);
    assert(!onCommand(Panel::Lobby, nullptr, "character_teengirl"));
    room.slots = steamSlots = 6;
    assert(onCommand(Panel::Lobby, nullptr, "NekoExtendedLobbyRefresh"));
    assert(!controlsEnabled && shownSlots == 6 && shownMembers == room.members);

    guest = false;
    owner = true;
    avatarAvailable = false;
    room.members = 1;
    for (const int slots : {2, 3}) {
        room.slots = steamSlots = slots;
        assert(!onCommand(Panel::Lobby, nullptr, "StartGame"));
        assert(ConsumeLaunchOptions(launch));
        assert(launch.slots == slots && launch.avatars.count == 0);
    }

    room.slots = steamSlots = 8;
    room.members = 8;
    avatarAvailable = true;
    constexpr int preferences[]{5, 4, 7, 6, 0, 1, 2, -1};
    for (std::size_t index = 0; index < std::size(preferences); ++index)
        avatarFixture.players[index] = {0x0110000100000001ull + index, preferences[index]};
    avatarFixture.count = std::size(preferences);
    assert(!onCommand(Panel::Lobby, nullptr, "StartGame"));
    assert(PreviewLaunchAvatars(1, preview));
    assert(preview.count == 8 && preview.survivorSet == 1);
    assert(preview.players[0].assigned == 5);
    assert(preview.players[7].identity == -1 && preview.players[7].assigned == 3);
    assert(ConsumeLaunchOptions(launch));
    LaunchAvatars repeated;
    assert(PreviewLaunchAvatars(1, repeated));
    assert(!PreviewLaunchAvatars(2, repeated));
    for (std::size_t index = 0; index < preview.count; ++index)
        assert(launch.avatars.players[index].assigned == preview.players[index].assigned);
    assert(!ConsumeLaunchOptions(launch));

    if (argc == 2) {
        const auto gameRandom = LoadLibraryExW(argv[1], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        assert(gameRandom && GetProcAddress(gameRandom, "RandomInt"));
        room.slots = steamSlots = 3;
        room.members = 3;
        avatarFixture.count = 3;
        avatarFixture.players[1].identity = -1;
        avatarFixture.players[2].identity = -1;
        for (const int set : {1, 2}) {
            assert(!onCommand(Panel::Lobby, nullptr, "StartGame"));
            assert(PreviewLaunchAvatars(set, preview));
            assert(PreviewLaunchAvatars(set, repeated));
            assert(ConsumeLaunchOptions(launch));
            assert(preview.players[0].assigned == 5 && preview.count == 3);
            assert(preview.players[1].assigned != preview.players[2].assigned);
            for (std::size_t index = 0; index < preview.count; ++index) {
                const auto chosen = preview.players[index].assigned;
                assert(chosen == repeated.players[index].assigned && chosen == launch.avatars.players[index].assigned);
                if (index != 0) assert(set == 1 ? chosen >= 4 && chosen != 5 : chosen >= 0 && chosen < 4);
            }
        }
        // The game retains vstdlib and tier0 together until process shutdown.
    }
    room.extended = false;
    assert(!onCommand(Panel::Lobby, nullptr, "StartGame"));
    assert(!ConsumeLaunchOptions(launch));
    std::puts("Extended lobby creation, authorization, resize, rejection, rollback and start checks passed.");
    std::puts("Loading preview and host launch retained the same survivor choices and campaign roster.");
}
