#pragma once

#include "CoreMinimal.h"

class UAudioComponent;
class UObject;
class USoundBase;

/** Owns temporary transition audio components without owning battle state or cue order. */
class FBattlePokemonTransitionAudioPlayback
{
public:
	void PlayTemporary(const UObject& WorldContextObject, USoundBase* Sound);
	void PlayTail(const UObject& WorldContextObject, USoundBase* Sound);
	void StopTemporary();
	void StopAll();

#if WITH_DEV_AUTOMATION_TESTS
	void TrackTemporaryForTesting(UAudioComponent& Component);
	void TrackTailForTesting(UAudioComponent& Component);
	[[nodiscard]] int32 GetTemporaryCountForTesting() const;
	[[nodiscard]] int32 GetTailCountForTesting() const;
#endif

private:
	static void StopComponents(TArray<TWeakObjectPtr<UAudioComponent>>& Components);
	static int32 CountValid(const TArray<TWeakObjectPtr<UAudioComponent>>& Components);

	TArray<TWeakObjectPtr<UAudioComponent>> TemporaryComponents;
	TArray<TWeakObjectPtr<UAudioComponent>> TailComponents;
};
