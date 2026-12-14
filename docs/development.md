# 개발과 검증

## 프로젝트 열기

설치된 UE 5.8.4의 Unreal Editor에서 루트의 `UnrealFinalProject.uproject`를 엽니다. `Config/DefaultEngine.ini`의 `EditorStartupMap`과 `GameDefaultMap`은 감자밭 플레이 맵인 `/Game/Maps/L_Farm`을 가리킵니다. 맵을 열고 **Play**를 누릅니다. [타이틀과 첫 플레이](harvest-run.md)에서 **게임 시작**을 누른 뒤 WASD 이동을 확인합니다.

`EngineAssociation`은 이 PC에 등록된 UE 5.8 설치를 가리킵니다. 다른 PC에서 엔진을 선택하라는 메시지가 나오면 해당 PC에 설치된 UE 5.8을 지정합니다.

## 에디터 MCP

UE 5.8의 [공식 Unreal MCP](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor?application_version=5.8)와 All Toolsets를 에디터에서 사용합니다. 프로젝트를 열면 서버가 `http://127.0.0.1:8000/mcp`에서 시작됩니다. 자동 시작과 포트의 프로젝트 기본값은 `Config/DefaultEditorPerProjectUserSettings.ini`에서 관리합니다.

Codex는 [프로젝트의 MCP 설정](../.codex/config.toml)에서 `unreal` 서버를 읽습니다. 에디터를 열어 둔 상태에서 `list_toolsets`를 호출하면 연결을 확인할 수 있습니다. 기존 Codex 세션에 이전 도구 목록이 남아 있으면 프로젝트를 새로 열어 서버 설정을 읽습니다.

## 에디터 빌드와 도구 설정

- Windows에서 MSVC가 한글 경로를 잘못 해석해 PCH 생성 중 C1083이 발생하면 영문 경로의 임시 빌드 폴더를 사용할 수 있습니다. 같은 버전의 `UnrealFinalProject.uproject`를 복사하고 `Source`, `Config`, `Plugins`, `Binaries`만 원본에 디렉터리 정션으로 연결합니다. `Intermediate`는 별도로 생성해 이전 경로가 캐시에 남지 않게 합니다. 임시 폴더에서 에디터 타깃을 빌드하고 원본 프로젝트로 플레이를 확인합니다.
- `AllToolsets`가 사용하는 Game Features의 `GameFeatureData` 검색 규칙은 [DefaultGame.ini](../Config/DefaultGame.ini)에 있습니다. 에디터 도구를 활성화한 상태로 시작 로그에서 Asset Manager 등록 오류가 없는지 확인합니다.

## Windows 실행본

배포용 ZIP은 폴더 전체를 압축 해제한 뒤 `PotatoFieldDefense/UnrealFinalProject.exe`로 실행한다. 실행 파일 옆에 `Engine`, `UnrealFinalProject`, `NOTICES.txt`를 함께 둔다. Windows x64용 Visual C++ 재배포 패키지는 `Engine/Extras/Redist/en-us/vc_redist.x64.exe`에 들어 있다. 로컬 실행본과 ZIP은 Git에서 제외한 `Builds`에 둔다.

UE 5.8.4에서 다시 패키징하려면 영문 경로에 프로젝트 파일과 `Config`, `Content`, `Source`, `Plugins`를 준비한다. PowerShell에서 프로젝트 루트를 현재 폴더로 두고 실행한다. 기존 에디터 빌드를 재사용할 때는 같은 소스와 엔진으로 빌드한 `Binaries/Win64`가 필요하다.

```powershell
$engine = 'C:\Program Files\Epic Games\UE_5.8\Engine'
$project = (Resolve-Path 'UnrealFinalProject.uproject').Path
$archive = Join-Path $PWD 'Builds/ShippingArchive'
& "$engine/Build/BatchFiles/Build.bat" UnrealFinalProjectEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw '에디터 빌드 실패' }
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -nop4 -utf8output -unattended -nocompileeditor -platform=Win64 -clientconfig=Shipping -build -cook -map=/Game/Maps/L_Farm -i18npreset=EFIGSCJK -CookCultures=ko+en -stage -pak -iostore -compressed -prereqs -archive "-archivedirectory=$archive" -nodebuginfo
if ($LASTEXITCODE -ne 0) { throw 'Windows 패키징 실패' }
```

