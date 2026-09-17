#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattlePokemonTransitionPresenterActor.h"
#include "UI/BattlePokemonBallActor.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "PaperSprite.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionBallFlightTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Ball.FlightAndCleanup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionBallFlightTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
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
	ABattlePokemonTrainerActor* Opponent = World->SpawnActor<ABattlePokemonTrainerActor>();
	UPaperFlipbook* Flipbook = LoadObject<UPaperFlipbook>(nullptr,
		TEXT("/Game/Presentation/Battle/PokemonTransition/Ball/"
			"FB_PokeBallRotation.FB_PokeBallRotation"));
	if (!TestNotNull(TEXT("Presenter exists"), Presenter)
		|| !TestNotNull(TEXT("Player actor exists"), Player)
		|| !TestNotNull(TEXT("Opponent actor exists"), Opponent)
		|| !TestNotNull(TEXT("Authored ball flipbook loads"), Flipbook))
	{
		return false;
	}
	TestEqual(TEXT("The approved rotation has twelve frames"), Flipbook->GetNumFrames(), 12);
	TestEqual(TEXT("Every frame has its own editable sprite"),
		Flipbook->GetNumKeyFrames(), 12);
	TSet<UPaperSprite*> DistinctSprites;
	for (int32 FrameIndex = 0; FrameIndex < 12; ++FrameIndex)
	{
		UPaperSprite* Sprite = Flipbook->GetSpriteAtFrame(FrameIndex);
		if (!TestNotNull(TEXT("Rotation frame has a sprite"), Sprite))
		{
			return false;
		}
		DistinctSprites.Add(Sprite);
	}
	TestEqual(TEXT("All twelve artwork frames are represented"), DistinctSprites.Num(), 12);
	Presenter->BattlePokemonPlayer = Player;
	Presenter->BattlePokemonTrainer = Opponent;
	Presenter->PlayerBall = World->SpawnActor<ABattlePokemonBallActor>();
	Presenter->OpponentBall = World->SpawnActor<ABattlePokemonBallActor>();
	for (const EBattleSide Side : {EBattleSide::Player, EBattleSide::Opponent})
	{
		ABattlePokemonTrainerActor* Actor = Side == EBattleSide::Player ? Player : Opponent;
		ABattlePokemonBallActor* BallActor = Presenter->GetBallActor(Side);
		BallActor->BallFlightFlipbook = Flipbook;
		BallActor->SetActorTransform(FTransform(FRotator(15.0, 20.0, 5.0),
			FVector(250.0, 150.0, 155.0), FVector(1.7, 2.1, 1.9)));
		BallActor->OnConstruction(BallActor->GetActorTransform());
		Actor->OnConstruction(Actor->GetActorTransform());
		UPaperFlipbookComponent* Ball = BallActor->GetBallFlightComponent();
		USceneComponent* Root = BallActor->GetBallVisualRoot();
		if (!TestNotNull(TEXT("Ball component exists"), Ball)
			|| !TestNotNull(TEXT("Ball root exists"), Root))
		{
			return false;
		}
		TestEqual(TEXT("Construction assigns the editor-preview ball"),
			Ball->GetFlipbook(), Flipbook);
		TestTrue(TEXT("Editor-preview ball remains visible"), Ball->GetVisibleFlag());
		TestTrue(TEXT("Editor-preview ball keeps its independent actor origin"),
			Root->GetRelativeLocation().IsNearlyZero());
		const FRotator BallRotation = Ball->GetComponentRotation();
		const FVector BallScale = Ball->GetComponentScale();
		const FTransform AuthoredActorTransform = BallActor->GetActorTransform();
		Actor->SetActorTransform(FTransform(FRotator(0.0, 45.0, 0.0),
			FVector(-100.0, -250.0, 90.0), FVector(4.0)));
		TestTrue(TEXT("Changing the trainer leaves the independent ball actor unchanged"),
			BallActor->GetActorTransform().Equals(AuthoredActorTransform));

		const float Duration = BallActor->BallFlightSeconds;
		Presenter->BeginTransitionLeg(Side, false, true);
		Presenter->BeginSendOut(Side, true);
		TestTrue(TEXT("Normal throw starts the ball rotation"), Ball->IsPlaying());
		TestEqual(TEXT("Hand positioning preserves independent ball rotation"),
			Ball->GetComponentRotation(), BallRotation);
		TestEqual(TEXT("Hand positioning preserves independent ball scale"),
			Ball->GetComponentScale(), BallScale);
		const FVector Release = BallActor->GetBallReleaseAnchor()->GetComponentLocation();
		const FVector Open = BallActor->GetBallOpenAnchor()->GetComponentLocation();
		BallActor->Tick(Duration * 0.5f);
		const float LinearMidpointZ = (Release.Z + Open.Z) * 0.5f;
		TestTrue(TEXT("The owner-editable arc lifts the ball above its straight path"),
			Root->GetComponentLocation().Z > LinearMidpointZ + 1.0f);
		BallActor->Tick(Duration * 0.5f + 0.01f);
		TestTrue(TEXT("The ball reaches the authored opening anchor"),
			Root->GetComponentLocation().Equals(Open, 0.1f));
		TestFalse(TEXT("Rotation stops at ball opening"), Ball->IsPlaying());
		TestEqual(TEXT("Flight preserves independent ball rotation"),
			Ball->GetComponentRotation(), BallRotation);
		TestEqual(TEXT("Flight preserves independent ball scale"),
			Ball->GetComponentScale(), BallScale);
		Presenter->CompletePresentation();
		TestTrue(TEXT("Temporary ball hides when the leg completes"), Root->bHiddenInGame);
		TestTrue(TEXT("Runtime hiding preserves editor-preview visibility"), Ball->GetVisibleFlag());

		Presenter->BeginTransitionLeg(Side, false, false);
		Presenter->BeginSendOut(Side, false);
		TestFalse(TEXT("Animations Off does not play the rotation"), Ball->IsPlaying());
		TestTrue(TEXT("Animations Off reaches the opening anchor"),
			Root->GetComponentLocation().Equals(Open, 0.1f));
		Presenter->ResetPresentation();
		TestTrue(TEXT("Reset hides the temporary ball"), Root->bHiddenInGame);
		Presenter->BeginTransitionLeg(Side, false, true);
		Presenter->BeginSendOut(Side, true);
		BallActor->Tick(Duration * 0.25f);
		Presenter->ResetPresentation();
		const int32 CueCount = Presenter->GetCueHistoryForTesting().Num();
		BallActor->Tick(Duration * 2.0f);
		TestFalse(TEXT("Reset cancels the independent flight timer"), BallActor->IsFlightActive());
		TestEqual(TEXT("Canceled flight cannot publish a late Ball Open cue"),
			Presenter->GetCueHistoryForTesting().Num(), CueCount);
	}
	return true;
}

#endif
