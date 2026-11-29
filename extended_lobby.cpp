#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "extended_lobby.hpp"

#include "extended_lobby_options.hpp"
#include "native_lobby.hpp"
#include "steam_lobby.hpp"
#include "survivor_selection.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace extended_lobby {
namespace {

using coop_slots::LobbyCommandKind;
using coop_slots::LobbyResize;
using native::Panel;
using native::Room;

// These values belong to the game's UI thread. Native lobby events all arrive there.
LobbyLog g_log = nullptr;
SteamLobby g_steam;
bool g_draftExtended = false;
void* g_draftPanel = nullptr;
std::uint64_t g_awaitingSteamRoom = 0;
int g_awaitingSteamSlots = 0;
ULONGLONG g_awaitingSteamUntil = 0;

struct PendingLaunch {
    std::uint64_t lobbyId = 0;
    ULONGLONG expiresAt = 0;
    LaunchOptions options;
    bool consumed = false;
};

SRWLOCK g_launchLock = SRWLOCK_INIT;
PendingLaunch g_pendingLaunch;

void Report(const char* text) noexcept {
    if (g_log) g_log(text);
}

void StageLaunchOptions(const Room& room) noexcept {
    LaunchOptions options;
    options.slots = room.slots;
    if (!native::ReadLaunchAvatars(room.id, options.avatars) ||
        options.avatars.count > options.avatars.players.size()) options.avatars = {};
    AcquireSRWLockExclusive(&g_launchLock);
    g_pendingLaunch = {room.id, GetTickCount64() + 180000, options, false};
    ReleaseSRWLockExclusive(&g_launchLock);
    if (options.avatars.count) {
        char message[95]{};
        std::snprintf(message, sizeof(message), "Extended lobby: retained %zu survivor preferences for map start.",
                      options.avatars.count);
        Report(message);
    }
}

void ReportLimit(int slots) noexcept {
    char message[90]{};
    std::snprintf(message, sizeof(message), "Extended lobby: Steam and game session confirmed at %d slots.", slots);
    Report(message);
}

void ResetDraft() noexcept {
    g_draftExtended = false;
    g_draftPanel = nullptr;
}

bool ReadSteam(const Room& room, SteamLobbyState& state) noexcept {
    if (!g_steam) g_steam = ConnectSteamLobby();
    return g_steam.Read({room.id, room.access}, state) == SteamResult::Ok;
}

bool ConfirmPending(const Room& room, const SteamLobbyState& state) noexcept {
    if (g_awaitingSteamRoom != room.id) return true;
    if (state.limit == g_awaitingSteamSlots && room.slots == state.limit) {
        g_awaitingSteamRoom = 0;
        ReportLimit(state.limit);
        return true;
    }
    if (GetTickCount64() < g_awaitingSteamUntil) return false;
    g_awaitingSteamRoom = 0;
    if (!native::ApplyLayout(room.id, state.limit)) {
        Report("Extended lobby: confirmation expired and the room size could not be restored.");
        return false;
    }
    Report("Extended lobby: confirmation expired; restored the size reported by Steam.");
    return false;
}

void RefreshPanel(Panel panel, void* context) noexcept {
    if (panel == Panel::CreateSettings) {
        native::UpdatePanel(context, context == g_draftPanel && g_draftExtended);
    } else if (panel == Panel::Lobby) {
        Room room;
        SteamLobbyState state;
        const bool canEdit = native::ReadRoom(room) && room.extended && ReadSteam(room, state);
        if (canEdit) {
            ConfirmPending(room, state);
            native::UpdateRosterControls(context, true, state.limit, (std::max)(state.members, room.members));
        } else if (native::ReadGuestRoom(room) && room.extended) {
            native::UpdateRosterControls(context, false, room.slots, room.members);
        } else {
            native::UpdateRosterControls(context, false, 0, 0);
        }
    }
}

void ResizeRoom(int delta) noexcept {
    Room room;
    SteamLobbyState state;
    if (!native::ReadRoom(room) || !room.extended || !ReadSteam(room, state)) {
        Report("Extended lobby: slot selection requires the owner of an active extended lobby.");
        return;
    }
    if (!ConfirmPending(room, state) || room.slots != state.limit) {
        Report("Extended lobby: waiting for the game and Steam to confirm the same slot limit.");
        return;
    }

    const int slots = state.limit + delta;
    if (!coop_slots::ValidLobbySlots(slots)) return;
    const int occupied = (std::max)(state.members, room.members);
    const auto check = coop_slots::CheckLobbyResize(room.id, room.id, state.limit, occupied, slots);
    if (check == LobbyResize::Occupied) {
        Report("Extended lobby: requested slots are below the number of current players.");
        return;
    }
    if (check == LobbyResize::Unchanged) return;
    if (check != LobbyResize::Ready || !native::ApplyLayout(room.id, slots)) {
        Report("Extended lobby: the game's lobby could not apply the requested size.");
        return;
    }

    const LobbyRef ref{room.id, room.access};
    const auto result = g_steam.SetLimit(ref, state.limit, slots, state);
    if (result == SteamResult::Ok) {
        ReportLimit(slots);
        return;
    }
    if (result == SteamResult::ChangeUnconfirmed) {
        g_awaitingSteamRoom = room.id;
        g_awaitingSteamSlots = slots;
        g_awaitingSteamUntil = GetTickCount64() + 3000;
        Report("Extended lobby: Steam accepted the change; waiting for confirmation.");
        return;
    }

    // Read the actual limit again so recovery respects concurrent joins and owner changes.
    SteamLobbyState observed;
    if (g_steam.Read(ref, observed) == SteamResult::Ok && observed.members <= observed.limit &&
        native::ApplyLayout(room.id, observed.limit)) {
        Report("Extended lobby: Steam rejected the change; the game retained Steam's current size.");
        return;
    }
    Report("Extended lobby: the requested change could not be synchronized with Steam.");
}

bool HandleCommand(Panel panel, void* context, const char* command) noexcept {
    if (command && std::strcmp(command, "NekoExtendedLobbyClose") == 0) {
        if (context == g_draftPanel) ResetDraft();
        return true;
    }
    if (command && std::strcmp(command, "NekoExtendedLobbyRefresh") == 0) {
        RefreshPanel(panel, context);
        return true;
    }
    const auto selection = coop_slots::ReadLobbyCommand(command);
    if (panel == Panel::CreateSettings) {
        if (context != g_draftPanel) {
            ResetDraft();
            g_draftPanel = context;
        }
        if (selection.kind == LobbyCommandKind::Toggle) {
            g_draftExtended = !g_draftExtended;
            RefreshPanel(panel, context);
            Report(g_draftExtended ? "Extended lobby enabled for this room." : "Extended lobby disabled.");
            return true;
        }
        if (command && (!std::strcmp(command, "Back") || !std::strcmp(command, "Cancel"))) ResetDraft();
        return false;
    }

    if (selection.kind == LobbyCommandKind::Resize) {
        if (panel == Panel::Lobby) {
            ResizeRoom(selection.delta);
            RefreshPanel(panel, context);
        }
        return true;
    }
    if (selection.kind == LobbyCommandKind::Toggle) return true;
    if (panel == Panel::Lobby && command && std::strcmp(command, "StartGame") == 0) {
        Room room;
        SteamLobbyState state;
        if (native::ReadRoom(room) && room.extended) {
            if (!ReadSteam(room, state) || !ConfirmPending(room, state) || room.slots != state.limit) {
                Report("Extended lobby: game start waits for the Steam lobby size to synchronize.");
                return true;
            }
            StageLaunchOptions(room);
            ReportLimit(state.limit);
        }
    }
    return false;
}

void PrepareCreate(void* settings) noexcept {
    const bool extended = g_draftExtended;
    ResetDraft();
    if (!extended) return;
    if (!native::IsPrivateCoopDraft(settings) || !native::SetDraftLimit(settings, coop_slots::kDefaultLobbySlots)) {
        Report("Extended lobby: use a friends-only or private cooperative lobby with a local server.");
        return;
    }
    Report("Extended lobby: creating a room with 4 slots.");
}

} // namespace

