#include "UI/BattleGameMode.h"

#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleSnapshot.h"
#include "Engine/World.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePokemonFieldPresentation.h"
#include "UI/BattlePokemonFieldSpriteCatalog.h"
#include "UI/BattlePokemonTransitionCoordinator.h"
#include "UI/BattlePokemonTransitionPresenter.h"
#include "UI/BattlePokemonTransitionSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattleGameModePokemonTransition, Log, All);

void FBattlePokemonTransitionCoordinatorDeleter::operator()(
	FBattlePokemonTransitionCoordinator* Coordinator) const
{
	delete Coordinator;
}

namespace BattleGameModePokemonTransitionPrivate
{
	const FBattleObservedBattler* FindBattler(
		const FBattleSnapshot& Primary,
		const FBattleSnapshot& Fallback,
		const FBattlerId BattlerId)
	{
		const FBattleObservedBattler* Battler = Primary.FindObservedBattler(BattlerId);
		return Battler ? Battler : Fallback.FindObservedBattler(BattlerId);
	}

	bool HasTargetEvent(
		const TConstArrayView<FBattleEvent> Events,
		const EBattleEventType Type,
		const FBattlerId BattlerId)
	{
		return Events.ContainsByPredicate(
			[Type, BattlerId](const FBattleEvent& Event)
			{
				return Event.GetType() == Type
					&& Event.GetTargets().ContainsByPredicate(
						[BattlerId](const FBattleEventTarget& Target)
						{
							return Target.BattlerId == BattlerId;
						});
			});
	}
}

bool ABattleGameMode::TryBuildPokemonTransitionRequest(
	const FBattleSnapshot& BeforeSnapshot,
	const FBattleSnapshot& AfterSnapshot,
	const TConstArrayView<FBattleEvent> Events,
	const FBattlerId OutgoingBattlerId,
	const FBattlerId IncomingBattlerId,
	const bool bIncludeRecall,
	FBattlePokemonTransitionRequest& OutRequest,
	FString& OutError) const
{
	using namespace BattleGameModePokemonTransitionPrivate;
	OutRequest = FBattlePokemonTransitionRequest();
	OutError.Reset();
	const FBattleObservedBattler* Incoming = FindBattler(
		AfterSnapshot, BeforeSnapshot, IncomingBattlerId);
	if (!BattleDisplayNames.IsValid() || !BeforeSnapshot.IsValid()
		|| !AfterSnapshot.IsValid() || !Incoming || !IncomingBattlerId.IsValid()
		|| !HasTargetEvent(Events, EBattleEventType::EnteredActiveSlot, IncomingBattlerId)
		|| !HasTargetEvent(Events, EBattleEventType::Switched, IncomingBattlerId))
	{
		OutError = TEXT("The Pokemon transition lacks its validated incoming switch facts.");
		return false;
	}

	FText IncomingName;
	if (!BattleDisplayNames->TryResolveSpeciesName(
		Incoming->OwnSpeciesFormId, IncomingName))
	{
		OutError = TEXT("The incoming Pokemon transition name could not be resolved.");
		return false;
	}

	FBattlePokemonTransitionLeg Leg;
	Leg.Side = Incoming->TrainerId == LocalTrainerId
		? EBattleSide::Player : EBattleSide::Opponent;
	Leg.IncomingSpeciesFormId = Incoming->OwnSpeciesFormId;
	Leg.SendOutText = FText::Format(NSLOCTEXT(
		"BattleGameModeSwitchFlow", "SendOut", "Go! {0}!"), IncomingName);
	Leg.bIncludeRecall = bIncludeRecall;
	if (bIncludeRecall)
	{
		const FBattleObservedBattler* Outgoing = FindBattler(
			BeforeSnapshot, AfterSnapshot, OutgoingBattlerId);
		FText OutgoingName;
		if (!Outgoing || !OutgoingBattlerId.IsValid()
			|| !HasTargetEvent(
				Events, EBattleEventType::LeftActiveSlot, OutgoingBattlerId)
			|| !BattleDisplayNames->TryResolveSpeciesName(
				Outgoing->OwnSpeciesFormId, OutgoingName))
		{
			OutError = TEXT("The voluntary transition lacks its validated outgoing switch facts.");
			return false;
		}
		Leg.RecallText = FText::Format(NSLOCTEXT(
			"BattleGameModeSwitchFlow", "Recall", "Come back, {0}!"),
			OutgoingName);
	}

	OutRequest.Legs.Add(MoveTemp(Leg));
	return OutRequest.IsValid(OutError);
}

