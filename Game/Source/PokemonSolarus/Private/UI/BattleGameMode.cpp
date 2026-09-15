#include "UI/BattleGameMode.h"

#include "Battle/BattleDataTableRuntimeSource.h"
#include "Battle/BattleDecision.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleRuntimeSource.h"
#include "Battle/BattleSnapshot.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "UI/BattleEndTurnFeedbackQueue.h"
#include "UI/BattleHUDDisplayState.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePlayerController.h"
#include "UI/BattlePokemonFieldPresentation.h"
#include "UI/BattlePokemonFieldSpriteCatalog.h"
#include "UI/BattlePokemonTransitionCoordinator.h"
#include "UI/BattlePresentationAdapter.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattleGameMode, Log, All);

namespace BattleGameModePrivate
{
	const TCHAR* DefaultBattleRuntimeScenarioPath =
		TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario");
}

ABattleGameMode::ABattleGameMode()
{
	PlayerControllerClass = ABattlePlayerController::StaticClass();
	DefaultPawnClass = nullptr;
	SpectatorClass = nullptr;
	bStartPlayersAsSpectators = true;
	BattleRuntimeScenarioTable = TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(BattleGameModePrivate::DefaultBattleRuntimeScenarioPath));
	PokemonFieldPresentation = MakeShared<FBattlePokemonFieldPresentation>();
	BattleFieldSpriteCatalog = TSoftObjectPtr<UBattlePokemonFieldSpriteCatalog>(
		FSoftObjectPath(TEXT("/Game/Art/Pokemon/DA_BattleFieldSprites.DA_BattleFieldSprites")));
}

ABattleGameMode::~ABattleGameMode() = default;

void ABattleGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (!InitializeBattleRuntime())
	{
		if (ABattlePlayerController* PlayerController = BattlePlayerController.Get())
		{
			DisableInvalidPresentation(*PlayerController);
		}
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (ABattlePlayerController* PlayerController =
			Cast<ABattlePlayerController>(World->GetFirstPlayerController()))
		{
			AttachToBattlePlayerController(*PlayerController);
		}
	}
}

void ABattleGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelPokemonTransition();
	DetachFromBattlePlayerController();
	ResetBattleRuntime();
	BattleRuntimeSource.Reset();
	Super::EndPlay(EndPlayReason);
}

void ABattleGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (ABattlePlayerController* BattleController =
		Cast<ABattlePlayerController>(NewPlayer))
	{
		AttachToBattlePlayerController(*BattleController);
	}
}

void ABattleGameMode::Logout(AController* Exiting)
{
	const bool bActiveBattleControllerIsExiting =
		BattlePlayerController.Get() == Exiting;
	Super::Logout(Exiting);
	if (!bActiveBattleControllerIsExiting)
	{
		return;
	}

	DetachFromBattlePlayerController();
	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator Iterator =
			World->GetPlayerControllerIterator(); Iterator; ++Iterator)
		{
			ABattlePlayerController* Candidate =
				Cast<ABattlePlayerController>(Iterator->Get());
			if (IsValid(Candidate) && Candidate != Exiting)
			{
				AttachToBattlePlayerController(*Candidate);
				return;
			}
		}
	}
}

void ABattleGameMode::EnsureBattleRuntimeSource()
{
	if (!BattleRuntimeSource)
	{
		BattleRuntimeSource = MakeUnique<FBattleDataTableRuntimeSource>(
			BattleRuntimeScenarioTable);
	}
}

