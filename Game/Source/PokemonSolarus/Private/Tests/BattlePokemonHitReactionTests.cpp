#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattlePokemonHitReactionActor.h"

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "PaperFlipbookComponent.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonHitReactionTest,
	"PokemonSolarus.UI.Battle.HitReaction.FlashesShakesAndRestoresSprite",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonHitReactionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FTestWorldWrapper TestWorld;
	if (!TestWorld.CreateTestWorld(EWorldType::Game))
	{
		TestWorld.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = TestWorld.GetTestWorld();
	AActor* SpriteActor = World->SpawnActor<AActor>();
	ABattlePokemonHitReactionActor* HitReaction =
		World->SpawnActor<ABattlePokemonHitReactionActor>();
	if (!TestNotNull(TEXT("Sprite actor exists"), SpriteActor)
		|| !TestNotNull(TEXT("Hit reaction actor exists"), HitReaction))
	{
		return false;
	}
	UPaperFlipbookComponent* Sprite = NewObject<UPaperFlipbookComponent>(SpriteActor);
	Sprite->SetMobility(EComponentMobility::Movable);
	SpriteActor->SetRootComponent(Sprite);
	Sprite->RegisterComponent();
	const FVector BaseLocation(600.0, 490.0, 0.0);
	const FLinearColor BaseColor(0.8f, 0.9f, 1.0f, 1.0f);
	Sprite->SetWorldLocation(BaseLocation);
	Sprite->SetSpriteColor(BaseColor);
	HitReaction->DurationSeconds = 1.0f;
	HitReaction->FlashCount = 2;
	HitReaction->ShakeDistance = 20.0f;
	HitReaction->ShakeSwings = 1.0f;

	TestTrue(TEXT("The actor carries its lookup tag"),
		HitReaction->ActorHasTag(ABattlePokemonHitReactionActor::PresenterActorTag));
	TestFalse(TEXT("A missing sprite starts nothing"),
		HitReaction->PlayHitReactionOn(EBattleSide::Opponent, nullptr));
	TestTrue(TEXT("A sprite starts the reaction"),
		HitReaction->PlayHitReactionOn(EBattleSide::Opponent, Sprite));
	TestTrue(TEXT("The reaction is active on the hit side"),
		HitReaction->IsHitReactionActive(EBattleSide::Opponent));
	TestFalse(TEXT("The other side is untouched"),
		HitReaction->IsHitReactionActive(EBattleSide::Player));
	TestEqual(TEXT("The first flash starts immediately"),
		Sprite->GetSpriteColor(), HitReaction->FlashColor);

	// Quarter of the way: the swing peaks, and the first flash has ended.
	HitReaction->Tick(0.25f);
	const float PeakOffset = FVector::DotProduct(
		Sprite->GetComponentLocation() - BaseLocation, Sprite->GetForwardVector());
	TestTrue(TEXT("The sprite is shaken along its width at the swing peak"),
		FMath::IsNearlyEqual(PeakOffset, 15.0f, 0.01f));
	TestEqual(TEXT("The sprite shows its own colour between flashes"),
		Sprite->GetSpriteColor(), BaseColor);

	// Restarting mid-reaction must keep the original base, not the shifted one.
	TestTrue(TEXT("A second hit restarts the reaction"),
		HitReaction->PlayHitReactionOn(EBattleSide::Opponent, Sprite));
	HitReaction->Tick(0.5f);
	HitReaction->Tick(0.6f);
	TestFalse(TEXT("The reaction ends after its duration"),
		HitReaction->IsHitReactionActive(EBattleSide::Opponent));
	TestTrue(TEXT("The sprite returns to its exact location"),
		Sprite->GetComponentLocation().Equals(BaseLocation, 0.001));
	TestEqual(TEXT("The sprite returns to its own colour"),
		Sprite->GetSpriteColor(), BaseColor);

	TestTrue(TEXT("The reaction can start again"),
		HitReaction->PlayHitReactionOn(EBattleSide::Opponent, Sprite));
	HitReaction->CancelHitReactions();
	TestFalse(TEXT("Cancelling ends the reaction"),
		HitReaction->IsHitReactionActive(EBattleSide::Opponent));
	TestTrue(TEXT("Cancelling restores the location"),
		Sprite->GetComponentLocation().Equals(BaseLocation, 0.001));
	TestEqual(TEXT("Cancelling restores the colour"),
		Sprite->GetSpriteColor(), BaseColor);
	return true;
}

#endif