bool ABattleGameMode::TryStartInitialPokemonDeployment(
	const FBattleSnapshot& Snapshot,
	const FBattlerId PlayerBattlerId,
	const FBattlerId OpponentBattlerId,
	FString& OutError)
{
	FBattlePokemonTransitionRequest Request;
	return TryBuildInitialPokemonDeploymentRequest(
		Snapshot,
		PlayerBattlerId,
		OpponentBattlerId,
		Request,
		OutError)
		&& TryStartPokemonTransition(Request, true, OutError);
}

bool ABattleGameMode::TryBuildInitialPokemonDeploymentRequest(
	const FBattleSnapshot& Snapshot,
	const FBattlerId PlayerBattlerId,
	const FBattlerId OpponentBattlerId,
	FBattlePokemonTransitionRequest& OutRequest,
	FString& OutError) const
{
	OutRequest = FBattlePokemonTransitionRequest();
	OutError.Reset();
	const FBattleObservedBattler* Player = Snapshot.FindObservedBattler(
		PlayerBattlerId);
	const FBattleObservedBattler* Opponent = Snapshot.FindObservedBattler(
		OpponentBattlerId);
	FText PlayerName;
	FText OpponentName;
	if (!Snapshot.IsValid() || !BattleDisplayNames.IsValid()
		|| !Player || !Opponent
		|| Player->TrainerId != LocalTrainerId
		|| Opponent->TrainerId == LocalTrainerId
		|| !BattleDisplayNames->TryResolveSpeciesName(
			Player->OwnSpeciesFormId, PlayerName)
		|| !BattleDisplayNames->TryResolveSpeciesName(
			Opponent->OwnSpeciesFormId, OpponentName))
	{
		OutError = TEXT("The validated starting snapshot cannot compose initial deployment.");
		return false;
	}

	OutRequest.bInitialDeployment = true;
	FBattlePokemonTransitionLeg& OpponentLeg = OutRequest.Legs.AddDefaulted_GetRef();
	OpponentLeg.Side = EBattleSide::Opponent;
	OpponentLeg.IncomingSpeciesFormId = Opponent->OwnSpeciesFormId;
	OpponentLeg.SendOutText = FText::Format(NSLOCTEXT(
		"BattleGameModePokemonTransition", "OpponentInitialSendOut",
		"The opposing trainer sent out {0}!"), OpponentName);
	FBattlePokemonTransitionLeg& PlayerLeg = OutRequest.Legs.AddDefaulted_GetRef();
	PlayerLeg.Side = EBattleSide::Player;
	PlayerLeg.IncomingSpeciesFormId = Player->OwnSpeciesFormId;
	PlayerLeg.SendOutText = FText::Format(NSLOCTEXT(
		"BattleGameModePokemonTransition", "PlayerInitialSendOut",
		"Go! {0}!"), PlayerName);
	return OutRequest.IsValid(OutError);
}

bool ABattleGameMode::TryEnsurePokemonTransitionCoordinator(FString& OutError)
{
	OutError.Reset();
	UWorld* World = GetWorld();
	UBattleHUDWidget* HUD = BoundBattleHUD.Get();
	if (!World || !HUD)
	{
		OutError = TEXT("The Pokemon transition requires the active world and bound HUD.");
		return false;
	}
	if (!PokemonTransitionPresenter)
	{
		PokemonTransitionPresenter = NewObject<UBattlePokemonTransitionPresenter>(this);
	}
	if (PokemonTransitionPresenter)
	{
		PokemonTransitionPresenter->Initialize(*World, PokemonFieldPresentation);
	}
	if (PokemonTransitionCoordinator)
	{
		PokemonTransitionCoordinator->RebindHUD(HUD);
		PokemonTransitionCoordinator->SetPresenter(PokemonTransitionPresenter);
		return true;
	}

	FBattlePokemonTransitionTimingPolicy TimingPolicy;
	const UBattlePokemonTransitionSettings* Settings =
		GetDefault<UBattlePokemonTransitionSettings>();
	if (!Settings
		|| !Settings->TryGetValidatedTimingPolicy(TimingPolicy, OutError))
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The Battle Transition Project Settings are unavailable.");
		}
		return false;
	}
	PokemonTransitionCoordinator.Reset(new FBattlePokemonTransitionCoordinator(
		*World, HUD, PokemonTransitionPresenter, TimingPolicy));
	return true;
}

