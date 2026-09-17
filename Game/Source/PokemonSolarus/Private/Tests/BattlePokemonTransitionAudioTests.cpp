#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattlePokemonTransitionAudioPlayback.h"
#include "UI/BattlePokemonTransitionPresenterActor.h"
#include "UI/BattlePokemonBallActor.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Sound/SoundWave.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionAudioCueTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Audio.CueOrderAndAnimationsOff",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionAudioFallbackTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Audio.MissingAssetsAndCleanup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionAudioContentTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Audio.AuthoredAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace BattlePokemonTransitionAudioTests
{
	FSpeciesFormId MakeSpecies(const TCHAR* Name)
	{
		FSpeciesFormId Result;
		(void)FSpeciesFormId::TryCreate(FName(Name), Result);
		return Result;
	}

	bool IsAudioCue(const EBattlePokemonTransitionAuthoredCue Cue)
	{
		switch (Cue)
		{
		case EBattlePokemonTransitionAuthoredCue::RecallCharge:
		case EBattlePokemonTransitionAuthoredCue::RecallConversion:
		case EBattlePokemonTransitionAuthoredCue::RecallTransfer:
		case EBattlePokemonTransitionAuthoredCue::RecallCapture:
		case EBattlePokemonTransitionAuthoredCue::BallThrow:
		case EBattlePokemonTransitionAuthoredCue::BallOpen:
		case EBattlePokemonTransitionAuthoredCue::MaterializationTendrils:
		case EBattlePokemonTransitionAuthoredCue::PokemonReveal:
		case EBattlePokemonTransitionAuthoredCue::Cry:
			return true;
		default:
			return false;
		}
	}

	TArray<EBattlePokemonTransitionAuthoredCue> GetAudioCues(
		const ABattlePokemonTransitionPresenterActor& Presenter,
		const int32 FirstIndex = 0)
	{
		TArray<EBattlePokemonTransitionAuthoredCue> Result;
		const TArray<EBattlePokemonTransitionAuthoredCue>& History =
			Presenter.GetCueHistoryForTesting();
		for (int32 Index = FirstIndex; Index < History.Num(); ++Index)
		{
			if (IsAudioCue(History[Index]))
			{
				Result.Add(History[Index]);
			}
		}
		return Result;
	}

	void TestCueSequence(
		FAutomationTestBase& Test,
		const TCHAR* Label,
		const TArray<EBattlePokemonTransitionAuthoredCue>& Actual,
		const TArray<EBattlePokemonTransitionAuthoredCue>& Expected)
	{
		Test.TestEqual(FString::Printf(TEXT("%s cue count"), Label),
			Actual.Num(), Expected.Num());
		for (int32 Index = 0; Index < FMath::Min(Actual.Num(), Expected.Num()); ++Index)
		{
			Test.TestEqual(
				FString::Printf(TEXT("%s cue %d"), Label, Index),
				Actual[Index], Expected[Index]);
		}
	}
}

bool FBattlePokemonTransitionAudioCueTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionAudioTests;
	FTestWorldWrapper TestWorld;
	if (!TestWorld.CreateTestWorld(EWorldType::Game))
	{
		TestWorld.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = TestWorld.GetTestWorld();
	ABattlePokemonTransitionPresenterActor* Presenter =
		World->SpawnActor<ABattlePokemonTransitionPresenterActor>();
	ABattlePokemonTrainerActor* Player = World->SpawnActor<ABattlePokemonTrainerActor>();
	if (!TestNotNull(TEXT("Presenter exists"), Presenter)
		|| !TestNotNull(TEXT("Player presentation actor exists"), Player))
	{
		return false;
	}
	Presenter->BattlePokemonPlayer = Player;
	Presenter->PlayerBall = World->SpawnActor<ABattlePokemonBallActor>();

	Presenter->BeginTransitionLeg(EBattleSide::Player, true, true);
	Presenter->NotifyRecallCapture(EBattleSide::Player);
	TestCueSequence(*this, TEXT("Recall"), GetAudioCues(*Presenter), {
		EBattlePokemonTransitionAuthoredCue::RecallCharge,
		EBattlePokemonTransitionAuthoredCue::RecallConversion,
		EBattlePokemonTransitionAuthoredCue::RecallTransfer,
		EBattlePokemonTransitionAuthoredCue::RecallCapture});

	const int32 NormalStart = Presenter->GetCueHistoryForTesting().Num();
	Presenter->BeginSendOut(EBattleSide::Player, true);
	Presenter->PlayerBall->Tick(Presenter->PlayerBall->BallFlightSeconds + 0.01f);
	Presenter->NotifyPokemonReveal(
		EBattleSide::Player, MakeSpecies(TEXT("Species.Charizard")));
	TestCueSequence(*this, TEXT("Normal Send-Out"), GetAudioCues(*Presenter, NormalStart), {
		EBattlePokemonTransitionAuthoredCue::BallThrow,
		EBattlePokemonTransitionAuthoredCue::BallOpen,
		EBattlePokemonTransitionAuthoredCue::MaterializationTendrils,
		EBattlePokemonTransitionAuthoredCue::PokemonReveal,
		EBattlePokemonTransitionAuthoredCue::Cry});

	Presenter->CompletePresentation();
	const int32 AnimationsOffStart = Presenter->GetCueHistoryForTesting().Num();
	Presenter->BeginTransitionLeg(EBattleSide::Player, false, false);
	Presenter->BeginSendOut(EBattleSide::Player, false);
	Presenter->NotifyPokemonReveal(
		EBattleSide::Player, MakeSpecies(TEXT("Species.Charizard")));
	TestCueSequence(*this, TEXT("Animations Off Send-Out"),
		GetAudioCues(*Presenter, AnimationsOffStart), {
			EBattlePokemonTransitionAuthoredCue::BallThrow,
			EBattlePokemonTransitionAuthoredCue::BallOpen,
			EBattlePokemonTransitionAuthoredCue::PokemonReveal,
			EBattlePokemonTransitionAuthoredCue::Cry});
	return true;
}

