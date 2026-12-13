# 감자밭 효과음과 녹음 출처

## 게임에서 들리는 소리

`DA_FarmSounds`의 `Clips`에는 음악 5곡과 단계·결과 알림 7개, 동작 효과음 60개가 있다. `Variations`에는 자주 반복되는 일곱 동작에 사용할 녹음 13개를 더 연결했다. [사운드 매니저](../Source/UnrealFinalProject/Private/Audio/FarmSoundManager.cpp)는 월드별로 기본 소리와 교대 녹음을 순서대로 재생한다. 재생이 생략된 경우에는 순서를 넘기지 않는다.

| 동작 | 재생 순서와 타이밍 |
|---|---|
| 이동 | 발소리 네 가지를 번갈아 재생한다. |
| 호미질 | `AM_Farmer_Dig`의 동작에 따라 수확 진행률 3.5%에서 잎을 헤치고 36%, 65.5%에서 흙을 찍는다. 두 타점은 기본 수확에서 0.72초와 1.31초, 풍년 북탑 범위에서 약 0.50초와 0.92초다. 흙소리는 네 가지다. |
| 수확 | 실제로 수확에 성공할 때만 감자가 빠지는 두 가지 소리 중 하나가 난다. 감자가 HUD에 도착할 때는 짧은 음을 순서대로 높인다. |
| 전투 | 새총 발사 세 가지, 몬스터 피격 세 가지, 처치 두 가지, 작물 피격 두 가지를 번갈아 재생한다. 포기 파괴는 줄기가 꺾이고 흙이 흩어지는 소리로 구별한다. |
| 제작 | 책장을 넘기는 소리, 동전이 부딪치는 소리와 목재를 내려놓는 소리로 창 열기, 제작, 포탑 설치를 구별한다. |

## 원본과 라이선스

아래 여섯 배포처의 라이선스 표시는 모두 [CC0](https://creativecommons.org/publicdomain/zero/1.0/)다. 내려받은 파일 중 실제 사용한 OGG 56개를 [Samples](../Tools/Audio/Samples)에 보관한다. 표에서는 확장자를 생략했다. 편집본은 앞 무음을 자르고, 재생 속도와 주파수 대역을 조정한 뒤 소리의 시작 시간을 달리해 겹쳤다. 타악기와 짧은 음은 직접 합성했다.

| 저작자와 원본 | 사용한 파일 |
|---|---|
| themightyglider · [Shovel Sound](https://opengameart.org/content/shovel-sound) · [원 녹음 RavenWolfProds](https://freesound.org/people/RavenWolfProds/sounds/503672/) | shovel_0을 shovel로 저장 |
| TinyWorlds · [Different steps](https://opengameart.org/content/different-steps-on-wood-stone-leaves-gravel-and-mud) | gravel, leaves01, leaves02, mud02 |
| wubitog · [3 Pop Sounds](https://opengameart.org/content/3-pop-sounds) | pop1, pop2, pop3 |
| Kenney.nl · [50 RPG sound effects](https://opengameart.org/content/50-rpg-sound-effects) | beltHandle1, bookClose, bookFlip1, bookFlip3, bookOpen, chop, cloth2, cloth3, footstep00, footstep01, footstep03, footstep05, handleCoins, handleCoins2, metalPot1~3 |
| Kenney.nl · [Interface Sounds](https://opengameart.org/content/interface-sounds) | click_002, click_003, glass_002, glass_003, glass_005, pluck_002 |
| rubberduck · [80 CC0 RPG SFX](https://opengameart.org/content/80-cc0-rpg-sfx) | creature_misc_06, creature_monster_01·03·04, creature_roar_01·02, creature_slime_01~04, item_wood_02·03, metal_01·03, spell_fire_01·02·05, stones_01~04, wood_01·03·04·05 |

## 편집과 가져오기

1. 일반 Python 환경에서 NumPy, SciPy, SoundFile을 사용해 `python Tools/Audio/farm_foley.py`를 실행한다. `Saved/Audio/Foley`에 32kHz 16비트 모노 WAV와 `effects.json`이 생긴다.
2. [가져오기 스크립트](../Tools/Audio/import_farm_foley.py)를 Unreal Python에서 실행한다. 목록에 있는 효과음을 기존 SoundWave 경로에 저장하고 교대 음원을 사운드 뱅크에 연결한다. 같은 경로의 효과음을 덮어쓰므로 미리 편집 중인 파일을 확인한다.
3. [전체 목록 검사](../Tools/Tests/inspect_farm.py)로 사운드 참조와 재생 길이, 교대 음원의 중복과 루프 설정을 확인한다. 실제 PIE에서 음악을 켜고 이동, 수확, 도중 취소, 제작, 연속 공격을 들어 본다.
4. 음악과 단계·결과 알림은 [별도 악보](../Tools/Audio/farm_score.py)로 관리한다. 효과음만 바꿀 때는 이 파일을 실행할 필요가 없다.
