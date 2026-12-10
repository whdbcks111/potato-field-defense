# 감자밭 플레이 공간

`Content/Maps/L_Farm.umap`에서 **Play**를 누르면 감자밭 옆에서 시작합니다. **WASD**로 이동합니다. 카메라는 캐릭터를 따라가며 위에서 비스듬히 내려다보는 각도를 유지합니다.

## 맵 배치

가운데에는 감자밭 네 구역과 그 사이를 지나는 길이 있습니다. 주황색과 크림색 천막은 무기를 팔 가판대 자리입니다. 울타리 세 면의 문은 앞으로 고구마 좀비가 들어올 방향을 표시합니다. 밭과 길은 서로 오갈 수 있고, 바깥 울타리와 닫힌 문에는 충돌이 있습니다.

감자밭은 플레이를 시작하면 자랍니다. 가장자리 나무 울타리와 닫힌 문은 이동을 막습니다. 가판대와 문은 기획서에 나온 위치에 있습니다.

울타리 바깥의 나무 13그루는 `Content/Environment/Farm/Trees`의 `SM_FarmTree`를 공유합니다. 나무마다 높이와 방향을 조금씩 다르게 배치했습니다. 나무는 장식이며, 울타리가 이동 경계를 정합니다.

울타리와 문 모델은 `Content/Environment/Farm/Fence`에 있습니다. 울타리와 문의 보이는 나무 형태와 이동을 막는 충돌을 별도 액터로 관리합니다.

## 감자 성장

밭 4곳에서 각각 감자 12포기가 자랍니다. **Play**를 누르면 모든 포기가 1단계에서 시작합니다. 2초마다 각 포기가 50% 확률로 한 단계씩 자라서, 옆에 심어도 다 익는 시간이 서로 다릅니다. 10단계에서는 감자가 흙 밖으로 조금 보이고 수확할 수 있습니다.

| 단계 | 화면에서 보이는 변화 |
| --- | --- |
| 1–3 | 흙이 살짝 솟아 있고, 어린 싹과 첫 잎이 나옵니다. |
| 4–5 | 줄기가 커지고 잎이 여러 방향으로 뻗습니다. |
| 6–8 | 꽃봉오리에서 연보라색 꽃이 피고 꽃송이가 늘어납니다. |
| 9–10 | 잎이 노랗게 변하고 감자가 흙 밖으로 조금 보입니다. |

`BP_PotatoGrowth`의 **Harvest** 컴포넌트에서 **Growth Interval**과 **Growth Chance**를 조절합니다. 성장 모습은 `Content/Environment/Farm/Crops`의 `SM_PotatoGrowth_01`부터 `SM_PotatoGrowth_10`까지 순서대로 사용합니다.

## 감자 캐기와 보유량

10단계 감자에 다가가면 화면 중앙 아래에 왼쪽 버튼이 강조된 마우스 아이콘과 **감자 캐기** 안내가 뜹니다. 왼쪽 마우스 버튼을 2초 동안 누르는 동안 농부는 호미를 들고 땅을 팝니다. 수확을 마치면 한 포기가 사라지고 감자가 1~3알 나옵니다. 도중에 버튼을 떼거나 범위를 벗어나면 캐는 동작이 끝나고 원형 진행 표시가 초기화됩니다.

