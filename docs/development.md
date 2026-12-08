# 개발과 검증

## 프로젝트 열기

설치된 UE 5.8.4의 Unreal Editor에서 루트의 `UnrealFinalProject.uproject`를 엽니다. `Config/DefaultEngine.ini`의 `EditorStartupMap`과 `GameDefaultMap`은 `/Game/Maps/Blank`를 가리킵니다. 시작 레벨이 비어 있으므로 게임 화면을 만들 때는 레벨과 게임 모드에 필요한 설정을 함께 연결합니다.

`EngineAssociation`은 이 PC에 등록된 UE 5.8 설치를 가리킵니다. 다른 PC에서 엔진을 선택하라는 메시지가 나오면 해당 PC에 설치된 UE 5.8을 지정합니다.

## 에디터 MCP

UE 5.8의 [공식 Unreal MCP](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor?application_version=5.8)와 All Toolsets를 에디터에서 사용합니다. 프로젝트를 열면 서버가 `http://127.0.0.1:8000/mcp`에서 시작됩니다. 자동 시작과 포트의 프로젝트 기본값은 `Config/DefaultEditorPerProjectUserSettings.ini`에서 관리합니다.

Codex는 [프로젝트의 MCP 설정](../.codex/config.toml)에서 `unreal` 서버를 읽습니다. 에디터를 열어 둔 상태에서 `list_toolsets`를 호출하면 연결을 확인할 수 있습니다. 기존 Codex 세션에 이전 도구 목록이 남아 있으면 프로젝트를 새로 열어 서버 설정을 읽습니다.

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
