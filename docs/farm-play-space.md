# 감자밭 플레이 공간

`Content/Maps/L_Farm.umap`에서 **Play**를 누르면 감자밭 옆에서 시작합니다. **WASD**로 이동합니다. 카메라는 캐릭터를 따라가며 위에서 비스듬히 내려다보는 각도를 유지합니다.

## 맵 배치

가운데에는 감자밭 네 구역과 그 사이를 지나는 길이 있습니다. 주황색과 크림색 천막은 무기를 팔 가판대 자리입니다. 울타리 세 면의 문은 앞으로 고구마 좀비가 들어올 방향을 표시합니다. 밭과 길은 서로 오갈 수 있고, 바깥 울타리와 닫힌 문에는 충돌이 있습니다.

이 맵은 이동과 공간 배치를 확인하는 프로토타입입니다. 감자 싹, 가판대와 출입구는 기획서의 위치를 확인하기 위한 장식입니다.

## 캐릭터 교체 위치

`Content/Character/Player/BP_FarmPlayer.uasset`에서 캐릭터의 **Mesh**와 **Anim Class**를 교체합니다. 현재는 [Epic의 Third Person 템플릿](https://dev.epicgames.com/documentation/unreal-engine/third-person-template-in-unreal-engine)의 Quinn 메시와 이동 애니메이션을 사용합니다. 카메라와 충돌 캡슐은 같은 Blueprint의 별도 컴포넌트에서 편집할 수 있습니다. 농부 모델의 리그가 다르면 IK Retargeter로 걷기 애니메이션을 옮기고, 메시의 머티리얼 슬롯에 툰 머티리얼을 연결합니다.
