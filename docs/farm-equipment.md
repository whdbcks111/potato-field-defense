# 장비와 부착 API

## 새 무기 추가

1. Content Browser에서 `/Game/Item/Weapons/DA_FarmSlingshot`이나 `DA_FarmPotatoCannon`을 복제한다. 새 에셋에 이름, 아이콘, 감자 가격을 설정한다. 같은 에셋을 여러 가판대에 연결하면 구매 기록을 공유한다.
2. `HeldMesh`와 `GripSocket`을 지정한다. 기본 소켓은 농부의 오른손 본 `hand_r`이다. 소켓 기준 위치는 `GripOffset`, 회전은 `GripRotation`, 월드 배율은 `GripScale`로 조절한다.
3. 발사체 메시, 크기, 속도, 사거리, 피해량, 범위와 발사 간격을 설정한다. `CombatEffects`에 공용 이펙트 에셋을 지정한다. `ImpactStyle`의 기본값 `ByRadius`는 범위가 0이면 금빛 타격선, 양수면 주황색 충격파를 선택한다. `GoldSparks`와 `OrangeRing`은 범위와 무관하게 연출을 고정한다.
4. 가판대의 `FarmWeaponShopTarget` 컴포넌트에서 `WeaponOffers` 배열에 새 에셋을 추가한다. 배열 순서대로 상품 행이 생긴다. 실제 해상도에서 마지막 상품까지 보이는지 확인한다.
5. PIE에서 잔액 부족, 최초 결제, 무료 재장착, 우클릭 수확 중 숨김과 공격 차단, 취소·완료 후 복귀, 좌클릭 명중을 확인한다.

이 절차는 현재 직선으로 발사하는 감자 발사체를 공유하는 무기에 적용한다. 새로운 공격 방식이 필요해지면 전투 컴포넌트에서 발사 방식을 확장하고 구매와 부착 처리는 그대로 사용한다.

## 공용 부착 API

[UFarmAttachmentComponent](../Source/UnrealFinalProject/Public/Equipment/FarmAttachmentComponent.h)는 블루프린트와 C++에서 사용한다. 다른 액터에도 컴포넌트를 추가할 수 있다. 슬롯 이름은 이 컴포넌트 안에서만 유효하다. 소켓은 실제로 붙이는 본이나 소켓의 이름이다. 같은 손에도 여러 슬롯을 둘 수 있다.

| 호출 | 동작 |
| --- | --- |
| `AttachMesh(Slot, Parent, Socket, Mesh, Offset)` | 등록된 스켈레탈 메시의 소켓에 표시용 정적 메시를 붙인다. 성공하면 같은 슬롯의 이전 메시를 정리하고 새 컴포넌트를 반환한다. 잘못된 소켓이나 빈 메시를 넘기면 기존 슬롯을 유지하고 null을 반환한다. |
| `GetAttachedMesh(Slot)` | 현재 부착물을 조회한다. 없으면 null을 반환한다. |
| `SetSlotVisible(Slot, bVisible)` | 슬롯의 표시만 바꾼다. |
| `DetachMesh(Slot)` | 지정한 부착물을 해제한다. 빈 슬롯에 다시 호출해도 안전하다. |
| `ClearAttachments()` | 이 컴포넌트가 만든 부착물을 모두 정리한다. 종료 시에도 호출된다. |

예를 들어 왼손 소품은 아래처럼 별도 슬롯을 쓴다. 위치와 회전은 소켓을 따라가며 크기는 본 스케일을 상속하지 않는다. 생성된 컴포넌트에는 충돌이나 내비게이션 영향이 없다.

```cpp
Attachments->AttachMesh(TEXT("Basket"), FarmerMesh, TEXT("hand_l"), BasketMesh, FTransform::Identity);
Attachments->SetSlotVisible(TEXT("Basket"), false);
Attachments->DetachMesh(TEXT("Basket"));
```

플레이어 컨트롤러의 `Attachments`에서 `Weapon`과 `HarvestTool`은 각각 장착 무기와 수확 호미가 사용한다. 수확 중에는 무기를 숨긴다. 폰이 바뀌면 이전 슬롯을 비우고 인벤토리에서 선택한 무기를 새 폰에 다시 붙인다. 새 장비의 표시가 실패하면 컨트롤러는 이전 무기가 계속 보이지 않도록 해당 슬롯을 비운다.

## 상태와 호출 흐름

- `UFarmWeaponInventoryComponent::PurchaseOrEquip`가 보유 여부와 감자 결제를 처리한다. 현재 선택은 `GetEquippedWeapon`으로 읽는다.
- `AFarmPlayerController`가 상점과 홀드 상태를 확인한다. `UFarmWeaponAttackComponent::GetCursorAim`으로 조준하고 `TryFire`가 발사에 성공했을 때만 재사용 대기를 시작한다. 좌클릭을 누르고 있으면 재사용 대기 후 다시 발사한다. 무기를 바꿔도 진행 중인 대기는 유지한다. 상점과 [포탑 배치](farm-turrets.md)에서는 구매나 설치 입력이 공격으로 이어지지 않는다.
- `AFarmPotatoProjectile::Launch`가 발사 당시 피해와 연출을 보관한다. 비행 중 장비를 바꿔도 이미 발사된 감자에는 영향이 없다.
- `AFarmImpactBurst::GetPreset`이 명중·작물 파괴·좀비 처치에 쓸 섬광, 강조선, 파편, 먼지와 지속 시간을 결정한다. 두 파티클 그룹은 같은 생성 함수를 사용한다.

## 검증 기록

2026-12-12 UE 5.8.4 에디터 빌드와 관련 블루프린트 7개 컴파일을 통과했다. 감자밭 PIE에서 다음 동작을 확인했다.

- 소켓 오류 시 기존 슬롯 유지, 같은 슬롯 교체, 숨김과 반복 해제, 조종 해제 후 다시 조종할 때 왼손 소켓·위치·0.75배 크기 적용
- 무기 두 개 구매와 무료 재장착, 호미 전환 중 좌클릭 차단, 수확 취소 후 원래 장비 복구
- 창 모드에서 새총 단일 명중, 대포 범위 명중, 넉백, 처치 파편 정리
- 같은 포기 두 번 수확과 HUD 합계 일치, 작물 파괴 후 잔상 정리. 체력바의 감소 시간을 테스트용으로 0.70초까지 늘리고 블루프린트를 컴파일한 뒤 파괴 0.60초 시점에도 잔상이 남는 것을 확인했다.

## 상품과 공격 방식

`BP_FarmWeaponStall`에 등록된 상품을 `UFarmWeaponShop`이 무기와 포탑으로 분류한다. 상품의 `Summary`가 가격 옆에 표시된다. 소지품은 구매한 무기를 기억하고 포탑은 매번 설치 성공 시에만 결제한다.

- `UFarmWeaponDefinition::Volley`는 한 번에 발사하는 수다. `DA_Corn`은 3개를 13도 간격으로 발사하며 재사용 대기는 한 번만 적용한다.
- `UFarmTurretDefinition::ArcRange`는 연쇄 피해가 닿는 거리다. 0이면 연쇄가 없다. `DA_Storm`은 350cm 이내에서 아직 맞지 않은 가장 가까운 적을 찾아 총 세 마리까지 이어진다. `AFarmImpactBurst::Arc`가 두 대상 사이를 0.16초 동안 연결한다.
