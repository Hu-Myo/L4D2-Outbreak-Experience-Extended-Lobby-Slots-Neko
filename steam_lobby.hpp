#pragma once

#include <cstdint>

namespace extended_lobby {

enum class LobbyAccess { Unknown, Private, FriendsOnly, Public };

struct LobbyRef {
    std::uint64_t id = 0;
    LobbyAccess access = LobbyAccess::Unknown;
};

struct SteamLobbyState {
    int members = 0;
    int limit = 0;
};

enum class SteamResult {
    Ok,
    ApiUnavailable,
    Offline,
    InvalidLobby,
    UnsupportedAccess,
    NotOwner,
    InvalidState,
    InvalidLimit,
    TooManyMembers,
    StaleLimit,
    Rejected,
    ChangeUnconfirmed
};

namespace steam_lobby_detail {

// Steamworks flat ABI. By-value Steam IDs use uint64_steamid.
struct Api {
    using Acquire = void* (__cdecl*)();
    using LoggedOn = bool (__cdecl*)(void*);
    using LocalId = std::uint64_t (__cdecl*)(void*);
    using Owner = std::uint64_t (__cdecl*)(void*, std::uint64_t);
    using Count = int (__cdecl*)(void*, std::uint64_t);
    using SetLimit = bool (__cdecl*)(void*, std::uint64_t, int);

    Acquire getUser = nullptr;
    Acquire getMatchmaking = nullptr;
    LoggedOn loggedOn = nullptr;
    LocalId localId = nullptr;
    Owner owner = nullptr;
    Count members = nullptr;
    Count limit = nullptr;
    SetLimit setLimit = nullptr;

    explicit operator bool() const noexcept {
        return getUser && getMatchmaking && loggedOn && localId && owner && members && limit && setLimit;
    }
};

} // namespace steam_lobby_detail

class SteamLobby {
public:
    explicit SteamLobby(steam_lobby_detail::Api api = {}) noexcept : api_(api) {}
    explicit operator bool() const noexcept { return static_cast<bool>(api_); }

    // Call on the game thread. The caller supplies the current native session's
    // lobby ID and access setting because Steamworks has no GetLobbyType.
    SteamResult Read(LobbyRef lobby, SteamLobbyState& state) const noexcept;

    // A successful write followed by an unavailable or mismatching read yields
    // ChangeUnconfirmed. Read again before retrying or rolling back in that case.
    SteamResult SetLimit(LobbyRef lobby, int expectedLimit, int newLimit,
                         SteamLobbyState& state) const noexcept;

private:
    SteamResult ReadOwned(LobbyRef lobby, SteamLobbyState& state, void*& matchmaking) const noexcept;
    steam_lobby_detail::Api api_;
};

// Binds to the game's loaded Steamworks client without creating another Steam session.
SteamLobby ConnectSteamLobby() noexcept;

} // namespace extended_lobby
