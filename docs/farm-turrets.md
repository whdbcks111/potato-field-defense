# 농장 상점과 포탑

시작할 때 네 밭에 있는 감자 48포기를 바로 캘 수 있어요. 지붕 없는 가판대의 토끼 상인을 찾아가 **우클릭**하면 상점이 열려요. 준비 시간에도, 좀비가 오는 중에도 살 수 있어요. 상점을 열거나 포탑을 배치해도 게임 시간은 흘러요.

| 포탑 | 가격 | 사거리 | 공격 간격 | 잘하는 일 |
| --- | ---: | ---: | ---: | --- |
| 감자 속사탑 | 감자 5개 | 7m | 0.9초 | 가까운 한 마리에게 빠르게 1씩 피해를 줘요. |
| 해바라기 범위탑 | 감자 8개 | 7.6m | 2.2초 | 씨앗이 터진 곳에서 반경 1.75m 안의 적에게 2씩 피해를 줘요. |
| 서리 감속탑 | 감자 6개 | 7.45m | 1.65초 | 피해 1을 주고 1.4초 동안 기본 좀비의 속도를 40% 낮춰요. 다시 맞으면 시간이 늘어나요. |

## 설치하기

1. 원하는 포탑의 **구매**를 누르면 상점이 닫혀요. 평소처럼 **WASD**로 농부를 움직이며 자리를 찾아요.
2. 마우스를 움직이면 반투명 포탑과 사거리 원이 따라와요. 울타리 바깥이나 가장자리, 감자 포기와 가판대 가까이, 다른 포탑 중심에서 3m 미만인 곳에서는 빨간색으로 바뀌어요.
3. 놓을 수 있는 곳을 **좌클릭**하면 감자가 한 번만 빠져나가요. **우클릭**으로 취소하면 감자를 그대로 가지고 돌아와요. 포탑을 여러 기 사고 싶으면 상점에서 다시 구매해요.

포탑은 설치한 위치에서 가장 가까운 적을 스스로 찾아요. 포탑은 길을 막지 않아요. 적이 모이는 길목에 서리 감속탑과 해바라기 범위탑을 함께 놓아 보세요.

## 한 기씩 강화하기

설치한 포탑에서 1.8m 안으로 다가가 **우클릭**하세요. 원하는 줄에서 **강화**를 누르면 바로 적용돼요. 각 줄은 세 번씩 강화할 수 있어요. 감자는 순서대로 4개, 7개, 10개가 들어요. 같은 종류라도 옆 포탑의 수치는 그대로예요.

| 항목 | 한 번 강화하면 | 속사탑 시작 → 최대 |
| --- | --- | --- |
| 공격력 | 0.5 증가 | 1 → 2.5 |
| 공격 간격 | 처음 간격의 10%만큼 단축 | 0.9초 → 0.63초 |
| 사거리 | 반경 1m 증가 | 7m → 10m |

[강화창과 새싹 커서 시안](hud/upgrade-concept.png)을 기준으로 기존 상점 위젯을 재사용합니다. 설치할 때 상품 정의를 포탑별로 복제합니다. `AFarmTurret::Quote`로 현재 수치와 다음 가격을 읽고 `Upgrade`에서 감자를 소비하고 해당 포탑의 수치만 바꿉니다. 현재 플레이가 끝나면 설치 상태와 강화도 초기화됩니다.

## 구현과 제작 자료

