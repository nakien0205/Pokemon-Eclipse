#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattlePokemonTransitionPresenterActor.h"

#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionCameraTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Camera.AuthoredViewsAndEditorPreviews",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionCameraTest::RunTest(const FString& Parameters)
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
	ACameraActor* SwitchCamera = World->SpawnActor<ACameraActor>();
	ABattlePokemonTransitionPresenterActor* Presenter =
		World->SpawnActor<ABattlePokemonTransitionPresenterActor>();
	ABattlePokemonTrainerActor* Player = World->SpawnActor<ABattlePokemonTrainerActor>();
	ABattlePokemonTrainerActor* TrainerActor = World->SpawnActor<ABattlePokemonTrainerActor>();
	// This non-PIE fixture never begins play, so initialize its view controller explicitly.
	if (Controller)
	{
		World->AddController(Controller);
		Controller->SpawnPlayerCameraManager();
	}
	if (!TestNotNull(TEXT("Controller exists"), Controller)
		|| !TestNotNull(TEXT("Main camera exists"), MainCamera)
		|| !TestNotNull(TEXT("Switch camera exists"), SwitchCamera)
		|| !TestNotNull(TEXT("Presenter exists"), Presenter)
		|| !TestNotNull(TEXT("Player actor exists"), Player)
		|| !TestNotNull(TEXT("Trainer actor exists"), TrainerActor)
		|| !TestNotNull(TEXT("Camera manager exists"), Controller->PlayerCameraManager.Get()))
	{
		return false;
	}
	Presenter->BattleCamera = MainCamera;
	Presenter->BattleSwitchCamera = SwitchCamera;
	Presenter->BattlePokemonPlayer = Player;
	Presenter->BattlePokemonTrainer = TrainerActor;
	Player->Presentation.TrainerIdleFlipbook = NewObject<UPaperFlipbook>(Player);
	TrainerActor->Presentation.TrainerIdleFlipbook = NewObject<UPaperFlipbook>(TrainerActor);
	const FTransform MainPose(FRotator(-10.0, 0.0, 0.0), FVector(-2200.0, 0.0, 600.0));
	const FTransform SwitchPose(FRotator(-16.0, -7.0, 0.0), FVector(-2300.0, -500.0, 500.0));
	MainCamera->SetActorTransform(MainPose);
	SwitchCamera->SetActorTransform(SwitchPose);
	Controller->SetViewTarget(MainCamera);
	Player->SetActorLocation(FVector(10.0, 20.0, -30.0));
	Player->OnConstruction(Player->GetActorTransform());
	TrainerActor->OnConstruction(TrainerActor->GetActorTransform());
	TestTrue(TEXT("Preview construction preserves the owner-authored trainer position"),
		Player->GetActorLocation().Equals(FVector(10.0, 20.0, -30.0)));
	TestTrue(TEXT("The player sprite stays at the feet-root origin"),
		Player->GetTrainerIdleComponent()->GetRelativeLocation().IsNearlyZero());

	for (const EBattleSide Side : {EBattleSide::Player, EBattleSide::Opponent})
	{
		UPaperFlipbookComponent* Trainer = Presenter->GetTrainerIdleComponent(Side);
		TestEqual(TEXT("Construction supplies the editor preview flipbook"),
			Trainer->GetFlipbook(), Presenter->GetSidePresentation(Side).TrainerIdleFlipbook.Get());
		TestTrue(TEXT("Trainer editor visibility flag is enabled before a transition"), Trainer->GetVisibleFlag());
		Presenter->BeginTransitionLeg(Side, false, true);
		Controller->PlayerCameraManager->UpdateCamera(1.0f);
		TestEqual(TEXT("Reveal selects the authored switch camera"),
			Controller->GetViewTarget(), static_cast<AActor*>(SwitchCamera));
		TestFalse(TEXT("The acting trainer is not hidden in game"), Trainer->bHiddenInGame);
		TestEqual(TEXT("Return retains the authored duration"),
			Presenter->BeginSettleAndReturn(Side, true), Presenter->GetSidePresentation(Side).CameraReturnSeconds);
		Controller->PlayerCameraManager->UpdateCamera(1.0f);
		Presenter->CompleteSettleAndReturn(Side);
		TestEqual(TEXT("Settle restores the normal camera"),
			Controller->GetViewTarget(), static_cast<AActor*>(MainCamera));
		TestTrue(TEXT("Settled trainer is hidden only in game"), Trainer->bHiddenInGame);
		TestTrue(TEXT("Settled trainer retains its editor visibility flag"), Trainer->GetVisibleFlag());
	}
	Presenter->BeginTransitionLeg(EBattleSide::Player, true, true);
	Presenter->ResetPresentation();
	Controller->PlayerCameraManager->UpdateCamera(1.0f);
	TestEqual(TEXT("Reset cancels a pending reveal and restores the main view"),
		Controller->GetViewTarget(), static_cast<AActor*>(MainCamera));
	Presenter->BeginTransitionLeg(EBattleSide::Player, true, false);
	Controller->PlayerCameraManager->UpdateCamera(1.0f);
	TestEqual(TEXT("Animations Off does not switch away from the main view"),
		Controller->GetViewTarget(), static_cast<AActor*>(MainCamera));
	TestEqual(TEXT("Animations Off requires no camera return delay"),
		Presenter->BeginSettleAndReturn(EBattleSide::Player, false), 0.0f);
	Presenter->ResetPresentation();
	TestTrue(TEXT("Main camera authored transform is never overwritten"), MainCamera->GetActorTransform().Equals(MainPose));
	TestTrue(TEXT("Switch camera authored transform is never overwritten"), SwitchCamera->GetActorTransform().Equals(SwitchPose));
	return true;
}

#endif
