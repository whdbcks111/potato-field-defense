# 감자밭 플레이 공간

`Content/Maps/L_Farm.umap`에서 **Play**를 누르면 감자밭 옆에서 시작합니다. **WASD**로 이동합니다. 카메라는 캐릭터를 따라가며 위에서 비스듬히 내려다보는 각도를 유지합니다.

## 맵 배치

가운데에는 감자밭 네 구역과 그 사이를 지나는 길이 있습니다. 주황색과 크림색 천막은 무기를 팔 가판대 자리입니다. 울타리 세 면의 문은 앞으로 고구마 좀비가 들어올 방향을 표시합니다. 밭과 길은 서로 오갈 수 있고, 바깥 울타리와 닫힌 문에는 충돌이 있습니다.

이 맵은 이동과 공간 배치를 확인하는 프로토타입입니다. 감자 싹, 가판대와 출입구는 기획서의 위치를 확인하기 위한 장식입니다.

## 툰 그림자와 외곽선

`L_Farm`의 **Farm Toon Rendering** 볼륨이 밭과 지형, 가판대, 캐릭터를 포함한 화면에 공통 후처리를 적용합니다. 그림자에서는 원래 표면 색에 탁한 하늘색 `#719BB5`을 곱합니다. 그래서 같은 그림자 안에서도 흙길과 잔디의 색이 구분됩니다. 물체의 실루엣과 표면이 꺾이는 부분에는 짙은 남색 외곽선이 생깁니다.

Content Browser의 `Content/Rendering/Toon/MI_PP_FarmToon`에서 **Shadow Tint**와 **Shadow Strength**로 그림자 색과 강도를 바꿉니다. **Outline Tint**와 **Outline Width**로 선의 색과 두께를 바꿉니다. 외곽선 폭 기본값은 1.05픽셀입니다. 다른 맵에서도 같은 스타일을 쓰려면 무한 범위 Post Process Volume에 이 인스턴스를 추가합니다.

## 캐릭터 교체 위치

`Content/Character/Player/BP_FarmPlayer.uasset`에서 캐릭터의 **Mesh**와 **Anim Class**를 교체합니다. 현재는 [Epic의 Third Person 템플릿](https://dev.epicgames.com/documentation/unreal-engine/third-person-template-in-unreal-engine)의 Quinn 메시와 이동 애니메이션을 사용합니다. 카메라와 충돌 캡슐은 같은 Blueprint의 별도 컴포넌트에서 편집할 수 있습니다. 농부 모델의 리그가 다르면 IK Retargeter로 걷기 애니메이션을 옮깁니다. 농부의 기본 텍스처를 일반 불투명 머티리얼에 연결하면 맵의 툰 후처리가 그 위에 적용됩니다.
