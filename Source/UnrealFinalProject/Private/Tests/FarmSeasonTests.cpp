#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/FarmMonster.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Gameplay/FarmPerks.h"
#include "Gameplay/FarmRaidDirector.h"
#include "Gameplay/FarmWaveSchedule.h"
#include "Inventory/FarmWeaponInventoryComponent.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmGearLevels.h"
#include "Item/FarmTurretDefinition.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmRoadTest, "Farm.Placement.RoadClearance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFarmRoadTest::RunTest(const FString& Parameters)
{
	FFarmApproach Route;
	const FVector Spawn(-500, 0, 79);
	const auto Blocked = [&](double X, double Y)
	{
		return Route.OverlapsRoad(Spawn, FVector(X, Y, 4), 65.f);
	};
	TestFalse(TEXT("빈 경로"), Blocked(0, 0));
	Route.Waypoints = { FVector::ZeroVector, FVector(0, 900, 0), FVector(1600, 900, 0),
		FVector(1600, 0, 0), FVector(1900, 0, 0) };
	TestTrue(TEXT("문 입구"), Blocked(-650, 0));
	TestTrue(TEXT("굽은 길의 모퉁이"), Blocked(1750, 1050));
	TestTrue(TEXT("받침이 길에 닿는 위치"), Blocked(800, 1160));
	TestFalse(TEXT("길 밖 잔디"), Blocked(800, 1161));
	TestTrue(TEXT("지름길"), Blocked(800, 190));
	TestFalse(TEXT("지름길 옆 빈터"), Blocked(800, 200));
	Route.bRepaired = true;
	TestTrue(TEXT("보강한 지름길"), Blocked(800, 0));
	Route.RoadHalfWidth = 245.f;
	TestTrue(TEXT("폭이 넓은 북문"), Blocked(800, 1200));
	TestFalse(TEXT("경로 종점 너머"), Blocked(2250, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmCraftTest, "Farm.Crafting.MaterialsAndOwnership",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFarmCraftTest::RunTest(const FString& Parameters)
{
	auto* Wallet = NewObject<UPotatoWalletComponent>();
	auto* Inventory = NewObject<UFarmWeaponInventoryComponent>();
	auto* Recipe = NewObject<UFarmWeaponDefinition>();
	Recipe->PotatoPrice = 6;
	Recipe->Ingredient = EFarmIngredient::Sprout;
	Recipe->IngredientCount = 2;
	Wallet->StoreHarvest(6, FVector::ZeroVector);
	Wallet->Collect(EFarmIngredient::Crystal, FVector::ZeroVector);
	Wallet->Collect(EFarmIngredient::Sprout, FVector::ZeroVector);
	TestFalse(TEXT("새순 부족"), Inventory->PurchaseOrEquip(*Recipe, *Wallet));
	TestEqual(TEXT("실패해도 감자 보존"), Wallet->GetPotatoCount(), 6);
	TestEqual(TEXT("실패해도 새순 보존"), Wallet->Count(EFarmIngredient::Sprout), 1);
	Wallet->Collect(EFarmIngredient::Sprout, FVector::ZeroVector);
	TestTrue(TEXT("정확한 수량으로 제작"), Inventory->PurchaseOrEquip(*Recipe, *Wallet));
	TestEqual(TEXT("감자 차감"), Wallet->GetPotatoCount(), 0);
	TestEqual(TEXT("새순 차감"), Wallet->Count(EFarmIngredient::Sprout), 0);
	TestEqual(TEXT("다른 재료 보존"), Wallet->Count(EFarmIngredient::Crystal), 1);
	auto* Other = NewObject<UFarmWeaponDefinition>();
	Other->PotatoPrice = 3;
	Wallet->StoreHarvest(4, FVector::ZeroVector);
	TestTrue(TEXT("두 번째 무기"), Inventory->PurchaseOrEquip(*Other, *Wallet));
	TestTrue(TEXT("이미 만든 무기 재장착"), Inventory->PurchaseOrEquip(*Recipe, *Wallet));
	TestEqual(TEXT("교체 비용 없음"), Wallet->GetPotatoCount(), 1);
	TestTrue(TEXT("강화 전용 복제본"), Inventory->EquippedStats() && Inventory->EquippedStats() != Recipe);
	TestFalse(TEXT("음수 소비 거부"), Wallet->TrySpend(-1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmUpgradeTest, "Farm.Crafting.UpgradeIsolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFarmUpgradeTest::RunTest(const FString& Parameters)
{
	for (UFarmWeaponDefinition* Base : TArray<UFarmWeaponDefinition*>{
		NewObject<UFarmWeaponDefinition>(), NewObject<UFarmTurretDefinition>()})
	{
		auto* Items = NewObject<UPotatoWalletComponent>();
		auto* Copy = DuplicateObject<UFarmWeaponDefinition>(Base, GetTransientPackage());
		FFarmGearLevels Levels;
		int32 ExpectedLevel = 0;
		TestEqual(TEXT("설치 직후 강화 0회"), Levels.GetTotalLevel(), ExpectedLevel);
		TestFalse(TEXT("감자 부족"), Levels.Buy(EFarmUpgrade::Power, *Base, *Copy, *Items));
		TestEqual(TEXT("감자 부족 시 단계 유지"), Levels.GetTotalLevel(), ExpectedLevel);
		Items->StoreHarvest(200, FVector::ZeroVector);
		TestFalse(TEXT("원본 변경 차단"), Levels.Buy(EFarmUpgrade::Power, *Base, *Base, *Items));
		TestFalse(TEXT("잘못된 종류 거부"), Levels.Buy(EFarmUpgrade::Count, *Base, *Copy, *Items));
		for (auto Stat : { EFarmUpgrade::Power, EFarmUpgrade::Speed, EFarmUpgrade::Range })
		{
			for (int32 Level = 0; Level < 3; ++Level)
			{
				const auto Cost = Levels.Quote(Stat, *Base, *Copy, false);
				const int32 Before = Items->GetPotatoCount();
				if (Level > 0)
				{
					const auto Kind = Level == 1 ? EFarmIngredient::Sprout : EFarmIngredient::Crystal;
					const int32 Required = Level == 1 ? 3 : 2;
					TestEqual(TEXT("강화 재료 종류"), Cost.Ingredient, Kind);
					TestEqual(TEXT("강화 재료 수"), Cost.Required, Required);
					for (int32 Index = 0; Index < Required - 1; ++Index)
					{
						Items->Collect(Kind, FVector::ZeroVector);
					}
					TestFalse(TEXT("강화 재료 한 개 부족"), Levels.Buy(Stat, *Base, *Copy, *Items));
					TestEqual(TEXT("강화 실패 시 잔액 유지"), Items->GetPotatoCount(), Before);
					Items->Collect(Kind, FVector::ZeroVector);
				}
				TestEqual(TEXT("구매 전 단계 유지"), Levels.GetTotalLevel(), ExpectedLevel);
				TestTrue(TEXT("단계 강화"), Levels.Buy(Stat, *Base, *Copy, *Items, true));
				++ExpectedLevel;
				TestEqual(TEXT("강화마다 한 단계 상승"), Levels.GetTotalLevel(), ExpectedLevel);
				TestEqual(TEXT("재료 차감"), Items->Count(Cost.Ingredient), 0);
				TestEqual(TEXT("알뜰살뜰 할인"), Before - Items->GetPotatoCount(), Cost.Cost - 1);
				TestEqual(TEXT("예고한 수치 적용"), Levels.Quote(Stat, *Base, *Copy, false).Current, Cost.Next);
			}
			const int32 Before = Items->GetPotatoCount();
			TestFalse(TEXT("강화 상한"), Levels.Buy(Stat, *Base, *Copy, *Items));
			TestEqual(TEXT("상한 초과 시 잔액 보존"), Items->GetPotatoCount(), Before);
		}
		TestEqual(TEXT("세 능력치 최대 강화 후 9회 유지"), Levels.GetTotalLevel(), 9);
		TestTrue(TEXT("동일 종류의 다른 장비와 원본 보존"), Copy->Damage > Base->Damage &&
			Copy->AttackInterval < Base->AttackInterval && Copy->ProjectileRange > Base->ProjectileRange);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmWaveScheduleTest, "Farm.Season.WaveSchedule",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFarmWaveScheduleTest::RunTest(const FString& Parameters)
{
	TArray<float> Times;
	float PreviousRate = 0.f;
	for (int32 Wave = 1; Wave <= 40; ++Wave)
	{
		const float Duration = FarmWaveSchedule::Duration(Wave, 45.f, 2.f);
		const int32 Regular = FarmWaveSchedule::RegularCount(Wave, 15);
		const int32 Total = Regular + (Wave % 10 == 0 ? 1 : 0);
		TestTrue(TEXT("웨이브별 초당 일반 적 증가"), Regular / Duration > PreviousRate);
		PreviousRate = Regular / Duration;
		FarmWaveSchedule::Build(Times, Total, Duration, 8.f, 3);
		TestEqual(TEXT("보스 포함 편성 수"), Times.Num(), Total);
		TestEqual(TEXT("즉시 시작"), Times[0], 0.f);
		TestTrue(TEXT("세 입구에서 동시 출발"), Times[2] == 0.f && Times[3] > 0.f && Times[4] < 1.f);
		TestTrue(TEXT("마지막 무리도 제한 시간 안에 등장"), Times.Last() >= Duration - 16.f && Times.Last() < Duration);
		for (int32 Index = 1; Index < Times.Num(); ++Index)
		{
			if (Times[Index] < Times[Index - 1] || (Index >= 3 && Times[Index] <= Times[Index - 3]))
			{
				AddError(FString::Printf(TEXT("%d웨이브 소환 순서 또는 입구 중복"), Wave));
				return false;
			}
		}
	}
	TestEqual(TEXT("30웨이브 전투 시간"), FarmWaveSchedule::Duration(30, 45.f, 2.f), 103.f);
	TestEqual(TEXT("30웨이브 일반 적"), FarmWaveSchedule::RegularCount(30, 15), 157);
	TestEqual(TEXT("무한 도전 일반 적 상한"), FarmWaveSchedule::RegularCount(1000, 15), 245);
	TestTrue(TEXT("일반 몬스터보다 높은 보스 체력 배율"),
		FarmWaveSchedule::HealthScale(10, .09f, true) > 7.f * FarmWaveSchedule::HealthScale(10, .09f, false));
	for (const int32 Number : {10, 20, 30, 40})
	{
		TestEqual(TEXT("보스 행군 속도 유지"), FarmWaveSchedule::SpeedScale(Number, true), .72f);
		TestTrue(TEXT("일반 적 가속과 분리"), FarmWaveSchedule::SpeedScale(Number, true) < .6f * FarmWaveSchedule::SpeedScale(Number, false));
	}
	FarmWaveSchedule::Build(Times, 8, 1.f, 4.f, 1);
	TestTrue(TEXT("입구 하나에 짧은 웨이브"), Times.Num() == 8 && Times.Last() < 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSeasonTest, "Farm.Season.RosterAndPerks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFarmSeasonTest::RunTest(const FString& Parameters)
{
	const auto* Season = LoadObject<UFarmSeason>(nullptr, TEXT("/Game/Gameplay/Farm/DA_FarmSeason.DA_FarmSeason"));
	if (!TestNotNull(TEXT("웨이브 설정"), Season))
	{
		return false;
	}
	TSet<UClass*> Monsters;
	TSet<UClass*> Bosses;
	TestEqual(TEXT("기본 웨이브"), Season->Waves.Num(), 30);
	for (int32 Index = 0; Index < Season->Waves.Num(); ++Index)
	{
		const FFarmWave& Wave = Season->Waves[Index];
		TestFalse(TEXT("소환 목록"), Wave.Order.IsEmpty());
		for (const auto& Entry : Wave.Order)
		{
			TestNotNull(TEXT("일반 몬스터"), Entry.Get());
			Monsters.Add(Entry.Get());
		}
		TestEqual(TEXT("10웨이브마다 보스"), Wave.Boss.Get() != nullptr, (Index + 1) % 10 == 0);
		if (Wave.Boss)
		{
			Bosses.Add(Wave.Boss.Get());
		}
	}
	TestNotNull(TEXT("왕고구마 다음 최종 보스"), Season->FinalBoss.Get());
	Bosses.Add(Season->FinalBoss.Get());
	TestEqual(TEXT("일반 몬스터 종류"), Monsters.Num(), 10);
	TestEqual(TEXT("보스 종류"), Bosses.Num(), 4);
	TestEqual(TEXT("보상 종류"), Season->Gifts.Num(), 20);
	UWorld* TestWorld = NewObject<UWorld>();
	auto* Perks = NewObject<UFarmPerks>(TestWorld);
	for (int32 Index = 0; Index < Season->Gifts.Num(); ++Index)
	{
		if (!TestTrue(TEXT("보상 뽑기"), Perks->Offer(*Season)))
		{
			return false;
		}
		TestEqual(TEXT("남은 보상 안에서 세 가지"), Perks->GetChoices().Num(), FMath::Min(3, Season->Gifts.Num() - Index));
		TestFalse(TEXT("목록 밖 선택 거부"), Perks->Pick(*Season, INDEX_NONE));
		TestTrue(TEXT("보상 한 개 적용"), Perks->Pick(*Season, 0));
		TestFalse(TEXT("같은 창의 중복 선택 거부"), Perks->Pick(*Season, 0));
	}
	TestEqual(TEXT("중복 없이 모두 획득"), Perks->GetOwned().Num(), 20);
	TestFalse(TEXT("소진 후 선택창 생략"), Perks->Offer(*Season));
	TestTrue(TEXT("세 번째 무기 공격"), Perks->IsEcho(false, 3) && !Perks->IsEcho(false, 2));
	TestTrue(TEXT("네 번째 포탑 공격"), Perks->IsEcho(true, 4) && !Perks->IsEcho(true, 3));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmCultivationTest, "Farm.Cultivation.CoverageAndStacking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFarmCultivationTest::RunTest(const FString& Parameters)
{
	const auto* Mill = LoadObject<UFarmTurretDefinition>(nullptr, TEXT("/Game/Item/Turrets/DA_Clover.DA_Clover"));
	const auto* Drum = LoadObject<UFarmTurretDefinition>(nullptr, TEXT("/Game/Item/Turrets/DA_Drum.DA_Drum"));
	if (!TestNotNull(TEXT("네잎 풍차탑"), Mill) || !TestNotNull(TEXT("풍년 북탑"), Drum))
	{
		return false;
	}
	TestTrue(TEXT("배치 표식"), Mill->CultivationIcon && Drum->CultivationIcon && Mill->CultivationIcon != Drum->CultivationIcon);
	TestTrue(TEXT("지면 사거리 경계 포함"), Drum->Covers(FVector::ZeroVector, FVector(0, Drum->ProjectileRange, 100)));
	TestFalse(TEXT("경계 밖 제외"), Drum->Covers(FVector::ZeroVector, FVector(Drum->ProjectileRange + .5, 0, 0)));

	FFarmCultivation Bonus;
	TestFalse(TEXT("기본 수확"), Bonus.IsActive());
	Bonus.Include(Mill->Cultivation);
	TestTrue(TEXT("두 효과 동시 적용 가능"), Drum->Cultivation.Improves(Bonus));
	TestFalse(TEXT("중복 미리보기 방지"), Mill->Cultivation.Improves(Bonus));
	Bonus.Include(Drum->Cultivation);
	Bonus.Include(Drum->Cultivation);
	Bonus.Include(Mill->Cultivation);
	TestEqual(TEXT("판정 빈도 1.5배"), Bonus.GrowthRate, 1.5f);
	TestEqual(TEXT("수확 시간 1.4초"), 2.f * Bonus.HarvestTimeScale, 1.4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSupportUpgradeTest, "Farm.Cultivation.SupportUpgrades",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFarmSupportUpgradeTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* Path : { TEXT("/Game/Item/Turrets/DA_Drum.DA_Drum"), TEXT("/Game/Item/Turrets/DA_Clover.DA_Clover") })
	{
		const auto* Base = LoadObject<UFarmTurretDefinition>(nullptr, Path);
		if (!TestNotNull(TEXT("지원 포탑"), Base))
		{
			return false;
		}
		auto* Copy = DuplicateObject<UFarmTurretDefinition>(Base, GetTransientPackage());
		auto* Wallet = NewObject<UPotatoWalletComponent>();
		Wallet->StoreHarvest(63, FVector::ZeroVector);
		FFarmGearLevels Levels;
		const auto Choices = FFarmGearLevels::Choices(*Base);
		TestEqual(TEXT("지원 강화 항목 수"), Choices.Num(), 3);
		TestFalse(TEXT("공격력 강화 차단"), Levels.Buy(EFarmUpgrade::Power, *Base, *Copy, *Wallet));
		TestFalse(TEXT("공격 간격 강화 차단"), Levels.Buy(EFarmUpgrade::Speed, *Base, *Copy, *Wallet));
		for (const auto Stat : Choices)
		{
			for (int32 Step = 0; Step < 3; ++Step)
			{
				const auto Quote = Levels.Quote(Stat, *Base, *Copy, false);
				for (int32 Index = 0; Index < Quote.Required; ++Index)
				{
					Wallet->Collect(Quote.Ingredient, FVector::ZeroVector);
				}
				TestTrue(TEXT("지원 강화 성공"), Levels.Buy(Stat, *Base, *Copy, *Wallet));
				TestEqual(TEXT("예고값과 적용값 일치"), Levels.Quote(Stat, *Base, *Copy, false).Current, Quote.Next);
			}
			TestFalse(TEXT("최대 단계 제한"), Levels.Buy(Stat, *Base, *Copy, *Wallet));
		}
		TestEqual(TEXT("9회 강화"), Levels.GetTotalLevel(), 9);
		TestEqual(TEXT("비용 합계"), Wallet->GetPotatoCount(), 0);
		TestEqual(TEXT("지원 반경 3m 증가"), Copy->ProjectileRange, Base->ProjectileRange + 300.f);
		TestEqual(TEXT("기본 공격력 유지"), Copy->Damage, Base->Damage);
		TestEqual(TEXT("기본 발사 간격 유지"), Copy->AttackInterval, Base->AttackInterval);
		if (Base->Technique == EFarmTechnique::Rally)
		{
			TestEqual(TEXT("수확 시간 0.8초"), Copy->Cultivation.HarvestTimeScale * 2.f, .8f);
			TestEqual(TEXT("주변 포탑 공격 간격 38% 감소"), Copy->RallyReductionPercent, 38);
		}
		else
		{
			TestEqual(TEXT("성장 빈도 2.25배"), Copy->Cultivation.GrowthRate, 2.25f);
			TestEqual(TEXT("웨이브 첫 발 보상 5개"), Copy->IncomePotatoes, 5);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmEffectsTest, "Farm.Crafting.EffectAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFarmEffectsTest::RunTest(const FString& Parameters)
{
	const auto* FX = LoadObject<UFarmCombatEffects>(nullptr, TEXT("/Game/Rendering/Effects/DA_FarmCombatEffects.DA_FarmCombatEffects"));
	if (!TestNotNull(TEXT("전투 효과 목록"), FX))
	{
		return false;
	}
	auto CheckSheet = [this](const FFarmBurstSprite& Sprite)
	{
		if (!TestNotNull(TEXT("상태 효과 시트"), Sprite.Sheet.Get()))
		{
			return;
		}
		const FIntPoint Frame = Sprite.FrameSize;
		const FIntPoint Sheet = Sprite.Sheet->GetImportedSize();
		TestTrue(Sprite.Sheet->GetName(), Frame.X > 0 && Frame.Y > 0 && Sprite.FrameCount > 1 &&
			Sheet.X / Frame.X * (Sheet.Y / Frame.Y) >= Sprite.FrameCount);
	};
	for (const auto* Sprite : {&FX->Flames, &FX->IceShards, &FX->StickyDrops, &FX->Blossom, &FX->Rally,
		&FX->Income, &FX->Shock, &FX->Sizzle, &FX->Critical, &FX->Chain})
	{
		CheckSheet(*Sprite);
	}
	const auto* Honey = LoadObject<UFarmTurretDefinition>(nullptr, TEXT("/Game/Item/Turrets/DA_Honey.DA_Honey"));
	const auto* Frost = LoadObject<UFarmTurretDefinition>(nullptr, TEXT("/Game/Item/Turrets/DA_Frost.DA_Frost"));
	const auto* Fire = LoadObject<UFarmTurretDefinition>(nullptr, TEXT("/Game/Item/Turrets/DA_Pepper.DA_Pepper"));
	const auto* Mash = LoadObject<UFarmWeaponDefinition>(nullptr, TEXT("/Game/Item/Weapons/DA_Tea.DA_Tea"));
	if (!Honey || !Frost || !Fire || !Mash)
	{
		AddError(TEXT("벌집, 서리꽃, 불고추 또는 매시드 포테이토 건 제작법 누락"));
		return false;
	}
	TestTrue(TEXT("벌집탑의 꿀 장판"), Honey->Technique == EFarmTechnique::Honey && Honey->GroundSeconds == 3.f &&
		Honey->GroundEffect && Honey->GroundEffect != Mash->GroundEffect && Honey->SplashRadius > 0.f);
	TestTrue(TEXT("발사체 구별"), Honey->ProjectileMesh != Mash->ProjectileMesh && Frost->ProjectileMesh != Fire->ProjectileMesh);
	TestTrue(TEXT("화상과 서리 구별"), Fire->Technique == EFarmTechnique::Burn && Frost->SlowDuration == 2.f);
	for (const auto* Recipe : {Honey, Frost, Fire})
	{
		TestTrue(TEXT("상태 효과 연결"), Recipe->CombatEffects == FX);
		CheckSheet(Recipe->Flight);
	}
	return true;
}

#endif
