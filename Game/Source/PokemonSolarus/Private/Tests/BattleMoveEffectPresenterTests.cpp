#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattleMoveEffectPresenterActor.h"

#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleMoveEffectPresenterPlaybackTest,
	"PokemonSolarus.UI.Battle.MoveEffect.Presenter.PlaysBoundEffectAndRestoresView",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMoveEffectPresenterPlaybackTest::RunTest(const FString& Parameters)
{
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
	ACameraActor* EffectCamera = World->SpawnActor<ACameraActor>();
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
		|| !TestNotNull(TEXT("Effect camera exists"), EffectCamera)
		|| !TestNotNull(TEXT("Effect actor exists"), EffectActor)
		|| !TestNotNull(TEXT("Presenter exists"), Presenter)
		|| !TestNotNull(TEXT("Camera manager exists"), Controller->PlayerCameraManager.Get()))
	{
		return false;
	}
	const FName MoveName(TEXT("Move.Flamethrower"));
	FBattleMoveEffectBinding& Binding = Presenter->Effects.AddDefaulted_GetRef();
	Binding.MoveName = MoveName;
	Binding.AttackerSide = EBattleMoveEffectAttackerSide::Player;
	Binding.EffectCamera = EffectCamera;
	Binding.EffectActors.Add(EffectActor);
	Binding.DurationSeconds = 2.0f;
	Controller->SetViewTarget(MainCamera);
	EffectActor->SetActorHiddenInGame(true);

	TestTrue(TEXT("The presenter carries its lookup tag"),
		Presenter->ActorHasTag(ABattleMoveEffectPresenterActor::PresenterActorTag));
	TestTrue(TEXT("The bound move and side has an effect"),
		Presenter->HasEffect(MoveName, EBattleSide::Player));
	TestFalse(TEXT("The other side has no effect"),
		Presenter->HasEffect(MoveName, EBattleSide::Opponent));
	TestFalse(TEXT("An unbound move has no effect"),
		Presenter->HasEffect(FName(TEXT("Move.Ember")), EBattleSide::Player));

	int32 FinishedCount = 0;
	const auto CountFinish = [&FinishedCount]() { ++FinishedCount; };
	TestFalse(TEXT("An unbound move does not start"),
		Presenter->TryBeginEffect(FName(TEXT("Move.Ember")), EBattleSide::Player,
			Controller, FSimpleDelegate::CreateLambda(CountFinish)));
	TestTrue(TEXT("A rejected start leaves the effect actor hidden"), EffectActor->IsHidden());

	TestTrue(TEXT("The bound effect starts"),
		Presenter->TryBeginEffect(MoveName, EBattleSide::Player,
			Controller, FSimpleDelegate::CreateLambda(CountFinish)));
	Controller->PlayerCameraManager->UpdateCamera(1.0f);
	TestTrue(TEXT("The effect is active"), Presenter->IsEffectActive());
	TestFalse(TEXT("The effect actor is shown in game"), EffectActor->IsHidden());
	TestEqual(TEXT("The view switches to the effect camera"),
		Controller->GetViewTarget(), static_cast<AActor*>(EffectCamera));
	TestFalse(TEXT("A second effect cannot start while one is active"),
		Presenter->TryBeginEffect(MoveName, EBattleSide::Player,
			Controller, FSimpleDelegate::CreateLambda(CountFinish)));

	Presenter->FinishEffect();
	Controller->PlayerCameraManager->UpdateCamera(1.0f);
	TestEqual(TEXT("Finishing reports exactly once"), FinishedCount, 1);
	TestFalse(TEXT("The effect is no longer active"), Presenter->IsEffectActive());
	TestTrue(TEXT("The effect actor is hidden in game again"), EffectActor->IsHidden());
	TestEqual(TEXT("The previous view returns"),
		Controller->GetViewTarget(), static_cast<AActor*>(MainCamera));
	Presenter->FinishEffect();
	TestEqual(TEXT("Finishing an idle presenter reports nothing"), FinishedCount, 1);

	TestTrue(TEXT("The effect can start again"),
		Presenter->TryBeginEffect(MoveName, EBattleSide::Player,
			Controller, FSimpleDelegate::CreateLambda(CountFinish)));
	Presenter->CancelEffect();
	Controller->PlayerCameraManager->UpdateCamera(1.0f);
	TestEqual(TEXT("Cancelling does not report a finish"), FinishedCount, 1);
	TestTrue(TEXT("Cancelling hides the effect actor"), EffectActor->IsHidden());
	TestEqual(TEXT("Cancelling restores the previous view"),
		Controller->GetViewTarget(), static_cast<AActor*>(MainCamera));
	return true;
}

#endif
