# UnrealFinalProject 개발 지침

이 지침은 저장소 전체에 적용한다. 사용자의 최신 요청과 작업 경로의 추가 지침을 함께 확인한다. 현재 구현 상태는 [프로젝트 개요](README.md)를 기준으로 한다.

## 작업 시작과 언어

- `git status --short`로 기존 변경을 확인하고 관련 문서, Config, C++ 호출자와 Blueprint·에셋 참조를 찾는다. 텍스트는 `rg`, 바이너리 에셋은 Unreal Editor의 Reference Viewer, Find in Blueprints와 에디터 API를 사용한다.
- 지침·설계·API 설명·검증 기록·필요한 주석은 한국어로 쓴다. 식별자, Unreal API, 에셋 경로와 명령은 원래 표기를 쓴다.
- 변경할 동작과 검증 방법을 먼저 정한다. 관련 없는 포맷 변경, 전체 재생성, 플러그인 설치는 작업에 섞지 않는다.
- 사용자 피드백에서 앞으로도 적용할 작업 방식과 디자인 기준을 찾으면 결과물과 해당 프로젝트 스킬을 함께 수정한다.
- 작업이 한 단계 끝날 때마다 바뀐 내용과 확인한 결과를 짧게 공유한다. 시각 작업은 시안이나 실제 에디터·플레이 캡처를 해당 단계에서 보여 준다.

## 구조와 코드

- 엔진 연결은 `UnrealFinalProject.uproject`, 프로젝트 설정은 `Config/Default*.ini`를 기준으로 한다. `Content/Maps`는 레벨 위치다. 기능이 생기면 `Content`와 C++ 모듈 내부를 Character, Combat, Projectile, Item, Inventory, Gameplay, Dungeon, Network, Input, Camera, Audio, UI처럼 소유 도메인별로 정리한다. Prototype과 외부 콘텐츠는 구분한다.
- C++을 도입하면 `Source/<모듈>`의 `Public`에는 외부 모듈에 필요한 헤더를, `Private`에는 구현과 내부 헤더를 둔다. 에디터 전용 코드는 런타임 모듈 경계 밖에 두고 실제 필요가 생기면 Editor 모듈이나 Editor Utility를 사용한다. 빈 모듈이나 계층을 미리 만들지 않는다.
- UE C++ 표기를 따른다. `A`, `U`, `F`, `E`, `I`, `T`, bool의 `b` 접두사와 PascalCase를 사용하고 탭으로 들여쓰며 중괄호를 별도 줄에 둔다. 기존 이름과 노출된 계약을 먼저 확인하고 역할이 드러나는 이름을 쓴다. 함수의 책임을 좁히고 조기 반환으로 불필요한 중첩을 줄인다.
- Blueprint는 반복되는 규칙을 소유 함수·컴포넌트에 둔다. 공개 노드만 필요한 곳에 노출하고 관련 그래프를 읽기 쉽게 유지한다. Common에는 도메인 지식이 없는 코드만 넣는다.

## 공개 API와 수명

