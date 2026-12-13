# 장비와 부착 API

농부가 드는 장비는 토끼의 **제작소 → 무기**에서 만든다. 처음에만 재료가 든다. **무기 강화**는 지금 든 장비에 적용되며 다른 장비를 들었다가 돌아와도 이번 판에서 올린 수치는 남는다. 표는 강화와 패시브를 적용하기 전 수치다. 연속타·관통·지속 피해를 모두 합친 값과 다를 수 있다.

| 장비 | 재료 | 공격력 | 간격(초) | 사거리(m) | 쓰임새 |
|---|---|---:|---:|---:|---|
| 감자 새총 | 감자 3 | 1.35 | 0.36 | 15.3 | 알감자를 빠르게 날려요 |
| 매시드 포테이토 건 | 감자 7 | 1.85 | 0.52 | 12.4 | 으깬 감자로 여럿의 발을 묶어요 |
| 감자 그라탕 대포 | 감자 12 + 새순 2 | 5.6 | 1.16 | 13.1 | 뜨거운 치즈가 3초간 퍼져요 |
| 회오리 감자 | 감자 9 + 결정 1 | 3.6 | 0.84 | 13.4 | 바람이 무리를 멀리 밀어내요 |
| 통감자 대포 | 감자 6 | 3.8 | 0.92 | 12.9 | 통감자가 한꺼번에 터져요 |
| 감자튀김 한 컵 | 감자 8 | 1.8 | 0.69 | 10.6 | 바삭한 튀김을 세 갈래로 쏴요 |
| 감자 꼬치 | 감자 10 + 새순 1 | 3.6 | 0.65 | 18.1 | 한 줄로 선 적을 관통해요 |
| 통통 알감자 | 감자 8 | 2.1 | 0.42 | 15.4 | 맞고 튀어 옆 좀비도 맞혀요 |
| 벌꿀 감자칩 | 감자 12 + 새순 3 | 1.65 | 0.25 | 15.1 | 다섯 번째 감자칩이 세 배로 강해요 |
| 햇살 군감자 | 감자 11 | 3.15 | 0.74 | 14.1 | 불붙은 감자가 2초 동안 태워요 |
| 반달 웨지감자 | 감자 14 + 결정 2 | 5.15 | 0.76 | 18.8 | 체력 절반 아래 적에게 큰 피해 |
| 감자꽃 지팡이 | 감자 12 + 결정 1 | 2.95 | 0.54 | 16.9 | 적을 따라가 5초 동안 약하게 해요 |

공격력, 공격 속도, 사거리를 각각 세 번까지 올린다. 한 항목의 단계별 비용은 감자 6개, 11개, 16개다. 한 단계마다 기본 공격력의 70%를 더하거나 기본 공격 간격의 10%를 빼거나 사거리를 1.5m 늘린다. **알뜰살뜰**을 고르면 매번 감자 1개를 덜 쓴다. [강화 계산](../Source/UnrealFinalProject/Private/Item/FarmGearLevels.cpp)과 [재료·보상](farm-rewards.md)을 함께 본다.

## 새 무기 추가

1. `/Game/Item/Weapons`의 기존 데이터 에셋을 복제한다. `DisplayName`과 `Summary`는 화면에 표시할 이름과 역할이다. 기존 에셋 파일명은 참조를 유지하기 위해 그대로 둔다.
2. `PotatoPrice`와 추가 재료 `Ingredient`, `IngredientCount`를 지정한다. 보유 여부는 제작법 에셋별로 관리한다.
3. `HeldMesh`의 원점을 손잡이에 맞춘다. `GripSocket`은 오른손 본 `hand_r`이다. `GripOffset`은 본의 로컬 좌표이고 `GripScale`은 본 배율을 상속하지 않는다. `bAlignToFacing`을 켜면 `GripRotation`의 기준은 농부 정면이다. 손 위치는 걷기 애니메이션을 따라가고 방향은 손목 회전과 분리된다. 꺼 두면 소켓 기준 회전이다.
4. `ProjectileMesh`, `Technique`, `Volley`, 공격력·주기·거리와 해당 방식의 효과를 정한다. `FireCue`는 사운드 목록과 연결한다. `ImpactSheet`를 지정하면 프레임 크기와 개수도 넣는다. 직접 쓰는 장비 아이콘은 [언리얼에서 꺼낸 3D 모델을 렌더링](farm-content.md)한다.
5. `BP_FarmWeaponStall`의 `ShopInteraction.WeaponOffers`에 등록한다. 같은 동작은 데이터만 추가한다. 새 동작이 있어야 할 때만 해당 공격·투사체 구현을 확장한다.
6. 실제 화면에서 손잡이, 모델의 재질, 메뉴 페이지, 준비 중 제작, 재료 부족, 무료 재장착, 수확 중 숨김, 취소 후 복귀와 연속 발사를 확인한다.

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

플레이어 컨트롤러의 `Attachments`에서 `Weapon`과 `HarvestTool`은 각각 장착 무기와 수확 괭이가 사용한다. 수확 중에는 무기를 숨긴다. 폰이 바뀌면 이전 슬롯을 비우고 인벤토리에서 선택한 무기를 새 폰에 다시 붙인다. 새 장비의 표시가 실패하면 컨트롤러는 이전 무기가 계속 보이지 않도록 해당 슬롯을 비운다.

## 상태와 호출 흐름

- `UPotatoWalletComponent::CanCraft`와 `TryCraft`는 감자와 추가 재료를 한꺼번에 검사한다. `UFarmWeaponInventoryComponent::PurchaseOrEquip`는 보유 여부와 선택을 관리한다. `GetEquippedWeapon`은 원본, `EquippedStats`는 강화가 적용된 이번 판의 수치를 돌려준다.
- `AFarmPlayerController`가 입력 상태를 확인하고 `UFarmWeaponAttackComponent::TryFire`가 발사 성공 시 재사용 대기를 시작한다. 좌클릭 유지 중에는 대기가 끝날 때마다 발사한다. 손에 든 모델은 성공한 발사에 맞춰 약 0.18초간 움직인다. 제작소나 [포탑 배치](farm-turrets.md) 중에는 공격을 차단한다.
- `AFarmPotatoProjectile`이 직격·연쇄·장판을 처리한다. 감자 그라탕은 밭 위와 길 위의 높이를 구분하고, 뒤늦게 들어온 적에게도 영향을 준다. 반달 웨지감자는 대상의 체력이 절반 이하일 때 2.6배, 벌꿀 감자칩은 다섯 번째 공격에서 3배의 피해를 준다.
- `AFarmSeedImpact`가 스프라이트 시트를 재생한다. `AFarmImpactBurst`는 `DA_FarmCombatEffects`의 감자 껍질, 고구마 단면, 잎, 흙덩이를 인스턴스 메시로 흩뿌린다. `Arc`는 두 지점 사이로 전기 불꽃을 보낸다. 파편과 시트의 수명은 원래 대상과 독립적이다.

[제작소와 발사 검증](farm-testing.md)
