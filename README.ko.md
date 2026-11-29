[English](README.md)

# L4D2 Outbreak Experience 확장 로비 슬롯

Left 4 Dead 2에서 직접 호스트하는 로컬 협동 로비 정원을 2~8명으로 조정합니다. 각 플레이어는 캐릭터를 직접 선택하거나 랜덤으로 고를 수 있습니다. 직접 선택한 캐릭터를 먼저 배정합니다. 랜덤은 해당 캠페인 팀에서 빈 캐릭터를 먼저 뽑고, 네 자리가 차면 다른 작품의 생존자 중에서 뽑습니다.

> **사용 범위와 이용 제한 안내**  
> 지원 범위는 호스트의 동의를 받은 친구 전용 또는 비공개 로컬 협동 로비입니다. 게임과 서버의 이용 규칙을 따라 주세요.  
> 이 DLL은 게임 실행 중 동작을 변경합니다. 사용에 따른 게임·서버 이용 제한이나 계정 정지 가능성을 고려해 본인의 판단으로 사용해 주세요. 관련 법률이 허용하는 범위에서 제작자는 이러한 제재에 대해 책임지지 않습니다.

**[0.1.0-test 설치 ZIP 다운로드 (DLL·UI VPK 포함)](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-Extended-Lobby-Slots-Neko/releases/download/v0.1.0-test/L4D2-Outbreak-Experience-Extended-Lobby-Slots-Neko_0.1.0-test.zip)**

> [!WARNING]
> **설치 경고**
>
> ZIP의 폴더 구조를 그대로 쓸 때는 `left4dead2/gameinfo.txt`의 기존 `SearchPaths` 블록 끝에 `Game neko_extended_lobby`를 추가하세요. 아래의 `addons` 방식으로 UI VPK를 활성화했다면 `gameinfo.txt` 수정은 건너뛰면 됩니다.

## 설치와 사용

1. Left4Neko 2.51.0을 설치하고 게임을 종료합니다. [NekoShaders & L4N](https://steamcommunity.com/sharedfiles/filedetails/?id=3558049615)
2. `left4dead2.exe`가 있는 게임 폴더에 ZIP을 풉니다. 다음 두 가지 중 하나로 UI VPK를 불러옵니다.
   - **ZIP 기본 폴더 방식** — `neko_extended_lobby/pak01_dir.vpk`를 그대로 두고 위의 설치 경고에 따라 `gameinfo.txt`를 설정합니다.
   - **애드온 폴더 방식** — `neko_extended_lobby/pak01_dir.vpk`를 `left4dead2/addons/NekoExtendedLobbySlots_UI.vpk`로 복사하고 로비를 열기 전에 해당 애드온을 활성화합니다.
3. **로컬 서버**를 선택하고 접근 권한을 **친구 전용** 또는 **비공개**로 설정한 협동 로비를 만듭니다. 캠페인 설정에서 **확장 로비**를 켭니다.
4. 로비 명단 옆 **−**, **+** 버튼으로 정원을 변경합니다. 정원은 호스트가 조정합니다. 플러그인을 설치한 참가자도 늘어난 슬롯을 보고 캐릭터를 선택할 수 있습니다.

현재 로비 화면에 확장 로비 컨트롤이 추가됩니다. 사용하는 로비 VPK에 따라 배경과 스타일은 달라질 수 있습니다. 확장 UI를 볼 플레이어는 각자 플러그인과 UI 파일을 설치합니다.

로딩 후 정원과 생존자 배정을 실제 게임에 적용하려면 호스트가 별도 배포되는 로컬 협동 인원수 모드 0.1.15-test 이상을 함께 설치합니다. 이전 통합형 DLL을 사용 중이라면 먼저 해당 버전으로 교체합니다. [로컬 협동 인원수 모드](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-Local-Coop-Slots-Neko)

실행 로그는 `left4dead2/neko/extended_lobby_slots.log`에 저장됩니다.

## 빌드와 검증

[Neko SDK 안내](sdk/README.md)에 따라 헤더를 준비한 뒤 Visual Studio 2022의 x86 Native Tools 명령 프롬프트에서 `build.cmd`를 실행합니다. DLL은 `build/NekoExtendedLobbySlots.dll`에 생성됩니다.

```powershell
py ui/build_ui.py build/ui
tests\verify.cmd
```

UI 명령은 `build/ui/neko_extended_lobby/pak01_dir.vpk`를 생성합니다. `tests\verify.cmd`에 게임 폴더의 절대 경로를 전달하면 게임의 난수 기능을 사용하는 배정과 로비 연동도 검증합니다.

## 책임 범위

[원본과 수정판의 책임 범위](RESPONSIBILITY.ko.md)를 참고하세요.
