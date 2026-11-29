[한국어](README.ko.md)

# L4D2 Outbreak Experience Extended Lobby Slots (Built with Neko)

Resize a locally hosted Left 4 Dead 2 co-op lobby to two through eight slots. Players can pick a survivor directly or choose Random. Explicit choices take priority. Random chooses unused survivors from the campaign's cast first, then from the other cast once the first four are occupied.

> **Supported use and account restrictions**  
> This add-on supports friends-only or private local co-op lobbies with the host's consent. Follow the rules of the game and any server you use.  
> This DLL modifies the game at runtime. Use it at your discretion and be aware that game or server restrictions and account bans are possible. To the extent permitted by law, the author accepts no responsibility for such penalties.

**[Download 0.1.0-test (DLL and UI VPK)](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-Extended-Lobby-Slots-Neko/releases/download/v0.1.0-test/L4D2-Outbreak-Experience-Extended-Lobby-Slots-Neko_0.1.0-test.zip)**

> [!WARNING]
> **Required installation step**
>
> When you use the ZIP's default folder layout, add `Game neko_extended_lobby` at the end of the existing `SearchPaths` block in `left4dead2/gameinfo.txt`. If you enable the UI VPK as an add-on with the second option below, skip the `gameinfo.txt` edit.

## Install and use

1. Install Left4Neko 2.51.0 and close the game. [NekoShaders & L4N](https://steamcommunity.com/sharedfiles/filedetails/?id=3558049615)
2. Extract the ZIP into the game folder that contains `left4dead2.exe`. Choose one way to load the UI VPK.
   - **Default ZIP layout** — Keep `neko_extended_lobby/pak01_dir.vpk` in place and follow the installation warning above.
   - **Add-ons folder** — Copy `neko_extended_lobby/pak01_dir.vpk` to `left4dead2/addons/NekoExtendedLobbySlots_UI.vpk` and enable it as an add-on before opening the lobby.
3. Create a co-op lobby with **Local Server** and **Friends Only** or **Private** access. Turn on **Extended Lobby** in the campaign settings.
4. Use **−** and **+** beside the roster to resize the room. The host can change the capacity. Guests with the add-on can see the updated slots and choose a character.

The add-on places its controls in the active lobby layout. Backgrounds and other styling can vary with the installed lobby VPK. Each player who wants the extended presentation installs the add-on and its UI resources.

Install the standalone local co-op slots plugin, version 0.1.15-test or later, on the host to apply the selected capacity and survivor assignments after loading. Replace the previous combined DLL before using the standalone extended lobby. [Local Co-op Slots](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-Local-Coop-Slots-Neko)

The runtime log is `left4dead2/neko/extended_lobby_slots.log`.

## Build and verify

Install the header described in the [Neko SDK instructions](sdk/README.md), then run `build.cmd` from a Visual Studio 2022 x86 Native Tools Command Prompt. The result is `build/NekoExtendedLobbySlots.dll`.

```powershell
py ui/build_ui.py build/ui
tests\verify.cmd
```

The UI command writes `build/ui/neko_extended_lobby/pak01_dir.vpk`. Pass the absolute game folder to `tests\verify.cmd` to also exercise the host handoff with the game's random number generator and verify the lobby hooks against the installed game modules.

## Responsibility

See the [responsibility notice for original and modified versions](RESPONSIBILITY.md).
