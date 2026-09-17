#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattlePokemonTrainerActor.h"
#include "UI/BattlePokemonTransitionPresenterActor.h"
#include "UI/BattlePokemonBallActor.h"
#include "UI/BattlePokemonExplosionActor.h"

#include "Camera/CameraActor.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionAuthoredContentTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.AuthoredContent.PresenterBinding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace BattlePokemonTransitionAuthoredContentTestPrivate
{
	UClass* LoadAuthoredClass(const TCHAR* AssetName, UClass* ExpectedParent)
	{
		const FString Path = FString::Printf(
			TEXT("/Game/Presentation/Battle/PokemonTransition/%s.%s_C"),
			AssetName, AssetName);
		UClass* Loaded = LoadClass<AActor>(nullptr, *Path);
		return Loaded && Loaded->IsChildOf(ExpectedParent) ? Loaded : nullptr;
	}
}

bool FBattlePokemonTransitionAuthoredContentTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionAuthoredContentTestPrivate;

	UClass* PresenterClass = LoadAuthoredClass(
		TEXT("BP_BattlePokemonTransitionPresenter"),
		ABattlePokemonTransitionPresenterActor::StaticClass());
	UClass* PlayerClass = LoadAuthoredClass(
		TEXT("BP_BattlePokemonPlayer"), ABattlePokemonTrainerActor::StaticClass());
	UClass* TrainerClass = LoadAuthoredClass(
		TEXT("BP_BattlePokemonTrainer"), ABattlePokemonTrainerActor::StaticClass());
	UClass* BallClass = LoadAuthoredClass(TEXT("BP_BattlePokemonBall"),
		ABattlePokemonBallActor::StaticClass());
	UClass* ExplosionClass = LoadAuthoredClass(TEXT("BP_BattlePokemonExplosion"),
		ABattlePokemonExplosionActor::StaticClass());
	if (!TestNotNull(TEXT("The shared transition controller Blueprint loads"), PresenterClass)
		|| !TestNotNull(TEXT("The reusable player Blueprint loads"), PlayerClass)
		|| !TestNotNull(TEXT("The reusable trainer Blueprint loads"), TrainerClass)
		|| !TestNotNull(TEXT("The independent ball Blueprint loads"), BallClass)
		|| !TestNotNull(TEXT("The independent explosion Blueprint loads"), ExplosionClass))
	{
		return false;
	}
	TestNotNull(TEXT("The controller exposes the semantic cue Graph event"),
		PresenterClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(
			ABattlePokemonTransitionPresenterActor, OnTransitionCue)));
	const ABattlePokemonTransitionPresenterActor* PresenterDefaults =
		Cast<ABattlePokemonTransitionPresenterActor>(PresenterClass->GetDefaultObject());
	if (!TestNotNull(TEXT("The controller has valid class defaults"), PresenterDefaults))
	{
		return false;
	}
	const ABattlePokemonBallActor* BallDefaults =
		CastChecked<ABattlePokemonBallActor>(BallClass->GetDefaultObject());
	const ABattlePokemonExplosionActor* ExplosionDefaults =
		CastChecked<ABattlePokemonExplosionActor>(ExplosionClass->GetDefaultObject());
	TArray<UPaperFlipbookComponent*> ControllerVisuals;
	PresenterDefaults->GetComponents(ControllerVisuals);
	TestEqual(TEXT("Controller owns no visual components"), ControllerVisuals.Num(), 0);
	UPaperFlipbook* ReleaseBurstFlipbook = ExplosionDefaults->ReleaseBurstFlipbook.Get();
	if (TestNotNull(TEXT("The controller binds the approved release burst"),
		ReleaseBurstFlipbook))
	{
		TestEqual(TEXT("The authored release burst asset is loaded"),
			ReleaseBurstFlipbook->GetPathName(),
			FString(TEXT("/Game/Presentation/Battle/PokemonTransition/ReleaseBurst/"
				"FB_PokemonReleaseBurst.FB_PokemonReleaseBurst")));
	}
	if (UPaperFlipbookComponent* ReleaseBurst =
		ExplosionDefaults->GetReleaseBurstComponent();
		TestNotNull(TEXT("The controller owns an editor-visible release component"),
			ReleaseBurst))
	{
		TestEqual(TEXT("The release component previews the approved burst"),
			ReleaseBurst->GetFlipbook(), ReleaseBurstFlipbook);
		TestTrue(TEXT("The release component is visible in editor previews"),
			ReleaseBurst->GetVisibleFlag());
		TestFalse(TEXT("Runtime gates preserve release editor visibility"),
			ReleaseBurst->bHiddenInGame);
	}

	const ABattlePokemonTrainerActor* PlayerDefaults =
		Cast<ABattlePokemonTrainerActor>(PlayerClass->GetDefaultObject());
	const ABattlePokemonTrainerActor* TrainerDefaults =
		Cast<ABattlePokemonTrainerActor>(TrainerClass->GetDefaultObject());
	if (!TestNotNull(TEXT("The player has valid class defaults"), PlayerDefaults)
		|| !TestNotNull(TEXT("The trainer has valid class defaults"), TrainerDefaults))
	{
		return false;
	}
	for (const ABattlePokemonTrainerActor* Defaults : {PlayerDefaults, TrainerDefaults})
	{
		TestNotNull(TEXT("Trainer root exists"), Defaults->GetTrainerRoot());
		TestNotNull(TEXT("Trainer idle component exists"), Defaults->GetTrainerIdleComponent());
		TestNotNull(TEXT("Hand/ball attach anchor exists"), Defaults->GetTrainerHandBallAttachAnchor());
		TestNotNull(TEXT("Trainer framing anchor exists"), Defaults->GetTrainerFramingAnchor());
		TestNotNull(TEXT("Belt/storage fallback exists"), Defaults->GetBeltStorageFallbackAnchor());
		TestNotNull(TEXT("Ball release anchor exists"), BallDefaults->GetBallReleaseAnchor());
		TestNotNull(TEXT("Ball opening anchor exists"), BallDefaults->GetBallOpenAnchor());
		TestNotNull(TEXT("Independent ball visual root exists"), BallDefaults->GetBallVisualRoot());
		TestNotNull(TEXT("Independent ball flight component exists"), BallDefaults->GetBallFlightComponent());
		TArray<UPaperFlipbookComponent*> TrainerVisuals;
		Defaults->GetComponents(TrainerVisuals);
		TestEqual(TEXT("Trainer owns only its trainer visual"), TrainerVisuals.Num(), 1);
		TestTrue(TEXT("Timings and easing are valid"), Defaults->GetPresentation().IsValid());
		TestTrue(TEXT("An authored world ball visual exists"), BallDefaults->HasWorldBallVisual());
		if (UPaperFlipbookComponent* Ball = BallDefaults->GetBallFlightComponent())
		{
			TestEqual(TEXT("The ball component uses the approved rotation"),
				Ball->GetFlipbook(), BallDefaults->BallFlightFlipbook.Get());
			TestTrue(TEXT("The ball is visible in editor previews"), Ball->GetVisibleFlag());
			TestFalse(TEXT("Runtime gates preserve ball editor visibility"), Ball->bHiddenInGame);
		}
		TestTrue(TEXT("The visible sprite origin is the feet/root"),
			Defaults->GetTrainerIdleComponent()->GetRelativeLocation().IsNearlyZero());
	}
	if (!TestNotNull(TEXT("Player trainer idle flipbook is authored"),
		PlayerDefaults->GetPresentation().TrainerIdleFlipbook.Get())
		|| !TestNotNull(TEXT("Opponent trainer idle flipbook is authored"),
			TrainerDefaults->GetPresentation().TrainerIdleFlipbook.Get()))
	{
		return false;
	}
	TestNotEqual(TEXT("Player and opponent keep separately authored idle views"),
		PlayerDefaults->GetPresentation().TrainerIdleFlipbook.Get(),
		TrainerDefaults->GetPresentation().TrainerIdleFlipbook.Get());
	if (TestNotNull(TEXT("Both trainers have the flight flipbook"),
		BallDefaults->BallFlightFlipbook.Get()))
	{
		TestEqual(TEXT("Both sides use the same approved ball animation"),
			BallDefaults->GetBallFlightComponent()->GetFlipbook(),
			BallDefaults->BallFlightFlipbook.Get());
		TestEqual(TEXT("The authored ball asset is loaded"),
			BallDefaults->BallFlightFlipbook->GetPathName(),
			FString(TEXT("/Game/Presentation/Battle/PokemonTransition/Ball/"
				"FB_PokeBallRotation.FB_PokeBallRotation")));
	}

	const FName InstanceEditableAnchorProperties[] = {
		GET_MEMBER_NAME_CHECKED(ABattlePokemonTrainerActor, TrainerHandBallAttachLocation),
		GET_MEMBER_NAME_CHECKED(ABattlePokemonTrainerActor, TrainerFramingLocation),
		GET_MEMBER_NAME_CHECKED(ABattlePokemonTrainerActor, BeltStorageFallbackLocation),
	};
	for (const FName PropertyName : InstanceEditableAnchorProperties)
	{
		FProperty* Property = FindFProperty<FProperty>(
			ABattlePokemonTrainerActor::StaticClass(), PropertyName);
		if (TestNotNull(*FString::Printf(TEXT("%s property exists"), *PropertyName.ToString()),
			Property))
		{
			TestTrue(*FString::Printf(TEXT("%s is editable"), *PropertyName.ToString()),
				Property->HasAnyPropertyFlags(CPF_Edit));
			TestFalse(*FString::Printf(TEXT("%s is editable on placed actors"),
				*PropertyName.ToString()),
				Property->HasAnyPropertyFlags(CPF_DisableEditOnInstance));
		}
	}
	for (const FName PropertyName : {
		GET_MEMBER_NAME_CHECKED(ABattlePokemonBallActor, BallReleaseLocation),
		GET_MEMBER_NAME_CHECKED(ABattlePokemonBallActor, BallOpenLocation),
		GET_MEMBER_NAME_CHECKED(ABattlePokemonBallActor, BallFlightSeconds),
		GET_MEMBER_NAME_CHECKED(ABattlePokemonBallActor, BallArcHeight)})
	{
		const FProperty* Property = FindFProperty<FProperty>(ABattlePokemonBallActor::StaticClass(), PropertyName);
		if (TestNotNull(TEXT("Independent ball authoring property exists"), Property))
		{
			TestTrue(TEXT("Ball property is owner-editable"), Property->HasAnyPropertyFlags(CPF_Edit));
			TestFalse(TEXT("Ball property supports placed-actor overrides"), Property->HasAnyPropertyFlags(CPF_DisableEditOnInstance));
		}
	}

	UWorld* Map = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/FoundationMap.FoundationMap"));
	if (!TestNotNull(TEXT("FoundationMap loads without PIE"), Map)
		|| !TestNotNull(TEXT("FoundationMap has a persistent level"), Map->PersistentLevel.Get()))
	{
		return false;
	}
	int32 PresenterCount = 0;
	int32 PlayerCount = 0;
	int32 TrainerCount = 0;
	int32 BallCount = 0;
	int32 ExplosionCount = 0;
	const ABattlePokemonTransitionPresenterActor* PlacedPresenter = nullptr;
	const ABattlePokemonTrainerActor* PlacedPlayer = nullptr;
	const ABattlePokemonTrainerActor* PlacedTrainer = nullptr;
	for (AActor* Actor : Map->PersistentLevel->Actors)
	{
		if (!IsValid(Actor))
		{
			continue;
		}
		if (Actor->IsA<ABattlePokemonTransitionPresenterActor>())
		{
			++PresenterCount;
			PlacedPresenter = CastChecked<ABattlePokemonTransitionPresenterActor>(Actor);
		}
		else if (Actor->IsA(PlayerClass))
		{
			++PlayerCount;
			PlacedPlayer = CastChecked<ABattlePokemonTrainerActor>(Actor);
		}
		else if (Actor->IsA(TrainerClass))
		{
			++TrainerCount;
			PlacedTrainer = CastChecked<ABattlePokemonTrainerActor>(Actor);
		}
		else if (Actor->IsA(BallClass)) { ++BallCount; }
		else if (Actor->IsA(ExplosionClass)) { ++ExplosionCount; }
	}
	TestEqual(TEXT("FoundationMap has one shared transition controller"), PresenterCount, 1);
	TestEqual(TEXT("FoundationMap has one reusable player actor"), PlayerCount, 1);
	TestEqual(TEXT("FoundationMap has one reusable trainer actor"), TrainerCount, 1);
	TestEqual(TEXT("FoundationMap has two independent balls"), BallCount, 2);
	TestEqual(TEXT("FoundationMap has two independent explosions"), ExplosionCount, 2);
	if (!TestNotNull(TEXT("The placed controller is available"), PlacedPresenter)
		|| !TestNotNull(TEXT("The placed player is available"), PlacedPlayer)
		|| !TestNotNull(TEXT("The placed trainer is available"), PlacedTrainer))
	{
		return false;
	}
	TestTrue(TEXT("The controller owns its discovery tag"),
		PlacedPresenter->ActorHasTag(ABattlePokemonTransitionPresenterActor::PresenterActorTag));
	TestTrue(TEXT("The controller binds the placed player"),
		PlacedPresenter->BattlePokemonPlayer.Get() == PlacedPlayer);
	TestTrue(TEXT("The controller binds the placed trainer"),
		PlacedPresenter->BattlePokemonTrainer.Get() == PlacedTrainer);
	for (const EBattleSide Side : {EBattleSide::Player, EBattleSide::Opponent})
	{
		const ABattlePokemonBallActor* Ball = PlacedPresenter->GetBallActor(Side);
		const ABattlePokemonExplosionActor* Explosion = PlacedPresenter->GetExplosionActor(Side);
		if (!TestNotNull(TEXT("Controller binds independent ball"), Ball)
			|| !TestNotNull(TEXT("Controller binds independent explosion"), Explosion)) { return false; }
		TestTrue(TEXT("Ball uses its separately editable Blueprint"), Ball->IsA(BallClass));
		TestTrue(TEXT("Explosion uses its separately editable Blueprint"), Explosion->IsA(ExplosionClass));
		TestNull(TEXT("Ball is not attached to trainer"), Ball->GetAttachParentActor());
		TestNull(TEXT("Explosion is not attached to presenter"), Explosion->GetAttachParentActor());
		TestEqual(TEXT("Placed explosion keeps approved artwork"), Explosion->ReleaseBurstFlipbook.Get(), ReleaseBurstFlipbook);
		TestEqual(TEXT("Placed explosion has real editor preview"), Explosion->GetReleaseBurstComponent()->GetFlipbook(), ReleaseBurstFlipbook);
		TestTrue(TEXT("Placed ball has approved world visual"), Ball->HasWorldBallVisual());
		TestEqual(TEXT("Both placed balls keep approved artwork"), Ball->BallFlightFlipbook.Get(), BallDefaults->BallFlightFlipbook.Get());
		for (UPaperFlipbookComponent* Sprite : {Ball->GetBallFlightComponent(), Explosion->GetReleaseBurstComponent()})
		{
			TestTrue(TEXT("Saved independent visual has editor visibility"), Sprite->GetVisibleFlag());
			TestFalse(TEXT("Saved independent visual supports camera previews"), Sprite->bHiddenInGame);
		}
	}
	if (!TestNotNull(TEXT("The controller binds the main camera"), PlacedPresenter->GetBattleCamera())
		|| !TestNotNull(TEXT("The controller binds the switch camera"), PlacedPresenter->GetBattleSwitchCamera()))
	{
		return false;
	}
	TestNotEqual(TEXT("The two camera roles use different actors"),
		PlacedPresenter->GetBattleCamera(), PlacedPresenter->GetBattleSwitchCamera());
