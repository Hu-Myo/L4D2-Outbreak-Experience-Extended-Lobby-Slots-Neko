#include "../extended_lobby_options.hpp"

#include <cassert>
#include <cstdio>

int main() {
    using namespace coop_slots;

    const auto toggle = ReadLobbyCommand("ExtendedLobbyToggle");
    assert(toggle.kind == LobbyCommandKind::Toggle);
    const auto increase = ReadLobbyCommand("ExtendedLobbyIncrease");
    assert(increase.kind == LobbyCommandKind::Resize && increase.delta == 1);
    const auto decrease = ReadLobbyCommand("ExtendedLobbyDecrease");
    assert(decrease.kind == LobbyCommandKind::Resize && decrease.delta == -1);
    assert(ReadLobbyCommand("ExtendedLobbyIncrease1").kind == LobbyCommandKind::Other);
    assert(ReadLobbyCommand("ExtendedLobbySlots8").kind == LobbyCommandKind::Other);
    assert(ReadLobbyCommand("StartGame").kind == LobbyCommandKind::Other);
    assert(AvatarIdentity("gambler") == 0);
    assert(AvatarIdentity("namvet") == 4);
    assert(AvatarIdentity("teengirl") == 5);
    assert(AvatarIdentity("manager") == 7);
    assert(AvatarIdentity("random") == -1);
    assert(AvatarIdentity(nullptr) == -1);

    constexpr std::uint64_t lobby = 0x123456789ull;
    assert(CheckLobbyResize(lobby, lobby, 4, 4, 8) == LobbyResize::Ready);
    assert(CheckLobbyResize(lobby, lobby, 3, 2, 2) == LobbyResize::Ready);
    assert(CheckLobbyResize(lobby, lobby, 3, 3, 2) == LobbyResize::Occupied);
    assert(CheckLobbyResize(lobby, lobby, 2, 1, 1) == LobbyResize::Invalid);
    assert(CheckLobbyResize(lobby, lobby, 8, 5, 6) == LobbyResize::Ready);
    assert(CheckLobbyResize(lobby, lobby, 8, 5, 4) == LobbyResize::Occupied);
    assert(CheckLobbyResize(lobby, lobby, 8, 8, 8) == LobbyResize::Unchanged);
    assert(CheckLobbyResize(lobby, lobby, 8, 0, 4) == LobbyResize::Invalid);
    assert(CheckLobbyResize(lobby, lobby + 1, 8, 5, 6) == LobbyResize::Disabled);
    assert(CheckLobbyResize(0, lobby, 8, 5, 6) == LobbyResize::Disabled);
    assert(StartingLobbySlots(6, 4, 4) == 6);
    assert(StartingLobbySlots(2, 2, 4) == 4);
    assert(StartingLobbySlots(7, 8, 4) == 7);
    assert(StartingLobbySlots(4, 8, 4) == 8);
    assert(StartingLobbySlots(20, 20, 4) == 4);
    std::puts("Extended lobby command, opt-in, capacity and campaign handoff tests passed.");
}
