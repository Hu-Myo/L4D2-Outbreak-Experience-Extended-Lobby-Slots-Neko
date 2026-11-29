[한국어](README.ko.md)

# L4D2 Outbreak Experience Extended Lobby Slots (Built with Neko)

Resize a locally hosted Left 4 Dead 2 co-op lobby to two through eight slots. Players can pick a survivor directly or choose Random. Explicit choices take priority. Random chooses unused survivors from the campaign's cast first, then from the other cast once the first four are occupied.

> **Supported use and account restrictions**  
> This add-on supports friends-only or private local co-op lobbies with the host's consent. Follow the rules of the game and any server you use.  
> This DLL modifies the game at runtime. Use it at your discretion and be aware that game or server restrictions and account bans are possible. To the extent permitted by law, the author accepts no responsibility for such penalties.

**[Download the 0.1.0-test.1 installation ZIP](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-Extended-Lobby-Slots-Neko/releases/download/v0.1.0-test.1/L4D2-Outbreak-Experience-Extended-Lobby-Slots-Neko_0.1.0-test.1.zip)**

> **Required on the host**
>
> Install [Local Co-op Slots](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-Local-Coop-Slots-Neko/blob/main/README.md) 0.1.15-test or later to apply the lobby's survivor limit and character choices in the campaign. The survivor limit counts players and bots, including for 2–3 or 5–8 survivor games.

## Install and use

1. Install Left4Neko 2.51.0 and close the game. [NekoShaders & L4N](https://steamcommunity.com/sharedfiles/filedetails/?id=3558049615)
2. Extract the ZIP into the game folder that contains `left4dead2.exe`. The DLL goes to `bin/neko/plugins`, and the UI VPK goes to `left4dead2/addons/NekoExtendedLobbySlots_UI.vpk`. Enable **Neko Extended Lobby Slots UI** in the game's add-on list before creating or joining a lobby.
3. In the co-op campaign settings, select **Local Server**, choose **Friends Only** or **Private** access, and enable **Extended Lobby**. Then create the lobby.
4. Once the room opens, the host can immediately set the capacity to **2–8 players** with **−** and **+** beside the roster, before starting the game. Guests with the add-on can see the updated slots and choose a character.

The add-on places its controls in the active lobby layout and uses its own VPK resource paths. Lobby themes that change backgrounds or styling can generally be used alongside it. Players who want the extended presentation need both the DLL and the enabled UI VPK.

> **Lobby menu compatibility**  
> Lobby menu mods that change the structure of lobby panels or buttons are unsupported. Extended lobby controls may overlap or fail to appear with those mods.

Replace the previous combined DLL before using the standalone extended lobby.

For campaigns with six or more survivors including yourself, install [Extra Survivor HUD](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-HUD-Neko/blob/main/README.md) on each client that should display the additional teammate cards.

The runtime log is `left4dead2/neko/extended_lobby_slots.log`.

## Build and verify

Install the header described in the [Neko SDK instructions](sdk/README.md), then run `build.cmd` from a Visual Studio 2022 x86 Native Tools Command Prompt. The result is `build/NekoExtendedLobbySlots.dll`.

```powershell
py ui/build_ui.py build/ui
tests\verify.cmd
```

The UI command writes `build/ui/left4dead2/addons/NekoExtendedLobbySlots_UI.vpk`. Pass the absolute game folder to `tests\verify.cmd` to also exercise the host handoff with the game's random number generator and verify the lobby hooks against the installed game modules.

## Responsibility

See the [responsibility notice for original and modified versions](RESPONSIBILITY.md).
