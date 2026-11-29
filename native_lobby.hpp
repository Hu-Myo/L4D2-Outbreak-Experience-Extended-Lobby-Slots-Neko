#pragma once

#include "extended_lobby.hpp"
#include "steam_lobby.hpp"

namespace extended_lobby::native {

struct Room {
    std::uint64_t id = 0;
    int slots = 0;
    int members = 0;
    LobbyAccess access = LobbyAccess::Unknown;
    bool extended = false;
};

enum class Panel { CreateSettings, EditSettings, Lobby };
using OnCommand = bool (*)(Panel, void*, const char*) noexcept;
using BeforeCreate = void (*)(void*) noexcept;

bool Install(OnCommand onCommand, BeforeCreate beforeCreate) noexcept;
bool ReadRoom(Room& room) noexcept;
bool ReadGuestRoom(Room& room) noexcept;
bool ReadLaunchAvatars(std::uint64_t expectedLobbyId, LaunchAvatars& out) noexcept;
bool IsActiveLaunchLobby(std::uint64_t expectedLobbyId) noexcept;
bool ApplyLayout(std::uint64_t expectedLobbyId, int slots) noexcept;
bool IsPrivateCoopDraft(void* draftSettings) noexcept;
bool SetDraftLimit(void* draftSettings, int slots) noexcept;
void UpdatePanel(void* panel, bool optedIn) noexcept;
void UpdateRosterControls(void* lobby, bool canResize, int slots, int occupancy) noexcept;

} // namespace extended_lobby::native