#if WITH_EDITOR
	TestEqual(TEXT("The controller is directly discoverable"),
		PlacedPresenter->GetActorLabel(), FString(TEXT("BattlePokemonTransitionController")));
	TestEqual(TEXT("The player is directly discoverable"),
		PlacedPlayer->GetActorLabel(), FString(TEXT("BattlePokemonPlayer")));
	TestEqual(TEXT("The trainer is directly discoverable"),
		PlacedTrainer->GetActorLabel(), FString(TEXT("BattlePokemonTrainer")));
	TestEqual(TEXT("The normal camera keeps its authored name"),
		PlacedPresenter->GetBattleCamera()->GetActorLabel(), FString(TEXT("BattleMainCamera")));
	TestEqual(TEXT("The transition camera keeps its authored name"),
		PlacedPresenter->GetBattleSwitchCamera()->GetActorLabel(), FString(TEXT("BattleSwitchCamera")));
#endif
	TestFalse(TEXT("Player feet have a finite authored world position"),
		PlacedPlayer->GetActorLocation().ContainsNaN());
	TestFalse(TEXT("Trainer feet have a finite authored world position"),
		PlacedTrainer->GetActorLocation().ContainsNaN());
	TestNotEqual(TEXT("Player and opponent keep separate authored positions"),
		PlacedPlayer->GetActorLocation(), PlacedTrainer->GetActorLocation());
	for (const ABattlePokemonTrainerActor* Actor : {PlacedPlayer, PlacedTrainer})
	{
		const FVector Scale = Actor->GetActorScale3D();
		TestFalse(TEXT("The saved trainer scale is finite"), Scale.ContainsNaN());
		TestTrue(TEXT("The saved trainer scale remains positive"), Scale.GetMin() > 0.0);
	}

	for (const ABattlePokemonTrainerActor* Actor : {PlacedPlayer, PlacedTrainer})
	{
		UPaperFlipbookComponent* Sprite = Actor->GetTrainerIdleComponent();
		if (TestNotNull(TEXT("The saved trainer sprite exists"), Sprite))
		{
			TestNotNull(TEXT("The saved trainer has an editor-visible flipbook"), Sprite->GetFlipbook());
			TestTrue(TEXT("The saved trainer enables editor visibility"), Sprite->GetVisibleFlag());
			TestFalse(TEXT("The saved trainer is visible in camera previews"), Sprite->bHiddenInGame);
			TestTrue(TEXT("The saved sprite remains at its feet-root origin"),
				Sprite->GetRelativeLocation().IsNearlyZero());
		}
	}
	FString ConfigurationError;
	TestTrue(TEXT("The placed controller has complete camera and actor bindings"),
		PlacedPresenter->IsConfigured(ConfigurationError));
	if (!ConfigurationError.IsEmpty())
	{
		AddError(ConfigurationError);
	}
	return true;
}

#endif
