#include "UI/BattlePokemonTransitionAudioPlayback.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace BattlePokemonTransitionAudioPlaybackPrivate
{
	UAudioComponent* SpawnSound(const UObject& WorldContextObject, USoundBase* Sound)
	{
		return IsValid(Sound)
			? UGameplayStatics::SpawnSound2D(
				&WorldContextObject,
				Sound,
				1.0f,
				1.0f,
				0.0f,
				nullptr,
				false,
				true)
			: nullptr;
	}
}

void FBattlePokemonTransitionAudioPlayback::PlayTemporary(
	const UObject& WorldContextObject,
	USoundBase* Sound)
{
	if (UAudioComponent* Component =
		BattlePokemonTransitionAudioPlaybackPrivate::SpawnSound(WorldContextObject, Sound))
	{
		TemporaryComponents.Add(Component);
	}
}

void FBattlePokemonTransitionAudioPlayback::PlayTail(
	const UObject& WorldContextObject,
	USoundBase* Sound)
{
	if (UAudioComponent* Component =
		BattlePokemonTransitionAudioPlaybackPrivate::SpawnSound(WorldContextObject, Sound))
	{
		TailComponents.Add(Component);
	}
}

void FBattlePokemonTransitionAudioPlayback::StopTemporary()
{
	StopComponents(TemporaryComponents);
}

void FBattlePokemonTransitionAudioPlayback::StopAll()
{
	StopComponents(TemporaryComponents);
	StopComponents(TailComponents);
}

void FBattlePokemonTransitionAudioPlayback::StopComponents(
	TArray<TWeakObjectPtr<UAudioComponent>>& Components)
{
	for (const TWeakObjectPtr<UAudioComponent>& Component : Components)
	{
		if (UAudioComponent* Audio = Component.Get())
		{
			Audio->Stop();
		}
	}
	Components.Reset();
}

int32 FBattlePokemonTransitionAudioPlayback::CountValid(
	const TArray<TWeakObjectPtr<UAudioComponent>>& Components)
{
	int32 Result = 0;
	for (const TWeakObjectPtr<UAudioComponent>& Component : Components)
	{
		Result += Component.IsValid() ? 1 : 0;
	}
	return Result;
}

#if WITH_DEV_AUTOMATION_TESTS
void FBattlePokemonTransitionAudioPlayback::TrackTemporaryForTesting(
	UAudioComponent& Component)
{
	TemporaryComponents.Add(&Component);
}

void FBattlePokemonTransitionAudioPlayback::TrackTailForTesting(
	UAudioComponent& Component)
{
	TailComponents.Add(&Component);
}

int32 FBattlePokemonTransitionAudioPlayback::GetTemporaryCountForTesting() const
{
	return CountValid(TemporaryComponents);
}

int32 FBattlePokemonTransitionAudioPlayback::GetTailCountForTesting() const
{
	return CountValid(TailComponents);
}
#endif