bool ABattleGameMode::InitializeBattleRuntime()
{
	if (BattleEngine && LocalTrainerId.IsValid()
		&& BattleDisplayNames.IsValid()
		&& BattleItemDisplays.IsValid()
		&& BattleMoveDisplays.IsValid())
	{
		return true;
	}

	ResetBattleRuntime();
	EnsureBattleRuntimeSource();
	FBattleRuntimeBundle Bundle;
	FString SetupError;
	if (!TryCreateStartedRuntimeBundle(Bundle, SetupError))
	{
		UE_LOG(LogBattleGameMode, Error,
			TEXT("The Battle runtime could not initialize: %s"), *SetupError);
		return false;
	}

	BattleEngine = MoveTemp(Bundle.Engine);
	LocalTrainerId = Bundle.LocalTrainerId;
	BattleDisplayNames = MoveTemp(Bundle.DisplayNames);
	BattleItemDisplays = MoveTemp(Bundle.ItemDisplays);
	BattleMoveDisplays = MoveTemp(Bundle.MoveDisplays);
	if (!TryInitializePlayerBattleDisplayOrder(SetupError))
	{
		UE_LOG(LogBattleGameMode, Error,
			TEXT("The Battle display order could not initialize: %s"), *SetupError);
		ResetBattleRuntime();
		return false;
	}
	ResetPresentedRequest();
	if (ABattlePlayerController* PlayerController = BattlePlayerController.Get())
	{
		if (PlayerController->IsBattleHUDAvailable())
		{
			BindBattleHUDCommandRequest(*PlayerController);
			RefreshBattleHUDPresentation();
		}
	}
	return true;
}

bool ABattleGameMode::TryCreateStartedRuntimeBundle(
	FBattleRuntimeBundle& OutBundle,
	FString& OutError) const
{
	OutBundle.Reset();
	OutError.Reset();
	if (!BattleRuntimeSource)
	{
		OutError = TEXT("No Battle runtime source is configured.");
		return false;
	}
	FBattleSelectionError RuntimeError;
	if (!BattleRuntimeSource->TryCreateInitialBattle(OutBundle, RuntimeError))
	{
		OutError = RuntimeError.Diagnostic;
		return false;
	}
	if (!OutBundle.IsValid())
	{
		OutBundle.Reset();
		OutError = TEXT("The runtime source returned an invalid Battle bundle.");
		return false;
	}

	FBattleRejection Rejection;
	if (!OutBundle.Engine->TryBeginActionDecisionSequence(Rejection))
	{
		OutBundle.Reset();
		OutError = FString::Printf(
			TEXT("The Battle runtime could not enter command selection (rejection %d)."),
			static_cast<int32>(Rejection.Reason));
		return false;
	}
	return true;
}

void ABattleGameMode::ResetBattleRuntime()
{
	CancelPokemonTransition();
	BattleEngine.Reset();
	LocalTrainerId = FTrainerId();
	BattleDisplayNames.Reset();
	BattleItemDisplays.Reset();
	BattleMoveDisplays.Reset();
	DisplayedPlayerBattlerId = FBattlerId();
	DisplayedOpponentBattlerId = FBattlerId();
	bBattleTurnInProgress = false;
	bAwaitingBagUseFeedback = false;
	bAwaitingFightActionFeedback = false;
	bAwaitingPokemonSwitchFeedback = false;
	bAwaitingInitialPokemonDeployment = false;
	bInitialPokemonDeploymentComplete = false;
	bAwaitingEndTurnSpecialEffectFeedback = false;
	bAwaitingMandatoryReplacementSelection = false;
	PendingBattleFeedbackMessages.Reset();
	PendingEndTurnSpecialEffectFeedback.Reset();
	if (PokemonFieldPresentation)
	{
		PokemonFieldPresentation->Reset();
	}
	PlayerBattleDisplayOrder.Reset();
	bBattleRuntimeFailed = false;
	ResetPresentedRequest();
}

void ABattleGameMode::SetBattleRuntimeSourceForTesting(
	TUniquePtr<IBattleRuntimeSource>&& RuntimeSource)
{
	ResetBattleRuntime();
	BattleRuntimeSource = MoveTemp(RuntimeSource);
}

void ABattleGameMode::AttachToBattlePlayerController(
	ABattlePlayerController& PlayerController)
{
	if (BattlePlayerController.Get() != &PlayerController)
	{
		DetachFromBattlePlayerController();
		BattlePlayerController = &PlayerController;
		ResetPresentedRequest();
		BattleHUDAvailableHandle =
			PlayerController.GetBattleHUDAvailableNativeDelegate().AddUObject(
				this, &ABattleGameMode::HandleBattleHUDAvailable);
	}

	if (BattleEngine && BattleDisplayNames.IsValid()
		&& PlayerController.IsBattleHUDAvailable())
	{
		BindBattleHUDCommandRequest(PlayerController);
		RefreshBattleHUDPresentation();
	}
}

