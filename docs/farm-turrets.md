# 농장 상점과 포탑

시작할 때 네 밭에 있는 감자 48포기를 바로 캘 수 있어요. 지붕 없는 가판대의 토끼 상인을 찾아가 **우클릭**하면 상점이 열려요. 준비 시간에도, 좀비가 오는 중에도 살 수 있어요. 상점을 열거나 포탑을 배치해도 게임 시간은 흘러요.

| 포탑 | 가격 | 사거리 | 공격 간격 | 잘하는 일 |
| --- | ---: | ---: | ---: | --- |
| 감자 속사탑 | 감자 5개 | 8.4m | 0.53초 | 가까운 한 마리에게 빠르게 1씩 피해를 줘요. |
| 해바라기 범위탑 | 감자 8개 | 9.4m | 1.8초 | 씨앗이 터진 곳에서 반경 2.25m 안의 적에게 2씩 피해를 줘요. |
| 서리 감속탑 | 감자 6개 | 9.1m | 1.35초 | 피해 1을 주고 2초 동안 이동 속도를 원래의 45%로 낮춰요. 다시 맞으면 시간이 늘어나요. |

## 설치하기

1. 원하는 포탑의 **구매**를 누르면 농장 전체를 위에서 볼 수 있어요.
2. 마우스를 움직이면 반투명 포탑과 사거리 원이 따라와요. 울타리 바깥이나 가장자리, 감자 포기와 가판대 가까이, 다른 포탑 중심에서 3m 미만인 곳에서는 빨간색으로 바뀌어요.
3. 놓을 수 있는 곳을 **좌클릭**하면 감자가 한 번만 빠져나가요. **우클릭**으로 취소하면 감자를 그대로 가지고 돌아와요. 포탑을 여러 기 사고 싶으면 상점에서 다시 구매해요.

포탑은 설치한 위치에서 가장 가까운 적을 스스로 찾아요. 포탑은 길을 막지 않아요. 적이 모이는 길목에 서리 감속탑과 해바라기 범위탑을 함께 놓아 보세요.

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
- 배치 시험에서만 첫 준비를 95초로 늘렸습니다. 감자 24개를 모아 새총과 포탑 3종을 하나씩 산 뒤 2개가 남았습니다. 울타리 밖에서 설치를 시도한 뒤 취소해도 감자 수는 그대로였습니다. 첫 포탑과 겹치는 곳에는 설치할 수 없었고 자리를 옮겨 설치한 뒤 원래 시점과 이동이 돌아왔습니다.
- 새총을 든 채 좌클릭을 1.7초 동안 유지해 네 번 발사했습니다. 세 포탑 앞에 적을 나눠 배치해 각 포탑의 발사체와 적중 효과가 모두 생성되고 서리 감속탑에 맞은 적의 이동 속도가 줄어드는 것을 확인했습니다.
