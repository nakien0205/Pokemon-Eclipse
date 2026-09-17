#include "UI/BattlePokemonTransitionPresenterActor.h"

#include "UI/BattlePokemonTransitionAudioPlayback.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattlePokemonTransitionAudio, Log, All);

void ABattlePokemonTransitionPresenterActor::PlayAudioCue(
	const EBattlePokemonTransitionAuthoredCue Cue)
{
	if (!AudioPlayback)
	{
		return;
	}
	USoundBase* Sound = nullptr;
	switch (Cue)
	{
	case EBattlePokemonTransitionAuthoredCue::BallThrow:
		Sound = AudioSettings.BallThrowSound;
		break;
	case EBattlePokemonTransitionAuthoredCue::BallOpen:
		Sound = AudioSettings.BallOpenSound;
		break;
	case EBattlePokemonTransitionAuthoredCue::MaterializationTendrils:
		Sound = AudioSettings.MaterializationSound;
		break;
	case EBattlePokemonTransitionAuthoredCue::PokemonReveal:
		Sound = AudioSettings.PokemonRevealSound;
		break;
	default:
		return;
	}
	if (!Sound)
	{
		UE_LOG(LogBattlePokemonTransitionAudio, Verbose,
			TEXT("No optional sound is assigned for transition cue %s; continuing silently."),
			*UEnum::GetValueAsString(Cue));
	}
	if (Cue == EBattlePokemonTransitionAuthoredCue::PokemonReveal)
	{
		AudioPlayback->PlayTail(*this, Sound);
	}
	else
	{
		AudioPlayback->PlayTemporary(*this, Sound);
	}
}

void ABattlePokemonTransitionPresenterActor::PlayCryCue(
	const FSpeciesFormId SpeciesFormId)
{
	if (AudioPlayback)
	{
		USoundBase* Cry = AudioSettings.FindPokemonCry(SpeciesFormId);
		if (!Cry)
		{
			UE_LOG(LogBattlePokemonTransitionAudio, Verbose,
				TEXT("No optional Pokemon cry is assigned for %s; continuing silently."),
				*SpeciesFormId.GetDefinitionId().GetName().ToString());
		}
		AudioPlayback->PlayTail(*this, Cry);
	}
}

void ABattlePokemonTransitionPresenterActor::StopTemporaryAudio()
{
	if (AudioPlayback)
	{
		AudioPlayback->StopTemporary();
	}
}

void ABattlePokemonTransitionPresenterActor::StopAllAudio()
{
	if (AudioPlayback)
	{
		AudioPlayback->StopAll();
	}
}
