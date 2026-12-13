# 모델·화면·음향 제작 기록

## Meshy

신규 모델은 프로젝트 계정에서 생성했다. 사용 조건은 [Meshy 약관](https://www.meshy.ai/terms-of-use)과 해당 계정의 생성 시점 조건을 따른다. 리깅 결과에서 스켈레톤과 이동 애니메이션을 가져왔다. 덩굴 대왕은 `BP_VineHeart`의 본체와 스플라인을 따라 움직이는 줄기를 조합한다. [이전 캐릭터와 왕고구마](harvest-run.md#모델-제작-기록), [토끼와 초기 포탑](farm-turrets.md#meshy-제작-기록)도 참조한다.

| 용도 | 원본 | 모델 작업 | 리깅 | 공격 |
|---|---|---|---|---|
| 갑옷형 | Shell | 01a26d9f-631c-743d-895d-558ab8501bd6 | 01a26da0-47d7-72c7-9b9b-7dfc25234476 | 01a26da0-8b08-7785-82c6-b802230ed22f |
| 회복형 | Medic | 01a26da0-448f-74e8-87e0-69d066f4e066 | 01a26da1-72e3-729f-803d-b2f5574d6470 | 01a26da1-b785-76f9-a203-78a3f3402a0d |
| 스케이터 | Skater | 01a26da0-8ddd-7547-b0a1-2cb796f99392 | 01a26da1-890a-7669-b4eb-f2a590843df7 | 01a26da1-cd85-72be-91c4-603fb0266274 |
| 포자형 | Spore | 01a26da0-a695-718a-8618-514426727ec6 | 01a26da1-bf93-7104-9ff4-8c6cf265938b | 01a26da2-02fa-7636-a82c-55b894da91ea |
| 피리꾼 | Piper | 01a26da1-d2f9-7052-a095-67c00cb7d25d | 01a26da2-59b4-71ff-821e-9c405f51df63 | 01a26da2-9d73-777a-8ab5-3a2081a2d3c6 |
| 덩치형 | Brute | 01a26da1-e8d1-7734-a70d-653685a8d466 | 01a26da2-e4e7-75b2-9ba4-e552b4184871 | 01a26da3-283e-7593-8f40-87394e0bca95 |
| 방해꾼 | Hex | 01a26da2-1ec0-7018-9f3b-ffd2508dbfed | 01a26da3-01f7-73a3-b4b3-2138bb4f72e9 | 01a26da3-455b-7186-89ba-d93baf108483 |
| 요리사 | Chef | 01a26d9f-6321-7669-b461-544f80787a08 | 01a26d9f-e638-72ac-9a44-64218d3a04db | 01a26da0-2919-7291-b9be-93b401624bc8 |
| 달빛 도사 | Sage | 01a26d9f-630f-73c8-99fc-1d5fc7c591bc | 01a26da0-2f74-7359-861b-e2070bdcd719 | 01a26da0-7260-735c-9ad7-2490cf9efbdd |
| 덩굴 대왕 | Head | 01a26da4-8a81-7178-83ce-ed6b00cb11d2 | — | — |
| 선인장 산탄탑 | Cactus | 01a26da5-9f2a-77ad-ac78-69cac29d4d6d | — | — |
| 벌집 감속탑 | Honey | 01a26da6-85d3-72e0-813c-1b6af7165d84 | — | — |
| 새벽 종탑 | Chime | 01a26da6-9abd-7279-b24c-9cd83b4e4635 | — | — |
| 불고추 화염탑 | Pepper | 01a26da6-adff-764e-ae2c-057f2a6837d9 | — | — |

## 장비와 밭의 입체 모델

Meshy가 생성 요청에 `credit_limit_reached`를 반환한 뒤에는 ImageGen으로 만든 [프로젝트용 모델링 참조](../Tools/Art/References)와 로컬 3D 재구성 도구를 사용했다. [TripoSR 소스](https://github.com/VAST-AI-Research/TripoSR/tree/107cefdc244c39106fa830359024f6a2f1c78871)와 [모델 가중치](https://huggingface.co/stabilityai/TripoSR/tree/5b521936b01fbe1890f6f9baed0254ab6351c04a)의 [MIT 고지](licenses/TripoSR-MIT.txt)를 남긴다. 가중치와 작업용 캐시는 게임에 포함하지 않는다.

하나씩 분리한 참조에서 표면을 복원하고 Blender에서 삼각형 수를 줄인 뒤 UV에 색을 구웠다. 손잡이 원점, 장비가 향하는 방향과 지면 높이를 보정하고 언리얼에서 다시 내보내 노멀과 접선을 확인했다. 참조 그림은 캐릭터 UI에 사용하지 않는다.

| 참조 PNG | 용도 | 게임 경로 |
|---|---|---|
| Barn, Meals, Spiral, Sweets | 괭이와 감자 요리 무기 12종 | `/Game/Item/Kitchen` |
| Bites, Spiral, Barn | 투사체와 줄기 | `/Game/Item/Kitchen`, `/Game/Character/Enemy/Vine` |
| Fields, Back | 풍년 북탑, 네잎 풍차탑, 등불 저격탑, 가마솥 대포의 앞·뒤 | `/Game/Item/Kitchen` |
| Harvest, Clumps | 씨감자부터 완숙까지 열 단계와 망가진 흙 | `/Game/Environment/Farm/PotatoPatch` |
| Flecks | 감자 껍질, 고구마 조각, 잎, 흙덩이 | `/Game/Effects/Kitchen` |
| Loam | [두둑 표면 생성](../Tools/Art/farm_soil.py) | `SM_HearthLoam` |
| T_GratinPool | [치즈가 퍼지는 표면 생성](../Tools/Art/gratin_surface.py) | `SM_GratinPool` |

## 제작소 아이콘

1. Unreal Editor에서 [export_equipment.py](../Tools/Art/export_equipment.py)를 실행한다. `BP_FarmWeaponStall`에 등록된 장비가 직접 참조하는 `HeldMesh`와 재질을 `Saved/WorkshopModels`에 GLB로 내보낸다. `index.json`에 제작법과 원본·아이콘 대응을 기록한다.
2. Blender 5.2.1로 [render_equipment.py](../Tools/Art/render_equipment.py)를 실행한다. 예를 들어 저장소 루트에서 아래 명령을 사용한다. 마지막 인자로 쉼표로 구분한 모델 이름을 주면 해당 장비만 다시 렌더링한다.

```powershell
blender --background --factory-startup --python Tools/Art/render_equipment.py -- Saved/WorkshopModels Saved/WorkshopIcons
```

3. 투명 288×288 PNG를 `/Game/UI/Kitchen/T_Icon_*`에 다시 가져온다. 원래 연결과 정사각 비율을 유지한다. 세 페이지의 글자, 아이콘, 가격, 버튼 상태를 실해상도에서 확인한다.

## 화면과 소리

[제작소·결과 화면](../Tools/UI/farm-workshop.html), [보상·밀짚모자](../Tools/UI/farm-gifts.html), [감자 HUD](../Tools/UI/farm-hud.html), [체력바](../Tools/UI/farm-crop-health.html)를 브라우저에서 렌더링해 UMG와 연결했다. 보상과 모자의 원본은 [UI 이미지](../Tools/UI/Art)에 있다. [학교안심 둥근미소 라이선스](licenses/SchoolRoundedSmile-OFL.txt)도 참조한다.

[소리 제작과 원본 출처](farm-audio.md)에 녹음별 저작자, 라이선스, 편집 및 검증 절차를 모았다. `DA_FarmSounds`에는 배경음 5곡, 단계와 결과 알림 7개, 동작 효과음 60개, 교대로 재생할 소리 13개가 있다.

## 장판과 발사체

[음식 표면과 단면 생성기](../Tools/Art/farm_food.py)는 꿀, 수프, 으깬 감자의 불규칙한 가장자리와 높낮이, 표면 무늬를 OBJ와 PNG로 만든다. 꿀방울, 얼음 꽃봉오리, 고추, 선인장 가시, 해바라기씨, 번개 뿌리의 비행 방향은 로컬 +X다. 원본은 이 프로젝트에서 제작했으며 결과는 /Game/Effects/Flavour에 있다.

[상태 효과와 착탄 시트](../Tools/Art/farm-status.mjs)는 아래 PixelFX 리비전의 불꽃과 눈 결정 함수, 프레임 내보내기 도구를 사용한다. 인자는 PixelFX 루트와 작업용 출력 폴더다. 화염과 눈 결정, 꿀방울, 약화의 꽃은 캐릭터 없이 초당 30프레임으로 1.2초씩 순환한다. 지면 김, 북탑의 연사 지원 화살표, 음파, 튀는 음식, 바람과 방전은 한 번씩 재생한다. PNG와 JSON을 짝지어 시트의 프레임 크기와 개수를 확인한다. 추가로 lightning/ball-lightning, pickups/collect-burst, impacts/crit-hit을 각각 비행 중 번개, 풍차 보상, 강한 타격에 사용한다. 아래 기존 시트 목록은 제작 이력이며 현재 연결은 각 장비의 ImpactSheet, Flight와 DA_FarmCombatEffects를 기준으로 한다.

## PixelFX

[PixelFX](https://pixelfx.io/effects/)의 리비전 `5294518ce7c72e48b6100a744596e0acf57f2826`에서 시트를 생성했다. [Patch와 Hugo Duprez의 MIT 고지](../.agents/skills/pixelfx/LICENSE)를 보존한다. [제작 절차](../.agents/skills/pixelfx/SKILL.md)에 따라 단발 효과를 투명 PNG로 출력하고 프레임 정보를 데이터에 옮겼다. 게임에서는 초당 30프레임으로 재생한다. 파편과 함께 쓰는 다섯 장은 짧은 타격 시간에 맞춰 샘플 수를 조절했다. Peel과 Spud는 금빛, Yam은 보랏빛과 살구색을 사용하고 섬광의 방향과 난수 시드를 조절했다.

| 시트 | PixelFX 원본 | 한 프레임(px) | 프레임 | 원본 추출 fps |
|---|---|---|---:|---:|
| T_FX_Corn | [impacts/blunt-hit](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/blunt-hit.js) | 128×88 | 28 | 30 |
| T_FX_Acorn | [impacts/hit-spark](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/hit-spark.js) | 136×80 | 16 | 30 |
| T_FX_Berry | [impacts/parry](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/parry.js) | 200×112 | 31 | 30 |
| T_FX_Tea | [spawn/poof](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/spawn/poof.js) | 112×92 | 49 | 30 |
| T_FX_Pumpkin | [fire/fire-ring](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/fire/fire-ring.js) | 224×128 | 118 | 30 |
| T_FX_Bee | [impacts/crit-hit](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/crit-hit.js) | 216×136 | 28 | 30 |
| T_FX_Gale | [melee/spin-slash](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/melee/spin-slash.js) | 208×104 | 25 | 30 |
| T_FX_Sun | [explosions/plasma-explosion](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/explosions/plasma-explosion.js) | 224×200 | 52 | 30 |
| T_FX_Moon | [melee/heavy-cleave](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/melee/heavy-cleave.js) | 208×116 | 58 | 30 |
| T_FX_Lotus | [arcane/mana-burst](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/arcane/mana-burst.js) | 208×150 | 55 | 30 |
| T_FX_Cactus | [impacts/bullet-impact](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/bullet-impact.js) | 152×100 | 43 | 30 |
| T_FX_Honey | [pickups/collect-burst](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/pickups/collect-burst.js) | 112×108 | 42 | 30 |
| T_FX_Chime | [explosions/implosion](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/explosions/implosion.js) | 208×184 | 51 | 30 |
| T_FX_Pepper | [lightning/zap-hit](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/lightning/zap-hit.js) | 144×112 | 28 | 30 |
| T_FX_Drum | [impacts/shield-block](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/shield-block.js) | 148×104 | 34 | 30 |
| T_FX_Lantern | [holy/smite](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/holy/smite.js) | 224×176 | 85 | 30 |
| T_FX_Clover | [ui/coin-collect](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/ui/coin-collect.js) | 176×116 | 75 | 30 |
| T_FX_Gourd | [explosions/cartoon-pow](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/explosions/cartoon-pow.js) | 184×144 | 33 | 30 |
| T_FX_Chain | [lightning/zap-hit](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/lightning/zap-hit.js) | 144×112 | 14 | 14 |
| T_FX_Peel | [impacts/hit-spark](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/hit-spark.js) | 136×80 | 16 | 30 |
| T_FX_Spud | [impacts/crit-hit](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/crit-hit.js) | 216×136 | 21 | 22 |
| T_FX_Uproot | [explosions/dirt-explosion](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/explosions/dirt-explosion.js) | 260×240 | 30 | 8 |
| T_FX_Yam | [impacts/crit-hit](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/src/fx/impacts/crit-hit.js) | 216×136 | 26 | 28 |
