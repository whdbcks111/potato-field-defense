# 감자밭을 지켜라!

UE 5.8로 만든 농장 디펜스 게임입니다. [UnrealFinalProject.uproject](UnrealFinalProject.uproject)를 열고 **Play → 게임 시작**을 누르세요. 흰 테두리가 천천히 깜빡이는 감자에 다가가 **우클릭을 2초** 누르세요. 감자 3개로 토끼의 제작소에서 새총을 만들 수 있습니다. **좌클릭**을 누르고 있으면 마우스 쪽으로 계속 쏩니다.

48포기 중 한 포기 이상을 지키며 30웨이브의 왕고구마와 그 뒤의 덩굴 대왕을 쓰러뜨리세요. 클리어 뒤에는 같은 장비와 남은 밭으로 무한 도전을 이어갈 수 있습니다.

- [첫 플레이와 조작, 소리 설정, 기록](docs/harvest-run.md)
- [개발 지침](AGENTS.md)
- [감자밭을 지켜라 기획 초안](docs/potato-field-defense.md)
- [감자밭 플레이 공간과 캐릭터](docs/farm-play-space.md)
- [30웨이브와 일반 몬스터 10종, 보스 4종](docs/farm-defense.md)
- [포탑 12종과 농사 지원 범위, 배치와 강화, 울타리 보강](docs/farm-turrets.md)
- [감자 무기 12종과 부착 API](docs/farm-equipment.md)
- [제작 재료와 보상 20종](docs/farm-rewards.md)
- [실제 플레이 검증과 밸런스 결과](docs/farm-testing.md)
- [추가 모델과 화면·음향 제작 기록](docs/farm-content.md)
- [개발과 검증](docs/development.md)
- [프로젝트 스킬](.agents/skills)

Unity 프로젝트에서 한국어 작성, 도메인별 API와 상태 소유권, 에셋 검증, Git 규칙을 가져왔습니다. UI와 보스 공격 예고는 각각 UMG와 Unreal 월드·복제 기준을 사용하고, Meshy의 Unreal 가져오기 절차는 별도 스킬로 제공합니다. 한국어 작성 스킬은 원본을 사용합니다. 공용 ComfyUI와 Meshy API 설정은 기존 환경에서 재사용하고, Unity 과목 주간보고서와 그 노션 기록 대상은 기존 프로젝트에서 관리합니다.
