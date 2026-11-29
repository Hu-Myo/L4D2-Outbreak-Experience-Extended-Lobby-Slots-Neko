#include "steam_lobby.hpp"

#include "extended_lobby_options.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace extended_lobby {
namespace {

bool IsSteamLobby(std::uint64_t id) noexcept {
    constexpr std::uint64_t accountTypeMask = 0x0FULL;
    constexpr std::uint64_t publicUniverse = 1ULL;
    constexpr std::uint64_t chatAccount = 8ULL;
    constexpr std::uint64_t chatLobbyFlag = 0x40000ULL;
    return (id >> 56) == publicUniverse && ((id >> 52) & accountTypeMask) == chatAccount &&
           ((id >> 32) & chatLobbyFlag) != 0 && static_cast<std::uint32_t>(id) != 0;
}

template <class Function>
Function Resolve(HMODULE module, const char* name) noexcept {
    const auto address = GetProcAddress(module, name);
    if (!address) return nullptr;
    MEMORY_BASIC_INFORMATION region{};
    if (!VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) ||
        region.AllocationBase != module || region.Type != MEM_IMAGE || region.State != MEM_COMMIT ||
        (region.Protect & PAGE_GUARD)) return nullptr;

    switch (region.Protect & 0xff) {
    case PAGE_EXECUTE:
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
#pragma warning(suppress : 4191)
        return reinterpret_cast<Function>(address);
    default:
        return nullptr;
    }
}

} // namespace

SteamResult SteamLobby::ReadOwned(LobbyRef lobby, SteamLobbyState& state,
                                 void*& matchmaking) const noexcept {
    state = {};
    matchmaking = nullptr;
    if (!IsSteamLobby(lobby.id)) return SteamResult::InvalidLobby;
    if (lobby.access != LobbyAccess::Private && lobby.access != LobbyAccess::FriendsOnly)
        return SteamResult::UnsupportedAccess;
    if (!api_) return SteamResult::ApiUnavailable;

    auto* user = api_.getUser();
    auto* match = api_.getMatchmaking();
    if (!user || !match || !api_.loggedOn(user)) return SteamResult::Offline;

    const auto local = api_.localId(user);
    if (!local || api_.owner(match, lobby.id) != local) return SteamResult::NotOwner;

    const auto members = api_.members(match, lobby.id);
    const auto limit = api_.limit(match, lobby.id);
    if (members < 1 || members > coop_slots::kMaxLobbySlots || !coop_slots::ValidLobbySlots(limit))
        return SteamResult::InvalidState;
    state = {members, limit};
    matchmaking = match;
    return SteamResult::Ok;
}

SteamResult SteamLobby::Read(LobbyRef lobby, SteamLobbyState& state) const noexcept {
    void* matchmaking = nullptr;
    return ReadOwned(lobby, state, matchmaking);
}

SteamResult SteamLobby::SetLimit(LobbyRef lobby, int expectedLimit, int newLimit,
                                SteamLobbyState& state) const noexcept {
    state = {};
    if (!coop_slots::ValidLobbySlots(expectedLimit) || !coop_slots::ValidLobbySlots(newLimit))
        return SteamResult::InvalidLimit;

    void* matchmaking = nullptr;
    const auto result = ReadOwned(lobby, state, matchmaking);
    if (result != SteamResult::Ok) return result;
    if (state.limit != expectedLimit) return SteamResult::StaleLimit;
    if (newLimit < state.members) return SteamResult::TooManyMembers;
    if (newLimit == expectedLimit) return SteamResult::Ok;
    if (!api_.setLimit(matchmaking, lobby.id, newLimit)) return SteamResult::Rejected;

    if (Read(lobby, state) != SteamResult::Ok || state.limit != newLimit || state.members > newLimit)
        return SteamResult::ChangeUnconfirmed;
    return SteamResult::Ok;
}

SteamLobby ConnectSteamLobby() noexcept {
    static_assert(sizeof(void*) == 4, "The installed L4D2 Steamworks client uses x86.");
    const auto module = GetModuleHandleW(L"steam_api.dll");
    if (!module) return SteamLobby{};
    using Api = steam_lobby_detail::Api;
    return SteamLobby{Api{
        Resolve<Api::Acquire>(module, "SteamAPI_SteamUser_v021"),
        Resolve<Api::Acquire>(module, "SteamAPI_SteamMatchmaking_v009"),
        Resolve<Api::LoggedOn>(module, "SteamAPI_ISteamUser_BLoggedOn"),
        Resolve<Api::LocalId>(module, "SteamAPI_ISteamUser_GetSteamID"),
        Resolve<Api::Owner>(module, "SteamAPI_ISteamMatchmaking_GetLobbyOwner"),
        Resolve<Api::Count>(module, "SteamAPI_ISteamMatchmaking_GetNumLobbyMembers"),
        Resolve<Api::Count>(module, "SteamAPI_ISteamMatchmaking_GetLobbyMemberLimit"),
        Resolve<Api::SetLimit>(module, "SteamAPI_ISteamMatchmaking_SetLobbyMemberLimit"),
    }};
}

} // namespace extended_lobby
