# 감자밭 플레이 공간

`Content/Maps/L_Farm.umap`에서 **Play**를 누르면 감자밭 옆에서 시작합니다. **WASD**로 이동합니다. 카메라는 캐릭터를 따라가며 위에서 비스듬히 내려다보는 각도를 유지합니다.

## 맵 배치

가운데에는 감자밭 네 구역과 그 사이를 지나는 길이 있습니다. 주황색과 크림색 천막은 무기를 팔 가판대 자리입니다. 울타리 세 면의 문은 앞으로 고구마 좀비가 들어올 방향을 표시합니다. 밭과 길은 서로 오갈 수 있고, 바깥 울타리와 닫힌 문에는 충돌이 있습니다.

감자밭은 플레이를 시작하면 자랍니다. 가장자리 나무 울타리와 닫힌 문은 이동을 막습니다. 가판대와 문은 기획서에 나온 위치에 있습니다.

울타리 바깥의 나무 13그루는 `Content/Environment/Farm/Trees`의 `SM_FarmTree`를 공유합니다. 나무마다 높이와 방향을 조금씩 다르게 배치했습니다. 나무는 장식이며, 울타리가 이동 경계를 정합니다.

울타리와 문 모델은 `Content/Environment/Farm/Fence`에 있습니다. 울타리와 문의 보이는 나무 형태와 이동을 막는 충돌을 별도 액터로 관리합니다.

## 감자 성장

밭 4곳에서 각각 감자 12포기가 자랍니다. **Play**를 누르면 1단계부터 시작해 3초마다 한 단계씩 자라며, 27초 뒤 10단계에 도달합니다. 10단계에서는 땅 위로 감자가 살짝 보여요.

| 단계 | 화면에서 보이는 변화 |
| --- | --- |
| 1–3 | 흙이 살짝 솟아 있고, 어린 싹과 첫 잎이 나옵니다. |
| 4–5 | 줄기가 커지고 잎이 여러 방향으로 뻗습니다. |
| 6–8 | 꽃봉오리에서 연보라색 꽃이 피고 꽃송이가 늘어납니다. |
| 9–10 | 잎이 노랗게 변하고 감자가 흙 밖으로 조금 보입니다. |

`BP_PotatoGrowth`의 **Stage Seconds**에서 밭마다 한 단계에 걸리는 시간을 바꿀 수 있습니다. 성장 모습은 `Content/Environment/Farm/Crops`의 `SM_PotatoGrowth_01`부터 `SM_PotatoGrowth_10`까지 순서대로 사용합니다.

## 툰 그림자와 외곽선

`L_Farm`의 **Farm Toon Rendering** 볼륨이 밭과 지형, 가판대, 캐릭터를 포함한 화면에 공통 후처리를 적용합니다. 그림자에서는 원래 표면 색에 선명한 하늘색 `#4AA5FF`를 곱합니다. 그래서 같은 그림자 안에서도 흙길과 잔디의 색이 구분됩니다. 물체의 실루엣과 표면이 꺾이는 부분에는 짙은 남색 외곽선이 생깁니다.

Content Browser의 `Content/Rendering/Toon/MI_PP_FarmToon`에서 **Shadow Tint**와 **Shadow Strength**로 그림자 색과 강도를 바꿉니다. **Outline Tint**와 **Outline Width**로 선의 색과 두께를 바꿉니다. 외곽선 폭 기본값은 1.05픽셀입니다. 다른 맵에서도 같은 스타일을 쓰려면 무한 범위 Post Process Volume에 이 인스턴스를 추가합니다.

## 농부 캐릭터

`BP_FarmPlayer`의 **Mesh**는 `SKM_Farmer`, **Anim Class**는 `ABP_Farmer`입니다. 농부는 머리가 크고 팔다리가 짧은 약 3등신입니다. 동그란 코와 반달 모양의 웃는 눈을 그린 시안으로 모델을 제작했습니다. 관련 에셋은 `Content/Character/Player/Farmer`에 있습니다.

`ABP_Farmer`는 바닥과 평행한 이동 속도를 읽어 `A_Farmer_Idle`과 `A_Farmer_Walk`를 섞습니다. 이동 거리는 Character Movement가 계산하고, 걷기 클립은 제자리에서 반복됩니다. 짧아진 걸음에 맞춘 최고 이동 속도는 165 cm/s이며, `BP_FarmPlayer`의 **Character Movement → Max Walk Speed**에서 조절합니다.

`M_Farmer`와 `M_FarmTree`는 기본 색상 텍스처를 쓰는 불투명 머티리얼입니다. 맵의 **Farm Toon Rendering**이 농부와 나무에 하늘색 그림자와 얇은 외곽선을 적용합니다.

농부와 색상 텍스처는 승인한 ImageGen 시안을 사용해 Meshy Image to 3D API로 생성했습니다. 농부는 UE5 Mannequin 템플릿으로 리깅한 뒤 전용 스켈레톤으로 가져왔습니다. 걷기는 리깅에 포함된 클립이고 대기는 Meshy 라이브러리의 `Idle_02`입니다. 울타리와 밭은 프로젝트에서 제작한 메시와 색상 팔레트를 사용합니다. [Meshy 이용약관](https://www.meshy.ai/terms-of-use)

UE 5.8.4에서 농부와 성장 Blueprint를 컴파일했습니다. `L_Farm`의 PIE에서 농부의 걷기와 대기 전환, 울타리 충돌, 감자 48포기의 10단계 전환과 최종 상태 유지를 확인했습니다.