감자 아이콘은 수확한 자리에서 튀어나와 왼쪽 위 HUD로 차례대로 날아갑니다. 이동을 시작하면 한 번 커지고, HUD에 가까워지며 다시 작아집니다. 한 알이 도착할 때마다 보유량 표시가 1씩 오르고 숫자가 짧게 흔들립니다. 숫자에는 한국교육학술정보원의 학교안심 둥근미소 Bold를 사용합니다. [눈누 폰트 정보](https://noonnu.cc/font_page/1479) · [SIL Open Font License](licenses/SchoolRoundedSmile-OFL.txt)

HUD는 ImageGen 시안을 바탕으로 버터색 보유량 배지와 어린잎색 수확 안내로 구성했습니다. 배지와 아이콘을 브라우저에서 투명 PNG로 렌더링했습니다. 배치와 진행 링은 `Content/UI/Farm/WBP_FarmHarvestHUD`에서 편집합니다. [HUD 시안](hud/hud-concept-v2.png) · [수확 HUD 웹 원본](../Tools/UI/farm-hud.html)

상호작용은 Unity 원본의 `InteractionManager`에서 가까운 가용 대상의 선택과 홀드 취소 규칙을 참고했습니다. `WorldItem`의 보상 튀어나오기 연출은 월드에서 시작해 HUD 도착으로 이어지도록 적용했습니다. `UPotatoHarvestComponent`가 한 포기당 한 번만 수확을 승인하고, `UPotatoWalletComponent::GetPotatoCount`가 실제 보유량을 제공합니다. HUD는 감자가 도착하는 순서에 맞춰 숫자를 갱신합니다.

UE 5.8.4의 `L_Farm` PIE에서 첫 성장 판정 뒤 48포기가 1단계와 2단계로 나뉘는 것을 확인했습니다. 버튼을 일찍 떼거나 범위를 벗어나면 수확이 취소됐습니다. 1알, 2알, 3알을 수확해 한 포기만 사라지고, 각 아이콘이 커졌다가 작아지며 도착한 순서대로 숫자가 오르는 것을 확인했습니다. 수확 도중 호미로 화면이 가려지던 문제는 본의 스케일을 상속하지 않도록 수정하고, 수확 중 화면을 다시 촬영해 확인했습니다.

## 툰 그림자와 외곽선

`L_Farm`의 **Farm Toon Rendering** 볼륨이 밭과 지형, 가판대, 캐릭터를 포함한 화면에 공통 후처리를 적용합니다. 그림자에서는 원래 표면 색에 선명한 하늘색 `#4AA5FF`를 곱합니다. 그래서 같은 그림자 안에서도 흙길과 잔디의 색이 구분됩니다. 물체의 실루엣과 표면이 꺾이는 부분에는 짙은 남색 외곽선이 생깁니다.

Content Browser의 `Content/Rendering/Toon/MI_PP_FarmToon`에서 **Shadow Tint**와 **Shadow Strength**로 그림자 색과 강도를 바꿉니다. 공용 **Outline Width** 기본값은 1.05픽셀입니다. 싹이 나온 감자 포기에는 스텐실 값 17과 **Potato Outline Width**를 사용해 바깥 윤곽을 약 2.15픽셀로 강조합니다. 다른 맵에서도 같은 스타일을 쓰려면 무한 범위 Post Process Volume에 이 인스턴스를 추가합니다.

**Farm Sun**과 **Farm Skylight**는 실시간 조명을 사용합니다. `M_FarmArtPalette`는 성장 단계의 인스턴스 메시에서 사용할 수 있도록 설정했습니다.

## 농부 캐릭터

`BP_FarmPlayer`의 **Mesh**는 `SKM_Farmer`, **Anim Class**는 `ABP_Farmer`입니다. 농부는 머리가 크고 팔다리가 짧은 약 3등신입니다. 동그란 코와 반달 모양의 웃는 눈을 그린 시안으로 모델을 제작했습니다. 관련 에셋은 `Content/Character/Player/Farmer`에 있습니다.

`ABP_Farmer`는 바닥과 평행한 이동 속도를 읽어 `A_Farmer_Idle`과 `A_Farmer_Walk`를 섞습니다. 이동 거리는 Character Movement가 계산하고, 걷기 클립은 제자리에서 반복됩니다. 짧아진 걸음에 맞춘 최고 이동 속도는 165 cm/s이며, `BP_FarmPlayer`의 **Character Movement → Max Walk Speed**에서 조절합니다.

`M_Farmer`와 `M_FarmTree`는 기본 색상 텍스처를 쓰는 불투명 머티리얼입니다. 맵의 **Farm Toon Rendering**이 농부와 나무에 하늘색 그림자와 얇은 외곽선을 적용합니다.

농부와 색상 텍스처는 승인한 ImageGen 시안을 사용해 Meshy Image to 3D API로 생성했습니다. 농부는 UE5 Mannequin 템플릿으로 리깅한 뒤 전용 스켈레톤으로 가져왔습니다. 걷기는 리깅에 포함된 클립이고 대기는 Meshy 라이브러리의 `Idle_02`입니다. 울타리와 밭은 프로젝트에서 제작한 메시와 색상 팔레트를 사용합니다. [Meshy 이용약관](https://www.meshy.ai/terms-of-use)

UE 5.8.4에서 농부와 성장 Blueprint를 컴파일했습니다. `L_Farm`의 PIE에서 농부의 걷기와 대기 전환, 울타리 충돌도 확인했습니다.
