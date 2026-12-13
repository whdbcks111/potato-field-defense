#pragma once

#include "CoreMinimal.h"

namespace FarmWaveSchedule
{
	// 무한 도전은 전투 길이와 동시 출현 부담에 상한을 두고 체력 성장을 이어 간다.
	inline float Duration(int32 Wave, float BaseSeconds, float GrowthSeconds)
	{
		return BaseSeconds + GrowthSeconds * FMath::Clamp(Wave - 1, 0, 29);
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
		const int32 Groups = FMath::Clamp(FMath::CeilToInt(Seconds / GroupInterval), 1, Total);
		const float Period = Seconds / Groups;
		for (int32 Group = 0; Group < Groups; ++Group)
		{
			const int32 End = (Group + 1) * Total / Groups;
			const int32 Count = End - Times.Num();
			const int32 Rows = FMath::DivideAndRoundUp(Count, Entrances);
			const float RowDelay = FMath::Min(.6f, Period / Rows);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Times.Add(Group * Period + (Index / Entrances) * RowDelay);
			}
		}
	}
}