2026년 12월 13일에 `e5aa837` 버전을 Win64 Shipping으로 패키징했다. 프로젝트 입력 파일 738개의 해시가 원본과 일치했다. 쿠킹은 오류 0건, 호스트 이름 조회 경고 1건으로 끝났고 AutomationTool 종료 코드는 0이었다. 이 PC에서 실행본의 한글 타이틀과 **게임 시작** 후 농부, 준비 타이머, 48포기 표시, 이동 안내를 확인했다. ZIP에 담긴 파일 26개의 CRC 검사도 통과했다.

2026년 12월 14일에 원격 포탑 강화, 배치 시야 이동, 길목 설치 제한과 단계별 별 표시를 포함해 Win64 Shipping을 다시 만들었다. 빌드 입력 791개를 작업 폴더와 대조했다. 쿠킹은 오류 0건과 호스트 이름 조회 경고 1건으로 끝났고 AutomationTool 종료 코드는 0이었다. 배포 전 `NOTICES.txt`에 FreeType과 PixelFX 고지를 함께 넣었다. ZIP의 26개 파일은 CRC와 압축 해제 후 SHA-256 비교를 통과했다. 실행 폴더와 압축 해제 폴더에서 각각 최상위 실행 파일을 열어 한글 타이틀을 확인하고 정상 종료했다.

12월 14일 최종 빌드에는 포탑 범위 표시와 지원 포탑 강화, 준비 건너뛰기와 전투 배속, 포탑 철거, 최종 보스 체력과 보스 연출 변경을 포함했다. 입력 파일 793개를 대조했다. 쿠킹은 1,102개 패키지, 오류 0건, 경고 0건으로 끝났다. AutomationTool 종료 코드는 0이었다. `Builds/PotatoFieldDefense-Win64-Shipping.zip`은 423,241,013바이트다. 26개 파일 모두 CRC 검사와 압축 해제 후 SHA-256 대조를 통과했다. 이 PC에서 실행 폴더와 압축을 푼 폴더의 실행 파일을 각각 열어 한글 타이틀을 확인했고 종료 코드는 모두 0이었다. [게임 안에서의 동작은 별도 PIE에서 검증했다](farm-testing.md).

- ZIP 용량은 423,207,062바이트다.
- ZIP SHA-256은 `430d98aabd16075b411cd978ddfcb04bec92d071c7c077a198631813e7c3b444`이다.

## 변경에 맞는 검증

| 변경 | 확인 |
| --- | --- |
| Config와 레벨 | 프로젝트 다시 열기, 기본 레벨 로드와 Output Log 확인 |
| Blueprint와 에셋 | 관련 Blueprint 컴파일과 저장, Reference Viewer와 실제 레벨에서 참조 확인 |
| 입력·물리·카메라·UI | 대상 레벨에서 Play In Editor(PIE), 실패·취소·재진입과 필요한 해상도 확인 |
| 멀티플레이 | PIE의 플레이어 수를 2로 설정하고 해당 권위 모델에 맞춰 호스트와 클라이언트 비교 |
| C++ 또는 모듈 | 설치된 Unreal Build Tool로 Editor 타깃 빌드 후 에디터에서 로드 확인 |
| 패키징·쿠킹 | 목표 플랫폼 패키징과 산출물의 시작 레벨 실행 확인 |

에디터 자동화는 설치된 엔진의 `UnrealEditor-Cmd.exe`와 해당 명령렛을 사용합니다. CLI 종료 코드, Output Log의 내부 결과, 생성되거나 갱신된 에셋을 함께 확인합니다. 에셋을 이동했다면 Redirector와 관련 맵·Blueprint·Soft Reference를 검증합니다. 사용자 작업을 보존하기 위해 자동화와 검증은 지정된 에셋과 레벨에만 적용합니다.