- 작업 전 기존 API를 재사용할 수 있는지 확인한다. 부족하면 상태를 소유하는 도메인에 최소 API를 추가한다. Combat은 피해·포획, Inventory는 보유·소비, Item은 효과 정의를 소유하는 식으로 책임을 나눈다. UI·카메라·이펙트는 공개 getter·스냅샷·델리게이트로 결과를 읽는다.
- 공유 서비스는 필요한 수명에 맞는 Subsystem으로 쉽게 접근하게 한다. 세션·레벨 간 서비스는 `UGameInstanceSubsystem`, 월드별 서비스는 `UWorldSubsystem`, 로컬 플레이어별 서비스는 `ULocalPlayerSubsystem`을 검토한다. Player·Actor별 체력, 인벤토리, 입력, 카메라는 로컬 소유권과 해당 인스턴스에 둔다. 전역 정적 인스턴스는 PIE의 여러 월드 사이에서 공유될 수 있으므로 월드 문맥을 전달한다.
- 시작에 필요한 공용 서비스는 해당 Subsystem의 초기화에 연결한다. 네트워크 접속은 명시적인 호출에서 시작한다. 레벨 전환·종료·재진입 때 델리게이트, 타이머, 비동기 작업, 생성한 표시 객체를 정리한다.
- 대상은 에디터 참조, 소유 관계, 생성 인자 또는 등록으로 연결한다. 런타임 전역 Actor·이름·태그 검색으로 의존성을 해결하거나 Tick에서 반복 검색하지 않는다. 같은 Actor의 구성요소는 초기화 시 참조를 확보한다. 측정에 따라 고빈도 경로의 할당과 Tick을 줄인다.
- UObject 참조는 수명에 맞게 관리한다. 반영되는 강한 멤버는 `UPROPERTY`의 `TObjectPtr`, 소유하지 않는 참조는 `TWeakObjectPtr`, 지연 로드 참조는 `TSoftObjectPtr`·`TSoftClassPtr`를 고려한다. 비동기 로드 완료 후 게임 스레드에서 소유자의 생존 여부를 확인하고, 실패·취소·월드 종료에서도 해당 로드 핸들과 콜백을 정리한다.
- 카탈로그와 표시 클래스는 공용 설정으로 연결한다. 생성한 HP바·포획 표시·이펙트의 상태와 수명은 개체별로 관리한다. 원본이 사라져도 끝까지 보여야 하는 일회성 효과는 별도로 회수한다.

## 값, 입력, 에셋

- 고정 규칙은 가장 좁은 소유 범위의 `constexpr` 또는 `const`로 둔다. 에디터 튜닝은 `UPROPERTY`의 적절한 편집 범위와 Category, Tooltip, Units, Clamp 메타데이터를 사용한다. 일반 UE 거리는 cm, 시간은 초로 표현한다. 확정된 런타임 계약을 필드 이름 변경으로 깨뜨리지 않도록 필요한 Core Redirects와 기존 에셋을 확인한다.
- 여러 에셋이 공유하는 정의는 `UDataAsset`을 사용하고, Asset Manager로 ID·로딩을 관리할 필요가 있을 때 `UPrimaryDataAsset`을 검토한다. 현재 HP·쿨다운·소유자는 해당 런타임 인스턴스에 둔다. 저장·동기화에는 안정적인 ID를 사용한다.
- 감자밭 장비는 [장비와 부착 API](docs/farm-equipment.md)를 따른다. 같은 방식으로 발사하는 무기는 데이터 에셋과 가판대 목록으로 추가한다. 입력과 UI는 컨트롤러, 구매·소유·장착 선택은 인벤토리, 발사와 재사용 대기는 전투 컴포넌트가 담당한다. 캐릭터에 붙는 표시용 메시의 생성·교체·숨김·해제는 공용 부착 API를 쓴다.
- 입력은 Enhanced Input의 Action과 Mapping Context로 작업한다. UI 포커스·입력 모드·커서를 로컬 플레이어 기준으로 관리한다. 마우스 델타와 게임패드 회전 속도의 단위를 구분한다.
- 이동·충돌은 기존 Movement Component와 충돌 채널·스윕을 우선한다. 물리와 직접 Transform 갱신을 섞을 때 소유자 제외, 초기 겹침, 빠른 이동 관통과 종료 조건을 검증한다. 카메라 갱신 순서는 실제 이동과 Tick 의존성에 맞춘다.
- 에셋 이동·이름 변경은 Content Browser 또는 Unreal 에셋 도구로 한다. Redirector 정리의 범위를 확인하고 관련 레벨·Blueprint·설정·Soft Reference를 다시 연다. 제작 도구는 지정 범위만 처리하고, 재실행해도 사용자 편집과 기존 연결을 보존하며 필요한 경우 Undo를 지원한다.
- 새 외부 에셋의 출처와 라이선스를 남긴다. `Intermediate`, `Saved`, `DerivedDataCache`와 생성된 IDE 파일은 소스로 관리하지 않는다.

## 게임플레이 설계 참고