- [배치와 자동 공격](../Source/UnrealFinalProject/Private/Gameplay/FarmTurret.cpp)은 `AFarmTurret`이 담당합니다. 레벨의 `Sweet Potato Raid` 위치가 울타리 중심이며 `FenceYaw`, `FenceHalfSize`가 회전과 반경을 정합니다. 설치 직전에 위치와 보유량을 다시 확인합니다.
- [UFarmTurretDefinition](../Source/UnrealFinalProject/Private/Item/FarmTurretDefinition.h)은 기존 가판대 상품, 발사체, 피해 설정을 공유합니다. `Content/Item/Turrets/DA_*`를 `BP_FarmWeaponStall`의 `Weapon Offers`에 등록합니다. 장비 목록에는 추가하지 않습니다.
- [상점과 배치 시안](hud/turret-concept.png), [브라우저 스프라이트 원본](../Tools/UI/farm-turret.html). 가격과 이름은 UMG에서 표시합니다. [사용자가 제공한 타워 종류](https://namu.wiki/w/타워%20디펜스#s-2.2)와 [Stardock의 설계 글](https://www.stardock.com/games/article/494035/tower-defense-as-a-genre)을 참고했습니다.
- [PixelFX](https://github.com/patch-gg/pixelfx/tree/5294518ce7c72e48b6100a744596e0acf57f2826)의 `impacts/hit-spark`, `impacts/crit-hit`, `ice/snowflake-burst`를 기본 옵션으로 렌더링했습니다. [MIT 고지](../.agents/skills/pixelfx/LICENSE). 시트는 `T_FX_*`로 가져오고 JSON에서 프레임 크기와 수를 읽었습니다. [피격 이펙트](../Source/UnrealFinalProject/Private/Effects/FarmSeedImpact.cpp)는 33ms 간격으로 한 번 재생한 뒤 사라집니다.

### Meshy 제작 기록

[Meshy 이용약관](https://www.meshy.ai/terms-of-use)에 따라 생성한 모델입니다. 토끼 상인은 가판대 뒤에서 손님을 맞는 고정형 NPC입니다. 머리 위의 `WBP_ShopSign`은 시점이 바뀌어도 화면 쪽을 향합니다. 원본 GLB는 제작 PC의 `%TEMP%/PotatoField-Towers-912af934`에 있습니다. 게임에는 정적 메시와 색상 텍스처, 머티리얼을 저장했습니다.

| 원본 | 작업 ID | 언리얼 에셋 |
| --- | --- | --- |
| Sprout.glb | `01a2680e-a1b1-733e-8054-78ddf28cddce` | `Content/Item/Turrets/SM_Sprout` |
| Bloom.glb | `01a2680e-a1ae-70af-bc1f-9904915b3458` | `Content/Item/Turrets/SM_Bloom` |
| Frost.glb | `01a2680f-3824-7730-9ac6-e723cbaa756b` | `Content/Item/Turrets/SM_Frost` |
| Seed.glb | `01a2680f-a5b5-7383-b08a-3a95230eb81b` | `Content/Item/Turrets/SM_Seed` |
| Merchant.glb | `01a26814-8068-7135-9fac-1eb4c4ace4b8` | `Content/Character/Merchant/SM_Merchant` |

## 플레이 검증

UE 5.8.4에서 `L_Farm`을 열고 에디터 플레이로 확인했습니다.

- 기본 시간으로 첫 준비, 웨이브, 남은 적을 처치하는 동안, 다음 준비에 가판대를 열었습니다. 첫 준비 때 감자 48포기가 모두 익어 있었습니다. 따로 수확과 재성장을 시험해 같은 자리에서 두 번 캤습니다.
- 배치·강화 시험에서만 첫 준비를 140초로 늘렸습니다. 이동 키를 누른 동안 농부가 이동했고 카메라는 농부를 유지했습니다. 속사탑 두 기를 겹쳐 놓으려 할 때 비용이 빠지지 않았고 위치를 옮겨 설치했습니다.
- 첫 포탑의 세 항목을 한 번씩 올리고 공격력을 두 번 더 올려 감자 29개가 차감됐습니다. 공격력이 2.5에서 최대가 되었고 다른 속사탑의 수치는 초기값이었습니다.
- 기본 준비 45초와 웨이브 30초 설정에서 감자를 수확하고 동쪽 길목 근처(X 1230, Y 820)에 속사탑 한 기를 설치했습니다. 플레이어가 공격하지 않았을 때 기본형 한 마리와 탱커 한 마리가 쓰러졌고 HUD에 4마리가 남았습니다. 한 자리에서 진행한 한 판의 결과입니다.
