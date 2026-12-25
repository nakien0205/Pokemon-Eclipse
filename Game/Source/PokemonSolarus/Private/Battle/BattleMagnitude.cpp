#include "BattleMagnitude.h"

FDefinitionId BattleMagnitude::GetRollPurpose()
{
	static const FDefinitionId Purpose = []
	{
		FDefinitionId Value;
		const bool bCreated = FDefinitionId::TryCreate(FName(TEXT("Rule.MovePower.Magnitude")), Value);
		check(bCreated);
		return Value;
	}();
	return Purpose;
}

int32 BattleMagnitude::GetPower(const uint32 Roll)
{
	// Chances of Magnitude 4 to 10: 5, 10, 20, 30, 20, 10, and 5 percent.
	return Roll < 5 ? 10
		: Roll < 15 ? 30
		: Roll < 35 ? 50
		: Roll < 65 ? 70
		: Roll < 85 ? 90
		: Roll < 95 ? 110
		: Roll <= MaximumRoll ? 150
		: 0;
}
