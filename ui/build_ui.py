"""Build the original controls for the Extended Lobby plugin."""

from __future__ import annotations

import argparse
from pathlib import Path

from vpk import read_vpk, write_vpk


UI = "resource/ui/nekoextendedlobby"
CREATE = f"{UI}/create.res"
ROSTER = f"{UI}/roster.res"
CHARACTERS = f"{UI}/characters.res"
ADDON = Path("left4dead2", "addons", "NekoExtendedLobbySlots_UI.vpk")
ADDON_INFO = b'''"AddonInfo"
{
    "addonSteamAppID" "550"
    "addonTitle" "Neko Extended Lobby Slots UI"
    "addonVersion" "1.0"
    "addonAuthor" "Hu-Myo"
    "addonDescription" "Lobby size controls and survivor selection for the Neko Extended Lobby plugin."
}
'''
LANGUAGES = {
    "english": ("Extended lobby (Off)", "Extended lobby (On)", "Lobby slots"),
    "korean": ("확장 로비 (꺼짐)", "확장 로비 (켜짐)", "방 정원"),
}
LABELS = ("Disabled", "Enabled", "Slots")
PORTRAITS = (
    ("Gambler", "s_panel_lobby_gambler"), ("Producer", "s_panel_lobby_producer"),
    ("Coach", "s_panel_lobby_coach"), ("Mechanic", "s_panel_lobby_mechanic"),
    ("NamVet", "select_bill"), ("TeenGirl", "select_zoey"),
    ("Biker", "select_francis"), ("Manager", "select_louis"),
)


def panel(name: str, **attributes: str) -> str:
    settings = "".join(f'\t\t"{key}" "{value}"\n' for key, value in attributes.items())
    return f'\t"{name}"\n\t{{\n{settings}\t}}\n'


def control(name: str, kind: str, *, x: str, y: str, width: int, visible: bool,
            label: str, command: str | None = None) -> str:
    attributes = {
        "ControlName": kind,
        "fieldName": name,
        "xpos": x,
        "ypos": y,
        "zpos": "5",
        "wide": str(width),
        "tall": "16",
        "visible": str(int(visible)),
        "enabled": str(int(visible or command is None)),
        "labelText": label,
    }
    if command is None:
        attributes.update(Font="DefaultMedium", textAlignment="west")
    else:
        attributes.update(style="DefaultButton", command=command)
    return panel(name, **attributes)


def resource(path: str, *controls: str) -> bytes:
    return (f'"{path}"\n{{\n' + "\n".join(controls) + "}\n").encode("ascii")


def localized_tokens(language: str) -> bytes:
    tokens = "".join(
        f'\t\t"Neko_ExtendedLobby_{key}" "{label}"\n'
        for key, label in zip(LABELS, LANGUAGES[language])
    )
    return f'"lang"\n{{\n\t"Language" "{language}"\n\t"Tokens"\n\t{{\n{tokens}\t}}\n}}\n'.encode("utf-16")


def character_picker() -> bytes:
    controls = []
    for index, (character, image) in enumerate(PORTRAITS):
        button = f"NekoExtendedLobbyCharacter{character.capitalize()}"
        portrait = f"{button}Portrait"
        bounds = dict(xpos=f"r{252 - index * 28}", ypos="50", wide="24", tall="24",
                      visible="1", enabled="1")
        controls.append(panel(
            portrait, ControlName="ImagePanel", fieldName=portrait, zpos="5", **bounds,
            scaleImage="1", image=image,
        ))
        controls.append(panel(
            button, ControlName="Button", fieldName=button, zpos="6", **bounds,
            labelText="", tooltiptext=f"#L4D360UI_{character}", command=f"character_{character.lower()}",
            paintborder="0", defaultBgColor_override="0 0 0 0", armedBgColor_override="255 255 255 45",
            depressedBgColor_override="0 0 0 85",
        ))
    return resource(CHARACTERS, *controls)


def resources() -> dict[str, bytes]:
    button = "L4D360HybridButton"
    entries = {
        CREATE: resource(CREATE, control(
            "NekoExtendedLobbyToggle", button,
            x="c-250", y="238", width=185, visible=True,
            label="#Neko_ExtendedLobby_Disabled", command="ExtendedLobbyToggle",
        )),
        ROSTER: resource(ROSTER,
            control("NekoExtendedLobbyRosterCaption", "Label",
                    x="r400", y="330", width=76, visible=False, label="#Neko_ExtendedLobby_Slots"),
            control("NekoExtendedLobbyDecrease", button,
                    x="r322", y="330", width=23, visible=False, label="-", command="ExtendedLobbyDecrease"),
            control("NekoExtendedLobbyRosterLabel", "Label",
                    x="r297", y="330", width=36, visible=False, label=""),
            control("NekoExtendedLobbyIncrease", button,
                    x="r259", y="330", width=23, visible=False, label="+", command="ExtendedLobbyIncrease"),
        ),
        CHARACTERS: character_picker(),
    }
    for locale, language in (("english", "english"), ("korean", "korean"), ("koreana", "korean")):
        entries[f"resource/neko_extended_lobby_{locale}.txt"] = localized_tokens(language)
    return entries


def assemble() -> tuple[bytes, dict[str, bytes]]:
    entries = resources()
    entries["addoninfo.txt"] = ADDON_INFO
    pack = write_vpk(entries)
    if read_vpk(pack) != entries:
        raise ValueError("VPK does not reproduce the add-on resources")
    return pack, entries


def build(output: Path) -> None:
    pack, entries = assemble()
    target = output / ADDON
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(pack)
    for name in entries:
        print(name)
    print(target)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        build(args.output.resolve())
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
