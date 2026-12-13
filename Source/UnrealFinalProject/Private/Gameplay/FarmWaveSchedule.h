#pragma once

#include "CoreMinimal.h"

namespace FarmWaveSchedule
{
	// 무한 도전은 전투 길이와 동시 출현 부담에 상한을 두고 체력 성장을 이어 간다.
	inline float Duration(int32 Wave, float BaseSeconds, float GrowthSeconds)
	{
		return BaseSeconds + GrowthSeconds * FMath::Clamp(Wave - 1, 0, 29);
	}

	inline float HealthScale(int32 Wave, float Growth, bool bBoss)
	{
		return (bBoss ? 8.4f : 1.1f) * (1.f + Growth * FMath::Max(0, Wave - 1));
	}

	// 보스의 행군 속도는 웨이브 가속과 분리한다.
	inline float SpeedScale(int32 Wave, bool bBoss)
	{
		return bBoss ? .72f : 1.12f + FMath::Min(.50f, .022f * FMath::Max(0, Wave - 1));
	}

	inline int32 RegularCount(int32 Wave, int32 BaseCount)
	{
		const int32 Rank = FMath::Clamp(Wave - 1, 0, 39);
		return BaseCount + 2 * Rank + Rank * Rank / 10;
	}

	// 한 줄은 각 입구에 한 마리씩 배치한다. 다음 줄은 앞선 적이 문에서 벗어난 뒤 출발한다.
	inline void Build(TArray<float>& Times, int32 Total, float Seconds, float GroupInterval, int32 Entrances)
	{
		Times.Reset(Total);
		const int32 Columns = FMath::Max(1, Entrances);
		// 초반에도 세 문이 동시에 열리고 한 무리의 뒷줄이 앞줄을 따라온다.
		const int32 Groups = FMath::Clamp(FMath::CeilToInt(Seconds / GroupInterval), 1, FMath::Max(1, Total / (2 * Columns - 1)));
		const float Period = Seconds / Groups;
		for (int32 Group = 0; Group < Groups; ++Group)
		{
			const int32 End = (Group + 1) * Total / Groups;
			const int32 Count = End - Times.Num();
			const int32 Rows = FMath::DivideAndRoundUp(Count, Columns);
			const float RowDelay = FMath::Min(.85f, Period / Rows);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Times.Add(Group * Period + (Index / Columns) * RowDelay);
			}
		}
	}
}