- 원본 프로젝트의 기준은 거품 중심 3D TPS, 끝이 있는 챕터, 2인 플레이, 사전 제작한 복셀풍 모듈과 동서남북 출입구를 이용한 던전 구성이다. 아이템은 사용 효과와 보유 패시브를 함께 가질 수 있다. 이 기준은 관련 기능을 요청받았을 때 설계 참고로 쓰며, 새 프로젝트에서 채택한 상세 규칙은 구현과 함께 기록한다.
- 멀티플레이를 구현할 때 권위, 로컬 입력과 카메라, 원격 표시를 분리한다. UE Actor Replication/RPC와 기존 Movement Component의 예측·보정을 우선 검토한다. 권위 측이 도메인 API를 호출하고 결과를 복제한다. 세션 서비스·전송 SDK·호스트 이탈 정책은 합의된 범위에서 정한다. 일반 방 접속 UI에는 주소·포트 입력을 기본으로 노출하지 않는다.
- 방 생성은 런·챕터 시드, 안정적인 모듈 ID, 회전과 연결 규격을 사용한다. 생성 버전이나 방 배치를 대조하고, 출구 도달 가능성, 중첩, 출입구 방향·폭·높이와 닫힌 연결부를 검증한다. 게임플레이와 연출용 난수를 분리한다. 2인 기능은 중복 획득, 동시 상호작용, 지연, 연결 해제와 레벨 전환을 변경 범위에 맞춰 확인한다.

## UI와 검증

- UI에는 [unreal-ui-design](.agents/skills/unreal-ui-design/SKILL.md)을, 보스의 예고 표시에는 [unreal-boss-attack-telegraph](.agents/skills/unreal-boss-attack-telegraph/SKILL.md)를 적용한다.
- 작물 성장이나 수확 상호작용은 [unreal-farm-interaction](.agents/skills/unreal-farm-interaction/SKILL.md)을 적용한다.
- 무기 공격이나 감자밭을 노리는 고구마 좀비는 [unreal-farm-defense](.agents/skills/unreal-farm-defense/SKILL.md)를 적용한다.
- PixelFX를 지정하거나 픽셀풍 효과와 스프라이트 시트를 제작할 때는 [pixelfx](.agents/skills/pixelfx/SKILL.md)를 사용한다.
- 툰 그림자와 외곽선은 현재 맵의 머티리얼 인스턴스와 [프로젝트 시각 기준](docs/farm-play-space.md#툰-그림자와-외곽선)을 따른다. 공용 외곽선과 감자 전용 두께를 구분한다. 실제 해상도에서 얼굴 내부 번짐, 스켈레탈 메시·모프, 그림자·깊이 경계를 확인한다. Custom Depth/Stencil을 쓸 경우 기존 값의 소유권을 확인한다.
- [개발과 검증](docs/development.md)에 따라 Blueprint 컴파일, PIE, C++ 빌드나 패키징 중 변경에 해당하는 항목을 실행한다. 종료 코드와 내부 로그, 저장된 레벨·에셋 결과를 함께 확인한다. 테스트를 위해 운영 타입의 내부 상태를 공개하지 않는다.
- 설계, API, 검증 기록은 `docs`에 모은다. 실제로 제공되는 API와 검증한 범위를 기록한다. 작업 기록을 외부 서비스에 남길 때는 사용자가 지정한 대상과 범위를 확인한다.

## Git

- 커밋 메시지는 `tag(scope): 한국어 작업 내용` 형식을 사용한다. tag는 `feat`, `fix`, `refactor`, `perf`, `docs`, `test`, `style`, `chore`, `build`, `ci`에서 고른다. 예시는 `fix(camera): 벽 뒤 카메라 관통 수정`이다.
- 커밋당 하나의 목적을 담고 참조하는 에셋·설정과 관련 문서를 포함한다. 사용자 기존 변경을 섞지 않는다. 커밋·푸시는 요청 범위를 따르며 에이전트 이름을 공동 작성자 트레일러에 넣지 않는다.