bool FBattlePokemonTransitionAudioFallbackTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionAudioTests;
	FBattlePokemonTransitionAudioSettings Settings;
	const FSpeciesFormId Charizard = MakeSpecies(TEXT("Species.Charizard"));
	const FSpeciesFormId Missing = MakeSpecies(TEXT("Species.Missing"));
	USoundWave* Cry = NewObject<USoundWave>();
	Settings.PokemonCries.Add(TEXT("Species.Charizard"), Cry);
	TestEqual(TEXT("Known species resolves its authored cry"),
		Settings.FindPokemonCry(Charizard), static_cast<USoundBase*>(Cry));
	TestNull(TEXT("Missing cry uses the silent fallback"),
		Settings.FindPokemonCry(Missing));
	TestNull(TEXT("Invalid identity uses the silent fallback"),
		Settings.FindPokemonCry(FSpeciesFormId()));

	FBattlePokemonTransitionAudioPlayback Playback;
	UAudioComponent* Temporary = NewObject<UAudioComponent>();
	UAudioComponent* Tail = NewObject<UAudioComponent>();
	Playback.TrackTemporaryForTesting(*Temporary);
	Playback.TrackTailForTesting(*Tail);
	TestEqual(TEXT("Temporary proxy is tracked"),
		Playback.GetTemporaryCountForTesting(), 1);
	TestEqual(TEXT("Tail proxy is tracked"), Playback.GetTailCountForTesting(), 1);
	Playback.StopTemporary();
	TestEqual(TEXT("Safe checkpoint clears temporary audio proxies"),
		Playback.GetTemporaryCountForTesting(), 0);
	TestEqual(TEXT("Safe checkpoint preserves non-blocking tails"),
		Playback.GetTailCountForTesting(), 1);
	Playback.StopAll();
	TestEqual(TEXT("Teardown clears every audio proxy"),
		Playback.GetTailCountForTesting(), 0);
	return true;
}

bool FBattlePokemonTransitionAudioContentTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionAudioTests;
	UClass* PresenterClass = LoadClass<AActor>(nullptr,
		TEXT("/Game/Presentation/Battle/PokemonTransition/BP_BattlePokemonTransitionPresenter."
			"BP_BattlePokemonTransitionPresenter_C"));
	if (!TestNotNull(TEXT("Authored presenter Blueprint loads"), PresenterClass))
	{
		return false;
	}
	const ABattlePokemonTransitionPresenterActor* Defaults =
		Cast<ABattlePokemonTransitionPresenterActor>(PresenterClass->GetDefaultObject());
	if (!TestNotNull(TEXT("Authored presenter defaults exist"), Defaults))
	{
		return false;
	}
	const FBattlePokemonTransitionAudioSettings& Audio = Defaults->GetAudioSettings();
	const TArray<TPair<USoundBase*, FString>> ExpectedTransitionSounds = {
		{Audio.BallThrowSound.Get(),
			TEXT("/Game/Presentation/Battle/PokemonTransition/Audio/SFX/"
				"SW_Transition_BallThrow.SW_Transition_BallThrow")},
		{Audio.BallOpenSound.Get(),
			TEXT("/Game/Presentation/Battle/PokemonTransition/Audio/SFX/"
				"SW_Transition_BallOpen.SW_Transition_BallOpen")},
		{Audio.MaterializationSound.Get(),
			TEXT("/Game/Presentation/Battle/PokemonTransition/Audio/SFX/"
				"SW_Transition_Materialization.SW_Transition_Materialization")},
		{Audio.PokemonRevealSound.Get(),
			TEXT("/Game/Presentation/Battle/PokemonTransition/Audio/SFX/"
				"SW_Transition_RevealAccent.SW_Transition_RevealAccent")}};
	for (const TPair<USoundBase*, FString>& Expected : ExpectedTransitionSounds)
	{
		if (TestNotNull(TEXT("Transition sound is assigned"), Expected.Key))
		{
			TestEqual(TEXT("Transition sound uses the approved local asset"),
				Expected.Key->GetPathName(), Expected.Value);
		}
	}
	const TArray<TPair<const TCHAR*, const TCHAR*>> ExpectedCries = {
		{TEXT("Species.Venusaur"), TEXT("SW_Cry_Venusaur")},
		{TEXT("Species.Charizard"), TEXT("SW_Cry_Charizard")},
		{TEXT("Species.Blastoise"), TEXT("SW_Cry_Blastoise")},
		{TEXT("Species.Ninetales"), TEXT("SW_Cry_Ninetales")},
		{TEXT("Species.Gyarados"), TEXT("SW_Cry_Gyarados")}};
	for (const TPair<const TCHAR*, const TCHAR*>& Expected : ExpectedCries)
	{
		USoundBase* Cry = Audio.FindPokemonCry(MakeSpecies(Expected.Key));
		if (TestNotNull(FString::Printf(TEXT("%s cry is assigned"), Expected.Key), Cry))
		{
			TestEqual(FString::Printf(TEXT("%s uses the approved cry"), Expected.Key),
				Cry->GetPathName(),
				FString::Printf(TEXT("/Game/Presentation/Battle/PokemonTransition/Audio/Cries/%s.%s"),
					Expected.Value, Expected.Value));
		}
	}
	TestEqual(TEXT("Only the five current playable species have cries"),
		Audio.PokemonCries.Num(), 5);
	return true;
}

#endif
