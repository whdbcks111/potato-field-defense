# 감자밭 플레이 공간

`Content/Maps/L_Farm.umap`에서 **Play**를 누르면 감자밭 옆에서 시작합니다. **WASD**로 이동합니다. 카메라는 캐릭터를 따라가며 위에서 비스듬히 내려다보는 각도를 유지합니다.

## 맵 배치

가운데에는 감자밭 네 구역과 그 사이를 지나는 길이 있습니다. 주황색과 크림색 천막은 무기를 팔 가판대 자리입니다. 울타리 세 면의 문은 앞으로 고구마 좀비가 들어올 방향을 표시합니다. 밭과 길은 서로 오갈 수 있고, 바깥 울타리와 닫힌 문에는 충돌이 있습니다.

이 맵은 이동과 공간 배치를 확인하는 프로토타입입니다. 감자 싹, 가판대와 출입구는 기획서의 위치를 확인하기 위한 장식입니다.

울타리 바깥의 나무 13그루는 `Content/Environment/Farm/Trees`의 `SM_FarmTree`를 공유합니다. 나무마다 높이와 방향을 조금씩 다르게 배치했습니다. 나무는 장식이며, 울타리가 이동 경계를 정합니다.

## 툰 그림자와 외곽선

`L_Farm`의 **Farm Toon Rendering** 볼륨이 밭과 지형, 가판대, 캐릭터를 포함한 화면에 공통 후처리를 적용합니다. 그림자에서는 원래 표면 색에 탁한 하늘색 `#719BB5`을 곱합니다. 그래서 같은 그림자 안에서도 흙길과 잔디의 색이 구분됩니다. 물체의 실루엣과 표면이 꺾이는 부분에는 짙은 남색 외곽선이 생깁니다.

Content Browser의 `Content/Rendering/Toon/MI_PP_FarmToon`에서 **Shadow Tint**와 **Shadow Strength**로 그림자 색과 강도를 바꿉니다. **Outline Tint**와 **Outline Width**로 선의 색과 두께를 바꿉니다. 외곽선 폭 기본값은 1.05픽셀입니다. 다른 맵에서도 같은 스타일을 쓰려면 무한 범위 Post Process Volume에 이 인스턴스를 추가합니다.

## 농부 캐릭터

`BP_FarmPlayer`의 **Mesh**는 `SKM_Farmer`, **Anim Class**는 `ABP_Farmer`입니다. 농부는 머리가 크고 팔다리가 짧은 약 3등신입니다. 쿼터뷰에서 몸이 보이도록 밀짚모자 챙을 줄였습니다. 관련 에셋은 `Content/Character/Player/Farmer`에 있습니다.

`ABP_Farmer`는 바닥과 평행한 이동 속도를 읽어 `A_Farmer_Idle`과 `A_Farmer_Walk`를 섞습니다. 이동 거리는 Character Movement가 계산하고, 걷기 클립은 제자리에서 반복됩니다. 짧아진 걸음에 맞춘 최고 이동 속도는 165 cm/s이며, `BP_FarmPlayer`의 **Character Movement → Max Walk Speed**에서 조절합니다.

`M_Farmer`와 `M_FarmTree`는 기본 색상 텍스처를 쓰는 불투명 머티리얼입니다. 맵의 **Farm Toon Rendering**이 농부와 나무에 하늘색 그림자와 얇은 외곽선을 적용합니다.

모델과 색상 텍스처는 Meshy Text to 3D API로 생성했습니다. 농부는 UE5 Mannequin 템플릿으로 리깅한 뒤 전용 스켈레톤으로 가져왔습니다. 걷기는 리깅에 포함된 클립이고 대기는 Meshy 라이브러리의 `Idle_02`입니다. [Meshy 이용약관](https://www.meshy.ai/terms-of-use)

UE 5.8.4에서 플레이어와 애니메이션 Blueprint를 컴파일했습니다. `L_Farm`의 PIE에서 이동과 걷기, 키를 뗀 뒤 대기 상태 복귀, 새 나무 13그루의 배치와 바닥 접점을 확인했습니다.