bool InstallExtendedLobby(LobbyLog log) noexcept {
    g_log = log;
    return native::Install(&HandleCommand, &PrepareCreate);
}

void ReportLoadingRoster(int count) noexcept {
    char message[96]{};
    std::snprintf(message, sizeof(message), "Extended lobby: loading poster shows %d survivors.", count);
    Report(message);
}

bool ConsumeLaunchOptions(LaunchOptions& options) noexcept {
    options = {};
    AcquireSRWLockExclusive(&g_launchLock);
    auto& pending = g_pendingLaunch;
    const bool available = pending.lobbyId && !pending.consumed &&
        coop_slots::ValidLobbySlots(pending.options.slots) && GetTickCount64() <= pending.expiresAt;
    std::uint64_t lobbyId = 0;
    if (available) {
        lobbyId = pending.lobbyId;
        options = pending.options;
        pending.consumed = true;
    }
    ReleaseSRWLockExclusive(&g_launchLock);
    if (lobbyId && native::IsActiveLaunchLobby(lobbyId)) return true;
    options = {};
    return false;
}

bool PreviewLaunchAvatars(int survivorSet, LaunchAvatars& out) noexcept {
    out = {};
    if (survivorSet != 1 && survivorSet != 2) return false;
    AcquireSRWLockExclusive(&g_launchLock);
    auto& pending = g_pendingLaunch;
    if (pending.lobbyId && GetTickCount64() <= pending.expiresAt &&
        pending.options.avatars.count != 0 && native::IsActiveLaunchLobby(pending.lobbyId)) {
        auto& avatars = pending.options.avatars;
        // Freeze the roster when the stock poster provides the campaign's survivor set.
        if (avatars.survivorSet == 0 && !pending.consumed)
            ResolveLaunchAvatars(avatars, survivorSet);
        if (avatars.survivorSet == survivorSet) out = avatars;
    }
    ReleaseSRWLockExclusive(&g_launchLock);
    return out.count != 0;
}

} // namespace extended_lobby
