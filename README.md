# RX-47 Analog Echo

1940년대 통신 수신기 패널 스타일의 **아날로그(BBD) 딜레이** 플러그인입니다.
출력단에 **빈티지 코러스**와 **진공관식 새츄레이션**이 달려 있습니다.

- 포맷: **VST3** (Windows / macOS), **AU** (macOS), 스탠드얼론 앱
- 큐베이스 10 이상에서 사용 가능 (VST3)
- UI는 이미지 파일 없이 코드로 그립니다. 창 크기를 조절할 수 있습니다 (60%~200%, 모서리를 드래그).

![UI](docs/ui-preview.png)

## 노브와 스위치

| 패널 표기 | 기능 |
|---|---|
| **DELAY TIME** (큰 노브) | 딜레이 타임: 20~1500 ms. SYNC를 켜면 1/32~1/1 음표 값(점음표·셋잇단 포함)으로 바뀝니다. 돌리면 테이프/BBD처럼 피치가 미끄러집니다 |
| **REGENERATION** (큰 노브) | 피드백. 100%를 넘기면 발진하지만 소프트 리미터가 폭주를 막아 줍니다 |
| **ECHO MIX** | 드라이/웻 비율 |
| **TONE** | 피드백 루프 안의 로우패스. 반복될수록 어두워집니다 |
| **WOW & FLUTTER** | 딜레이 타임의 느린 흔들림(wow)과 빠른 떨림(flutter) |
| **AGE** | BBD 칩의 노후화: 더 어둡고, 히스 노이즈가 늘고, 피드백이 거칠어집니다 |
| **CHORUS** RATE / DEPTH / MIX | 출력단 스테레오 코러스 |
| **DRIVE** | 출력단 진공관식 새츄레이션의 양 (2배 오버샘플링) |
| **OUTPUT** | 최종 출력 레벨 (−24~+12 dB) |
| **SYNC / FREE** 스위치 | 호스트 템포 싱크 |
| **PING-PONG / STEREO** 스위치 | 좌우로 번갈아 튀는 에코 |
| **CHORUS / OFF**, **SATURATE / OFF** 스위치 | 출력단 효과를 켜고 끄는 스위치 |

미터: 왼쪽 위 원형 미터는 입력 레벨, 큰 다이얼은 현재 딜레이 타임, 오른쪽 VU는 출력 레벨입니다(0 VU = −12 dBFS). **ECHO** 램프는 에코 신호의 세기에 따라 밝아집니다.
노브는 위/아래로 드래그해 돌리고, 더블클릭하면 기본값으로 돌아갑니다. 드래그하는 동안에는 값이 표시됩니다.

신호 흐름: `입력 → BBD 딜레이(피드백 루프: TONE → 하이패스 → 소프트 클립) → MIX → 코러스 → 새츄레이션 → OUTPUT`

---

## 빌드 방법

### A. GitHub에서 자동 빌드 (가장 쉬움: PC나 Mac에 개발 도구가 없어도 됩니다)
1. 이 폴더를 GitHub 저장소에 올립니다.
2. **Actions** 탭에서 *Build RX-47* 워크플로가 자동으로 실행됩니다 (Windows와 macOS를 동시에 빌드, 약 10~15분).
3. 완료되면 실행 페이지 아래쪽 **Artifacts**에서 `RX47-AnalogEcho-Windows.zip`, `RX47-AnalogEcho-macOS.zip`을 내려받습니다.
4. `v1.0.0` 같은 태그를 푸시하면 Releases 페이지에도 자동으로 올라갑니다.

### B. Windows에서 직접 빌드
필요한 것: Visual Studio 2022 (C++ 데스크톱 개발 워크로드), CMake 3.22 이상, Git
```bat
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```
결과물: `build\RX47AnalogEcho_artefacts\Release\VST3\RX-47 Analog Echo.vst3`

### C. macOS에서 직접 빌드
필요한 것: Xcode, CMake (`brew install cmake`)
```bash
cmake -B build -G Xcode
cmake --build build --config Release
```
결과물: `build/RX47AnalogEcho_artefacts/Release/VST3/…vst3`, `…/AU/…component` (Apple Silicon과 Intel 겸용 유니버설 바이너리)

JUCE 프레임워크는 처음 configure할 때 자동으로 내려받습니다. 인터넷이 안 되는 환경이면 JUCE 8.0.4를 이 폴더 안의 `JUCE/`에 넣어 두면 됩니다.

---

## 설치

**Windows**
`RX-47 Analog Echo.vst3` 폴더를 통째로 `C:\Program Files\Common Files\VST3\`에 복사합니다.

**macOS**
- VST3: `~/Library/Audio/Plug-Ins/VST3/`
- AU: `~/Library/Audio/Plug-Ins/Components/`

인터넷에서 받은 플러그인은 서명이 없어서 macOS가 막을 수 있습니다. 그럴 때는 터미널에서 다음을 실행하세요.
```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"RX-47 Analog Echo.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"RX-47 Analog Echo.component"
```

**큐베이스**: *Studio → VST 플러그인 관리자*에서 **다시 검색**을 누르면 *Delay* 카테고리에 `RX-47 Analog Echo`가 나타납니다.

---

## 파일 구성
```
CMakeLists.txt               빌드 설정 (JUCE 8)
Source/EchoDSP.h             DSP: BBD 딜레이, 코러스, 진공관 새츄레이터
Source/PluginProcessor.*     파라미터, 신호 흐름, 상태 저장
Source/PluginEditor.*        패널 레이아웃, 미터, 다이얼, 램프
Source/RadioLookAndFeel.*    베이클라이트 노브, 눈금판, 토글 스위치, 나사
Resources/Oswald.ttf         패널 글꼴 (SIL Open Font License, OFL.txt)
Tests/TestMain.cpp           오프라인 테스트 (DSP 검사 + UI 스냅샷), -DRX47_BUILD_TESTS=ON
.github/workflows/build.yml  Windows/macOS 자동 빌드
```

배포 관련: JUCE 8은 AGPLv3 또는 JUCE 상용 라이선스로 쓸 수 있습니다. 개인적으로 쓰는 데에는 문제가 없지만, 소스를 공개하지 않고 배포하거나 판매하려면 JUCE 라이선스 조건을 확인하세요.
