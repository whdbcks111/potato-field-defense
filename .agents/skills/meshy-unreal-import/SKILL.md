---
name: meshy-unreal-import
description: Meshy에서 만든 GLB 또는 FBX 모델과 텍스처를 Unreal Engine의 Static Mesh나 Skeletal Mesh로 가져오고 리그, 머티리얼, 스케일과 애니메이션을 확인한다. Meshy API 생성과 다운로드에는 기존 meshy-api 스킬을 함께 사용한다.
---

# Meshy 모델 Unreal 가져오기

- 사용자가 제공한 결과 파일과 기존 작업 ID를 먼저 확인한다. 생성·조회·다운로드가 필요하면 공용 `meshy-api` 스킬의 API 절차와 기존 로컬 인증을 사용한다. 재시도 전에 기존 작업 상태를 확인한다.
- [AGENTS.md](../../../AGENTS.md)와 대상 콘텐츠 폴더를 읽는다. 정적 모델은 프로젝트에서 사용하는 FBX 또는 GLB 가져오기 경로를 확인한다. 스켈레톤·애니메이션이 있으면 FBX와 필요한 텍스처를 확보하고 Unreal의 Skeletal Mesh 가져오기를 사용한다. Blender에서 축·원점·스케일을 정리했다면 가져오기 단계에서 같은 보정을 중복 적용하지 않는다.
- 정적 모델은 Static Mesh Editor에서 크기(cm), 앞 방향, 바닥 피벗, 머티리얼 슬롯과 필요한 충돌을 확인한다. 텍스처는 Base Color의 sRGB와 Normal·ORM 등 데이터 맵의 설정과 채널 연결을 확인한다.
- 리깅된 모델은 Skeleton Tree, 바인드 포즈와 스킨 가중치를 검사한다. 날개·꼬리처럼 자동 리그에서 빠질 수 있는 부분은 Blender에서 본과 변형을 먼저 확인한다. 기존 Skeleton과 실제로 호환되는지를 확인한 뒤 재사용하고, 다른 리그의 애니메이션이 필요하면 IK Rig·IK Retargeter를 검토한다.
- 기존 메시 교체는 Reimport를 먼저 검토하고 머티리얼 슬롯·소켓·Skeleton·Blueprint 참조를 확인한다. 결과를 메시 편집기와 필요한 경우 대상 레벨에서 확인하고 원본 파일, 생성 작업 ID가 있는 경우 그 ID, Unreal 에셋 경로를 기록한다.
- 3D 재구성용 캐릭터 참조는 시제품 제작에만 사용하고 그대로 2D 캐릭터 그림으로 노출하지 않는다. 각 모델은 실루엣과 동작을 구별하고 쿼터뷰와 근접 화면에서 확인한다.
