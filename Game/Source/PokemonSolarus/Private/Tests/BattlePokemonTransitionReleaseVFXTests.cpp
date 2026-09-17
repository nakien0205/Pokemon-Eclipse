#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattlePokemonTransitionPresenterActor.h"
#include "UI/BattlePokemonBallActor.h"
#include "UI/BattlePokemonExplosionActor.h"

#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookActor.h"
#include "PaperFlipbookComponent.h"
#include "PaperSprite.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattlePokemonTrainerActor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionReleaseVFXTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.ReleaseVFX.BurstAndDynamicFormation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace BattlePokemonTransitionReleaseVFXTests
{
	FSpeciesFormId MakeSpecies(const TCHAR* Name)
	{
		FSpeciesFormId Result;
		(void)FSpeciesFormId::TryCreate(FName(Name), Result);
		return Result;
	}
}

bool FBattlePokemonTransitionReleaseVFXTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionReleaseVFXTests;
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
	APaperFlipbookActor* FieldSprite = World->SpawnActor<APaperFlipbookActor>();
	UPaperFlipbook* BallFlipbook = LoadObject<UPaperFlipbook>(nullptr,
		TEXT("/Game/Presentation/Battle/PokemonTransition/Ball/"
			"FB_PokeBallRotation.FB_PokeBallRotation"));
	UPaperFlipbook* BurstFlipbook = LoadObject<UPaperFlipbook>(nullptr,
		TEXT("/Game/Presentation/Battle/PokemonTransition/ReleaseBurst/"
			"FB_PokemonReleaseBurst.FB_PokemonReleaseBurst"));
	UPaperFlipbook* PokemonFlipbook = LoadObject<UPaperFlipbook>(nullptr,
		TEXT("/Game/Art/Pokemon/Charizard/Back/"
			"FB_Charizard_Back_Idle.FB_Charizard_Back_Idle"));
	if (!TestNotNull(TEXT("Presenter exists"), Presenter)
		|| !TestNotNull(TEXT("Player actor exists"), Player)
		|| !TestNotNull(TEXT("Field sprite exists"), FieldSprite)
		|| !TestNotNull(TEXT("Ball flipbook loads"), BallFlipbook)
		|| !TestNotNull(TEXT("Release burst flipbook loads"), BurstFlipbook)
		|| !TestNotNull(TEXT("Pokemon flipbook loads"), PokemonFlipbook))
	{
		return false;
	}
	TestEqual(TEXT("The release burst has three frames"), BurstFlipbook->GetNumFrames(), 3);
	TestEqual(TEXT("Each release stage has an editable sprite"),
		BurstFlipbook->GetNumKeyFrames(), 3);
	TSet<const UPaperSprite*> DistinctFrames;
	for (int32 FrameIndex = 0; FrameIndex < 3; ++FrameIndex)
	{
		UPaperSprite* Sprite = BurstFlipbook->GetSpriteAtFrame(FrameIndex);
		if (!TestNotNull(*FString::Printf(TEXT("Release stage %d has a sprite"),
			FrameIndex + 1), Sprite))
		{
			continue;
		}
		DistinctFrames.Add(Sprite);
		TestEqual(*FString::Printf(TEXT("Release stage %d uses one atlas cell"),
			FrameIndex + 1), Sprite->GetSourceSize(), FVector2D(724.0, 724.0));
		TestEqual(*FString::Printf(TEXT("Release stage %d has the approved atlas offset"),
			FrameIndex + 1), Sprite->GetSourceUV(),
			FVector2D(724.0 * FrameIndex, 0.0));
		if (UTexture2D* SourceTexture = Sprite->GetSourceTexture();
			TestNotNull(*FString::Printf(TEXT("Release stage %d uses the imported atlas"),
				FrameIndex + 1), SourceTexture))
		{
			TestEqual(*FString::Printf(TEXT("Release stage %d uses the approved texture"),
				FrameIndex + 1), SourceTexture->GetPathName(),
				FString(TEXT("/Game/Presentation/Battle/PokemonTransition/ReleaseBurst/"
					"T_PokemonReleaseBurst.T_PokemonReleaseBurst")));
		}
		if (UMaterialInterface* Material = Sprite->GetDefaultMaterial();
			TestNotNull(*FString::Printf(TEXT("Release stage %d has a material"),
				FrameIndex + 1), Material))
		{
			TestEqual(*FString::Printf(TEXT("Release stage %d uses masked pixel transparency"),
				FrameIndex + 1), Material->GetPathName(),
				FString(TEXT("/Paper2D/MaskedUnlitSpriteMaterial."
					"MaskedUnlitSpriteMaterial")));
		}
	}
	TestEqual(TEXT("The three release stages use distinct sprites"), DistinctFrames.Num(), 3);

	Presenter->BattlePokemonPlayer = Player;
	Presenter->PlayerBall = World->SpawnActor<ABattlePokemonBallActor>();
	Presenter->PlayerExplosion = World->SpawnActor<ABattlePokemonExplosionActor>();
	ABattlePokemonBallActor* BallActor = Presenter->PlayerBall;
	ABattlePokemonExplosionActor* Explosion = Presenter->PlayerExplosion;
	Explosion->ReleaseBurstFlipbook = BurstFlipbook;
	Explosion->SetActorTransform(FTransform(FRotator(10.0, 20.0, 30.0),
		FVector(430.0, 340.0, 250.0), FVector(1.4, 1.6, 1.8)));
	Explosion->OnConstruction(Explosion->GetActorTransform());
	BallActor->BallFlightFlipbook = BallFlipbook;
	BallActor->OnConstruction(BallActor->GetActorTransform());
	Player->OnConstruction(Player->GetActorTransform());
	const FRotator AuthoredBurstRotation =
		Explosion->GetReleaseBurstComponent()->GetComponentRotation();
	const FVector AuthoredBurstScale = Explosion->GetReleaseBurstComponent()->GetComponentScale();
	const FTransform AuthoredExplosionTransform = Explosion->GetActorTransform();
	UPaperFlipbookComponent* PokemonSprite = FieldSprite->GetRenderComponent();
	if (!TestNotNull(TEXT("Field sprite component exists"), PokemonSprite))
	{
		return false;
	}
	if (!TestTrue(TEXT("The Pokemon flipbook has multiple animation frames"),
		PokemonFlipbook->GetNumFrames() > 1)
		|| !TestTrue(TEXT("The field sprite accepts the Pokemon flipbook"),
			PokemonSprite->SetFlipbook(PokemonFlipbook)))
	{
		return false;
	}
	const FVector BaseScale(1.25f, 1.25f, 1.25f);
	const FLinearColor BaseColor(0.9f, 0.8f, 0.7f, 1.0f);
	PokemonSprite->SetRelativeScale3D(BaseScale);
	PokemonSprite->SetSpriteColor(BaseColor);
	FieldSprite->SetActorHiddenInGame(true);

	Presenter->BeginTransitionLeg(EBattleSide::Player, false, true);
	Presenter->BeginSendOut(EBattleSide::Player, true, PokemonSprite);
	BallActor->Tick(BallActor->BallFlightSeconds + 0.01f);
	TestTrue(TEXT("The ball disappears when the release burst starts"),
		BallActor->GetBallVisualRoot()->bHiddenInGame);
	TestFalse(TEXT("The shared release burst is visible at Ball Open"),
		Explosion->GetReleaseBurstComponent()->bHiddenInGame);
	TestEqual(TEXT("Runtime placement preserves the authored burst orientation"),
		Explosion->GetReleaseBurstComponent()->GetComponentRotation(),
		AuthoredBurstRotation);
	TestEqual(TEXT("Runtime preserves independent explosion scale"),
		Explosion->GetReleaseBurstComponent()->GetComponentScale(), AuthoredBurstScale);
	TestTrue(TEXT("Runtime preserves independent explosion placement"),
		Explosion->GetActorTransform().Equals(AuthoredExplosionTransform));
	TestTrue(TEXT("The incoming Pokemon remains hidden during the burst"),
		FieldSprite->IsHidden());

	Presenter->Tick(Explosion->ReleaseBurstSeconds + 0.01f);
	TestTrue(TEXT("The burst clears before sprite formation"),
		Explosion->GetReleaseBurstComponent()->bHiddenInGame);
	TestFalse(TEXT("Formation uses the actual incoming field sprite"),
		FieldSprite->IsHidden());
	const FVector FormationStartScale = PokemonSprite->GetRelativeScale3D();
	TestTrue(TEXT("Formation starts smaller than the authored Pokemon sprite"),
		FormationStartScale.GetAbsMax() < BaseScale.GetAbsMax());
	TestNotEqual(TEXT("Formation applies the cyan-white start tint"),
		PokemonSprite->GetSpriteColor(), BaseColor);

	Presenter->Tick(Presenter->PokemonFormationSeconds * 0.5f);
	TestTrue(TEXT("The actual Pokemon shape grows during formation"),
		PokemonSprite->GetRelativeScale3D().GetAbsMax() > FormationStartScale.GetAbsMax());
	Presenter->NotifyPokemonReveal(
		EBattleSide::Player, MakeSpecies(TEXT("Species.Charizard")));
	TestEqual(TEXT("Reveal restores the authored Pokemon scale"),
		PokemonSprite->GetRelativeScale3D(), BaseScale);
	TestEqual(TEXT("Reveal restores the authored Pokemon tint"),
		PokemonSprite->GetSpriteColor(), BaseColor);
	TestTrue(TEXT("Reveal restarts the Pokemon sprite animation"),
		PokemonSprite->IsPlaying());
	TestTrue(TEXT("Reveal cleanup keeps the burst hidden"),
		Explosion->GetReleaseBurstComponent()->bHiddenInGame);
	return true;
}

#endif
