#include "UI/BattlePokemonTransitionAudioSettings.h"

#include "Sound/SoundBase.h"

USoundBase* FBattlePokemonTransitionAudioSettings::FindPokemonCry(
	const FSpeciesFormId SpeciesFormId) const
{
	if (!SpeciesFormId.IsValid())
	{
		return nullptr;
	}
	const TObjectPtr<USoundBase>* Cry = PokemonCries.Find(
		SpeciesFormId.GetDefinitionId().GetName());
	return Cry ? Cry->Get() : nullptr;
}
