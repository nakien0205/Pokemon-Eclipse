#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattleMoveEffectPresenterActor.h"

#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "TimerManager.h"

namespace BattleMoveEffectPresenterShotTestsPrivate
{
/** Advances the world timers by a fixed step and applies the resulting view. */
void AdvanceTimers(UWorld& World, APlayerController& Controller, const float Seconds)
{
	// FTimerManager ticks at most once per engine frame, so each step is its own frame.
	++GFrameCounter;
	World.GetTimerManager().Tick(Seconds);
	Controller.PlayerCameraManager->UpdateCamera(Seconds);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleMoveEffectPresenterFollowUpShotTest,
	"PokemonSolarus.UI.Battle.MoveEffect.Presenter.PlaysFollowUpShotsInOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMoveEffectPresenterFollowUpShotTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveEffectPresenterShotTestsPrivate;
	(void)Parameters;
	FTestWorldWrapper TestWorld;
	if (!TestWorld.CreateTestWorld(EWorldType::Game))
	{
		TestWorld.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = TestWorld.GetTestWorld();
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	ACameraActor* MainCamera = World->SpawnActor<ACameraActor>();
	ACameraActor* AttackerCamera = World->SpawnActor<ACameraActor>();
	ACameraActor* TargetCamera = World->SpawnActor<ACameraActor>();
	ACameraActor* LateCamera = World->SpawnActor<ACameraActor>();
	AActor* EffectActor = World->SpawnActor<AActor>();
	ABattleMoveEffectPresenterActor* Presenter =
		World->SpawnActor<ABattleMoveEffectPresenterActor>();
	// This non-PIE fixture never begins play, so initialize its view controller explicitly.
	if (Controller)
	{
		World->AddController(Controller);
		Controller->SpawnPlayerCameraManager();
	}
	if (!TestNotNull(TEXT("Controller exists"), Controller)
		|| !TestNotNull(TEXT("Main camera exists"), MainCamera)
		|| !TestNotNull(TEXT("Attacker camera exists"), AttackerCamera)
		|| !TestNotNull(TEXT("Target camera exists"), TargetCamera)
		|| !TestNotNull(TEXT("Late camera exists"), LateCamera)
		|| !TestNotNull(TEXT("Effect actor exists"), EffectActor)
		|| !TestNotNull(TEXT("Presenter exists"), Presenter)
		|| !TestNotNull(TEXT("Camera manager exists"), Controller->PlayerCameraManager.Get()))
	{
		return false;
	}
	const FName MoveName(TEXT("Move.IceBeam"));
	FBattleMoveEffectBinding& Binding = Presenter->Effects.AddDefaulted_GetRef();
	Binding.MoveName = MoveName;
	Binding.AttackerSide = EBattleMoveEffectAttackerSide::Opponent;
	Binding.EffectCamera = AttackerCamera;
	Binding.EffectActors.Add(EffectActor);
	Binding.DurationSeconds = 2.0f;
	FBattleMoveEffectShot& MissingCameraShot = Binding.FollowUpShots.AddDefaulted_GetRef();
	MissingCameraShot.StartSeconds = 0.5f;
	FBattleMoveEffectShot& TargetShot = Binding.FollowUpShots.AddDefaulted_GetRef();
	TargetShot.Camera = TargetCamera;
	TargetShot.StartSeconds = 1.0f;
	FBattleMoveEffectShot& AfterEndShot = Binding.FollowUpShots.AddDefaulted_GetRef();
	AfterEndShot.Camera = LateCamera;
	AfterEndShot.StartSeconds = 3.0f;
	Controller->SetViewTarget(MainCamera);
	// Timers set before a frame's timer tick only start counting after it, so tick first
	// and start the effect afterwards in the same frame, as gameplay code would.
	AdvanceTimers(*World, *Controller, 0.01f);

	int32 FinishedCount = 0;
	const auto CountFinish = [&FinishedCount]() { ++FinishedCount; };
	TestTrue(TEXT("The effect starts"),
		Presenter->TryBeginEffect(MoveName, EBattleSide::Opponent,
			Controller, FSimpleDelegate::CreateLambda(CountFinish)));
	Controller->PlayerCameraManager->UpdateCamera(0.0f);
	TestEqual(TEXT("The effect camera is the first shot"),
		Controller->GetViewTarget(), static_cast<AActor*>(AttackerCamera));

	AdvanceTimers(*World, *Controller, 0.7f);
	TestEqual(TEXT("A shot without a camera is skipped"),
		Controller->GetViewTarget(), static_cast<AActor*>(AttackerCamera));

	AdvanceTimers(*World, *Controller, 0.5f);
	TestEqual(TEXT("The follow-up shot cuts in at its start time"),
		Controller->GetViewTarget(), static_cast<AActor*>(TargetCamera));
	TestTrue(TEXT("The effect is still active during the follow-up shot"),
		Presenter->IsEffectActive());

	AdvanceTimers(*World, *Controller, 1.0f);
	TestEqual(TEXT("The effect finishes once at its duration"), FinishedCount, 1);
	TestEqual(TEXT("The previous view returns after the last shot"),
		Controller->GetViewTarget(), static_cast<AActor*>(MainCamera));

	AdvanceTimers(*World, *Controller, 2.0f);
	TestEqual(TEXT("A shot after the duration never shows"),
		Controller->GetViewTarget(), static_cast<AActor*>(MainCamera));

	TestTrue(TEXT("The effect starts again"),
		Presenter->TryBeginEffect(MoveName, EBattleSide::Opponent,
			Controller, FSimpleDelegate::CreateLambda(CountFinish)));
	AdvanceTimers(*World, *Controller, 0.2f);
	Presenter->CancelEffect();
	AdvanceTimers(*World, *Controller, 1.5f);
	TestEqual(TEXT("Cancelling drops the pending follow-up shot"),
		Controller->GetViewTarget(), static_cast<AActor*>(MainCamera));
	TestEqual(TEXT("Cancelling does not report a finish"), FinishedCount, 1);
	return true;
}

#endif
