#include "UI/BattlePokemonTransitionSettings.h"

namespace BattlePokemonTransitionSettingsPrivate
{
	bool IsPositiveFinite(const float Value)
	{
		return FMath::IsFinite(Value) && Value > 0.0f;
	}
}

bool FBattlePokemonTransitionTimingPolicy::IsValid(FString& OutError) const
{
	OutError.Reset();
	if (!BattlePokemonTransitionSettingsPrivate::IsPositiveFinite(
			MessageReadableFallbackSeconds)
		|| !BattlePokemonTransitionSettingsPrivate::IsPositiveFinite(
			NormalCheckpointHoldSeconds)
		|| !BattlePokemonTransitionSettingsPrivate::IsPositiveFinite(
			NormalPhaseTimeoutSeconds)
		|| !BattlePokemonTransitionSettingsPrivate::IsPositiveFinite(
			AnimationsOffReadableHoldSeconds)
		|| !BattlePokemonTransitionSettingsPrivate::IsPositiveFinite(
			AnimationsOffCheckpointHoldSeconds))
	{
		OutError = TEXT("Every Battle Transition timing must be finite and greater than zero.");
		return false;
	}
	const float RequiredTimeout = FMath::Max(
		MessageReadableFallbackSeconds + NormalCheckpointHoldSeconds,
		AnimationsOffReadableHoldSeconds + AnimationsOffCheckpointHoldSeconds);
	if (NormalPhaseTimeoutSeconds < RequiredTimeout)
	{
		OutError = TEXT("Normal Phase Timeout must cover the configured readable and checkpoint holds.");
		return false;
	}
	return true;
}

FName UBattlePokemonTransitionSettings::GetContainerName() const
{
	return FName(TEXT("Project"));
}

FName UBattlePokemonTransitionSettings::GetCategoryName() const
{
	return FName(TEXT("Pokemon Solarus"));
}

FName UBattlePokemonTransitionSettings::GetSectionName() const
{
	return FName(TEXT("Battle Transition"));
}

bool UBattlePokemonTransitionSettings::TryGetValidatedTimingPolicy(
	FBattlePokemonTransitionTimingPolicy& OutPolicy,
	FString& OutError) const
{
	OutPolicy = Timing;
	return OutPolicy.IsValid(OutError);
}
