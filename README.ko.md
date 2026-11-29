[English](README.md)

# L4D2 Outbreak Experience 확장 로비 슬롯

Left 4 Dead 2에서 직접 호스트하는 로컬 협동 로비 정원을 2~8명으로 조정합니다. 각 플레이어는 캐릭터를 직접 선택하거나 랜덤으로 고를 수 있습니다. 직접 선택한 캐릭터를 먼저 배정합니다. 랜덤은 해당 캠페인 팀에서 빈 캐릭터를 먼저 뽑고, 네 자리가 차면 다른 작품의 생존자 중에서 뽑습니다.

> **사용 범위와 이용 제한 안내**  
> 지원 범위는 호스트의 동의를 받은 친구 전용 또는 비공개 로컬 협동 로비입니다. 게임과 서버의 이용 규칙을 따라 주세요.  
> 이 DLL은 게임 실행 중 동작을 변경합니다. 사용에 따른 게임·서버 이용 제한이나 계정 정지 가능성을 고려해 본인의 판단으로 사용해 주세요. 관련 법률이 허용하는 범위에서 제작자는 이러한 제재에 대해 책임지지 않습니다.

**[0.1.0-test.1 설치 ZIP 다운로드](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-Extended-Lobby-Slots-Neko/releases/download/v0.1.0-test.1/L4D2-Outbreak-Experience-Extended-Lobby-Slots-Neko_0.1.0-test.1.zip)**

> **호스트 필수 설치**
>
> 로비에서 정한 생존자 정원과 캐릭터 배정을 실제 맵에 적용하려면 [로컬 협동 인원수 수정 모드](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-Local-Coop-Slots-Neko/blob/main/README.ko.md) 0.1.15-test 이상을 설치해야 합니다. 2–3명 또는 5–8명 정원에는 사람과 봇이 모두 포함됩니다.

## 설치와 사용

1. Left4Neko 2.51.0을 설치하고 게임을 종료합니다. [NekoShaders & L4N](https://steamcommunity.com/sharedfiles/filedetails/?id=3558049615)
2. `left4dead2.exe`가 있는 게임 폴더에 ZIP을 풉니다. DLL은 `bin/neko/plugins`에, UI VPK는 `left4dead2/addons/NekoExtendedLobbySlots_UI.vpk`에 들어갑니다. 로비를 열기 전에 게임 애드온 목록에서 **Neko Extended Lobby Slots UI**를 활성화합니다.
3. 협동 캠페인 설정에서 **로컬 서버**를 선택하고 접근 권한을 **친구 전용** 또는 **비공개**로 설정합니다. **확장 로비**를 켠 뒤 방을 만듭니다.
4. 방을 만든 직후, 게임을 시작하기 전에 호스트가 로비 명단 옆 **−**, **+** 버튼으로 **2–8명 정원**을 바로 설정할 수 있습니다. 플러그인을 설치한 참가자는 바뀐 슬롯을 보고 캐릭터를 선택할 수 있습니다.

확장 로비 컨트롤은 전용 UI 파일을 사용해 현재 로비 화면에 붙습니다. 다른 로비 애드온의 배경이나 스타일을 함께 쓸 수 있습니다. 확장 UI를 보려는 플레이어는 DLL을 설치하고 UI VPK를 활성화합니다.

> **로비 메뉴 호환성 경고**  
> 로비 화면의 패널이나 버튼 구조를 바꾸는 메뉴 모드는 호환을 지원하지 않습니다. 함께 사용하면 확장 로비 버튼이 겹치거나 표시되지 않을 수 있습니다.

이전 통합형 DLL을 사용 중이라면 먼저 해당 버전으로 교체합니다.

본인 포함 생존자 6명 이상으로 플레이할 때 추가 팀원의 체력 카드를 보려면, 카드를 보고 싶은 플레이어가 [추가 생존자 HUD](https://github.com/Hu-Myo/L4D2-Outbreak-Experience-HUD-Neko/blob/main/README.ko.md)도 설치하세요.

실행 로그는 `left4dead2/neko/extended_lobby_slots.log`에 저장됩니다.

## 빌드와 검증

[Neko SDK 안내](sdk/README.md)에 따라 헤더를 준비한 뒤 Visual Studio 2022의 x86 Native Tools 명령 프롬프트에서 `build.cmd`를 실행합니다. DLL은 `build/NekoExtendedLobbySlots.dll`에 생성됩니다.

```powershell
py ui/build_ui.py build/ui
tests\verify.cmd
```

UI 명령은 `build/ui/left4dead2/addons/NekoExtendedLobbySlots_UI.vpk`를 생성합니다. `tests\verify.cmd`에 게임 폴더의 절대 경로를 전달하면 게임의 난수 기능을 사용하는 배정과 로비 연동도 검증합니다.

## 책임 범위

[원본과 수정판의 책임 범위](RESPONSIBILITY.ko.md)를 참고하세요.