void ABattleGameMode::DetachFromBattlePlayerController()
{
	if (PokemonTransitionCoordinator && PokemonTransitionCoordinator->IsActive())
	{
		PokemonTransitionCoordinator->CompleteImmediately();
	}
	UnbindBattleHUDCommandRequest();
	if (ABattlePlayerController* PlayerController = BattlePlayerController.Get())
	{
		PlayerController->DisableBattleHUDInputPreservingPresentation();
		if (BattleHUDAvailableHandle.IsValid())
		{
			PlayerController->GetBattleHUDAvailableNativeDelegate().Remove(
				BattleHUDAvailableHandle);
		}
	}
	BattleHUDAvailableHandle.Reset();
	BattlePlayerController.Reset();
	ResetPresentedRequest();
}

void ABattleGameMode::HandleBattleHUDAvailable(
	ABattlePlayerController& PlayerController)
{
	if (BattlePlayerController.Get() != &PlayerController)
	{
		return;
	}

	BindBattleHUDCommandRequest(PlayerController);
	if (PokemonTransitionCoordinator && PokemonTransitionCoordinator->IsActive())
	{
		PokemonTransitionCoordinator->RebindHUD(BoundBattleHUD.Get());
		PokemonTransitionCoordinator->CompleteImmediately();
		return;
	}
	if (bAwaitingBagUseFeedback || bAwaitingFightActionFeedback
		|| bAwaitingPokemonSwitchFeedback
		|| bAwaitingInitialPokemonDeployment
		|| bAwaitingEndTurnSpecialEffectFeedback
		|| bAwaitingMandatoryReplacementSelection)
	{
		FailBattleRuntime(
			TEXT("The Battle HUD was reconstructed during Battle feedback and cannot safely replay it."));
		return;
	}
	ResetPresentedRequest();
	RefreshBattleHUDPresentation();
}

void ABattleGameMode::BindBattleHUDCommandRequest(
	ABattlePlayerController& PlayerController)
{
	UBattleHUDWidget* HUD = PlayerController.GetBattleHUDWidget();
	if (!PlayerController.IsBattleHUDAvailable() || !IsValid(HUD))
	{
		UnbindBattleHUDCommandRequest();
		return;
	}
	if (BoundBattleHUD.Get() == HUD)
	{
		return;
	}

	UnbindBattleHUDCommandRequest();
	BoundBattleHUD = HUD;
	HUD->OnCommandRequested.AddUniqueDynamic(
		this,
		&ABattleGameMode::HandleBattleCommandRequested);
	HUD->GetMoveSelectionRequestedNativeDelegate().AddUObject(
		this,
		&ABattleGameMode::HandleBattleMoveSelectionRequested);
	HUD->GetMoveSelectionCanceledNativeDelegate().AddUObject(
		this,
		&ABattleGameMode::HandleBattleMoveSelectionCanceled);
	HUD->GetMoveSelectionErrorNativeDelegate().AddUObject(
		this,
		&ABattleGameMode::HandleBattleMoveSelectionError);
	HUD->GetBagUseRequestedNativeDelegate().AddUObject(
		this,
		&ABattleGameMode::HandleBattleBagUseRequested);
	HUD->GetPokemonSwitchRequestedNativeDelegate().AddUObject(
		this,
		&ABattleGameMode::HandleBattlePokemonSwitchRequested);
	HUD->GetFeedbackAcknowledgedNativeDelegate().AddUObject(
		this,
		&ABattleGameMode::HandleBattleFeedbackAcknowledged);
}

void ABattleGameMode::UnbindBattleHUDCommandRequest()
{
	if (UBattleHUDWidget* HUD = BoundBattleHUD.Get())
	{
		HUD->OnCommandRequested.RemoveDynamic(
			this,
			&ABattleGameMode::HandleBattleCommandRequested);
		HUD->GetMoveSelectionRequestedNativeDelegate().RemoveAll(this);
		HUD->GetMoveSelectionCanceledNativeDelegate().RemoveAll(this);
		HUD->GetMoveSelectionErrorNativeDelegate().RemoveAll(this);
		HUD->GetBagUseRequestedNativeDelegate().RemoveAll(this);
		HUD->GetPokemonSwitchRequestedNativeDelegate().RemoveAll(this);
		HUD->GetFeedbackAcknowledgedNativeDelegate().RemoveAll(this);
	}
	BoundBattleHUD.Reset();
}