bool ABattleGameMode::TryStartPokemonTransition(
	const FBattlePokemonTransitionRequest& Request,
	const bool bInitialDeployment,
	FString& OutError)
{
	if (!TryEnsurePokemonTransitionCoordinator(OutError)
		|| PokemonTransitionCoordinator->IsActive())
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("A Pokemon transition is already active.");
		}
		return false;
	}
	if (PokemonFieldPresentation)
	{
		PokemonFieldPresentation->SetCatalog(BattleFieldSpriteCatalog.LoadSynchronous());
	}

	if (bInitialDeployment)
	{
		bAwaitingInitialPokemonDeployment = true;
	}
	else
	{
		bAwaitingPokemonSwitchFeedback = true;
	}
	FBattlePokemonTransitionRequest ResolvedRequest = Request;
	if (const UBattlePokemonTransitionSettings* Settings =
		GetDefault<UBattlePokemonTransitionSettings>())
	{
		ResolvedRequest.bAnimationsEnabled = Settings->AreBattleAnimationsEnabled();
	}
	TWeakObjectPtr<ABattleGameMode> WeakThis(this);
	if (!PokemonTransitionCoordinator->Start(
		ResolvedRequest,
		[WeakThis, bInitialDeployment]()
		{
			if (ABattleGameMode* GameMode = WeakThis.Get())
			{
				GameMode->HandlePokemonTransitionCompleted(bInitialDeployment);
			}
		},
		OutError))
	{
		bAwaitingInitialPokemonDeployment = false;
		if (!bInitialDeployment)
		{
			bAwaitingPokemonSwitchFeedback = false;
		}
		return false;
	}
	return true;
}

void ABattleGameMode::HandlePokemonTransitionCompleted(
	const bool bInitialDeployment)
{
	if (bInitialDeployment)
	{
		if (!bAwaitingInitialPokemonDeployment)
		{
			return;
		}
		bAwaitingInitialPokemonDeployment = false;
		bInitialPokemonDeploymentComplete = true;
	}
	else
	{
		if (!bAwaitingPokemonSwitchFeedback)
		{
			return;
		}
		bAwaitingPokemonSwitchFeedback = false;
	}

	if (bBattleRuntimeFailed)
	{
		return;
	}
	if (bBattleTurnInProgress)
	{
		FailBattleRuntime(
			TEXT("The Pokemon transition completed re-entrantly during Battle turn processing."));
		return;
	}

	TGuardValue<bool> TurnGuard(bBattleTurnInProgress, true);
	if (bInitialDeployment)
	{
		ResetPresentedRequest();
		if (!RefreshBattleHUDPresentation())
		{
			FailBattleRuntime(TEXT("The first command could not be exposed after initial deployment."));
		}
		else
		{
			TryConsumeReadyDebugSelection();
		}
		return;
	}

	FString Error;
	if (!TryContinueFightTurnAfterFeedback(Error))
	{
		FailBattleRuntime(Error.IsEmpty()
			? TEXT("The Battle turn could not continue after Pokemon transition.")
			: Error);
	}
}

void ABattleGameMode::CancelPokemonTransition()
{
	if (PokemonTransitionCoordinator)
	{
		PokemonTransitionCoordinator->Teardown();
		PokemonTransitionCoordinator.Reset();
	}
	if (PokemonTransitionPresenter)
	{
		PokemonTransitionPresenter->ResetPresentation();
	}
	bAwaitingInitialPokemonDeployment = false;
	bAwaitingPokemonSwitchFeedback = false;
}
