#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleDataTableRuntimeSource.h"
#include "Battle/BattleDecision.h"
#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleRuntimeSource.h"
#include "BattleProductionPlaySessionTestSupport.h"
#include "BattleTestFactories.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/WidgetSwitcher.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattleCommandWidget.h"
#include "UI/BattleGameMode.h"
#include "UI/BattleHUDDisplayState.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattleInfoWidget.h"
#include "UI/BattleMoveSelectorWidget.h"
#include "UI/BattlePlayerController.h"
#include "UI/BattlePokemonHealthPanel.h"
#include "UObject/UObjectGlobals.h"

class FBattleRuntimePresentationTestFixture
{
public:
	static void Attach(
		ABattleGameMode& GameMode,
		ABattlePlayerController& PlayerController)
	{
		GameMode.AttachToBattlePlayerController(PlayerController);
	}

	static bool HasPresentedRequest(const ABattleGameMode& GameMode)
	{
		return GameMode.bHasPresentedRequest;
	}

	static uint64 GetPresentedStateVersion(const ABattleGameMode& GameMode)
	{
		return GameMode.PresentedStateVersion;
	}

	static uint64 GetPresentedHUDGeneration(const ABattleGameMode& GameMode)
	{
		return GameMode.PresentedHUDGeneration;
	}

	static bool IsSamePresentedRequest(
		const ABattleGameMode& GameMode,
		const FBattleDecisionRequest& Request,
		const uint64 HUDGeneration)
	{
		return GameMode.IsSamePresentedRequest(Request, HUDGeneration);
	}

	static void RememberPresentedRequest(
		ABattleGameMode& GameMode,
		const FBattleDecisionRequest& Request,
		const uint64 HUDGeneration)
	{
		GameMode.RememberPresentedRequest(Request, HUDGeneration);
	}

	static bool Refresh(ABattleGameMode& GameMode)
	{
		return GameMode.RefreshBattleHUDPresentation();
	}

	static void SetRuntimeSource(
		ABattleGameMode& GameMode,
		TUniquePtr<IBattleRuntimeSource>&& RuntimeSource)
	{
		GameMode.SetBattleRuntimeSourceForTesting(MoveTemp(RuntimeSource));
	}

	static bool InitializeRuntime(ABattleGameMode& GameMode)
	{
		return GameMode.InitializeBattleRuntime();
	}

	static FBattleEngine* GetEngine(ABattleGameMode& GameMode)
	{
		return GameMode.BattleEngine.Get();
	}

	static TSharedPtr<const IBattleDisplayNameResolver> GetDisplayNames(
		const ABattleGameMode& GameMode)
	{
		return GameMode.BattleDisplayNames;
	}

	static void SetDisplayNames(
		ABattleGameMode& GameMode,
		TSharedPtr<const IBattleDisplayNameResolver> DisplayNames)
	{
		GameMode.BattleDisplayNames = MoveTemp(DisplayNames);
	}

	static void PrepareHealthPanel(
		UBattlePokemonHealthPanel& Panel,
		const bool bStructurallyReady = true)
	{
		Panel.Text_PokemonName = bStructurallyReady
			? NewObject<UTextBlock>(&Panel)
			: nullptr;
		Panel.ProgressBar_HP = bStructurallyReady
			? NewObject<UProgressBar>(&Panel)
			: nullptr;
		Panel.Text_HPValue = bStructurallyReady
			? NewObject<UTextBlock>(&Panel)
			: nullptr;
		Panel.bNativeConstructed = bStructurallyReady;
	}

	static void PrepareHUD(
		UBattleHUDWidget& HUD,
		UBattleCommandWidget* CommandUI,
		UBattleMoveSelectorWidget* MoveSelector,
		UBattlePokemonHealthPanel* PlayerHealthPanel,
		UBattlePokemonHealthPanel* OpponentHealthPanel)
	{
		HUD.CommandUI = CommandUI;
		HUD.MoveSelector = MoveSelector;
		HUD.HealthPanel_Player = PlayerHealthPanel;
		HUD.HealthPanel_Opponent = OpponentHealthPanel;
		HUD.BattleInfo = PrepareBattleInfo(HUD);
		HUD.LastValidatedDisplayState = FBattleHUDDisplayState();
		HUD.bNativeConstructed = true;
		HUD.bHasValidatedDisplayState = false;
		HUD.bPresentationVisible = false;
		HUD.bCommandInputEnabled = false;
		HUD.SetVisibility(ESlateVisibility::Collapsed);
	}

	static UHorizontalBox* PrepareStatStageRow(UObject& Outer)
	{
		UHorizontalBox* Row = NewObject<UHorizontalBox>(&Outer);
		Row->AddChildToHorizontalBox(NewObject<UTextBlock>(Row));
		for (int32 IndicatorIndex = 0;
			IndicatorIndex < FBattleStatStages::MaximumStage;
			++IndicatorIndex)
		{
			UUserWidget* Indicator = NewObject<UUserWidget>(Row, LoadClass<UUserWidget>(nullptr,
				TEXT("/Game/UI/Battle/WBP_BattleStatIndicator.WBP_BattleStatIndicator_C")));
			Indicator->Initialize();
			Row->AddChildToHorizontalBox(Indicator);
		}
		return Row;
	}

	static UBattleInfoWidget* PrepareBattleInfo(UObject& Outer)
	{
		UBattleInfoWidget* BattleInfo = NewObject<UBattleInfoWidget>(&Outer);
		BattleInfo->HealthPanel_SelectedPokemon = NewObject<UBattlePokemonHealthPanel>(BattleInfo,
			LoadClass<UBattlePokemonHealthPanel>(nullptr,
				TEXT("/Game/UI/Battle/WBP_BattlePokemonHealthPanel.WBP_BattlePokemonHealthPanel_C")));
		PrepareHealthPanel(*BattleInfo->HealthPanel_SelectedPokemon);
		BattleInfo->Image_SelectedPokemon = NewObject<UImage>(BattleInfo);
		BattleInfo->Image_TypeBadge1 = NewObject<UImage>(BattleInfo);
		BattleInfo->Image_TypeBadge2 = NewObject<UImage>(BattleInfo);
		BattleInfo->Text_BattleInfoLeftArrow = NewObject<UTextBlock>(BattleInfo);
		BattleInfo->Text_BattleInfoRightArrow = NewObject<UTextBlock>(BattleInfo);
		BattleInfo->Stat_Attack = PrepareStatStageRow(*BattleInfo);
		BattleInfo->Stat_Defense = PrepareStatStageRow(*BattleInfo);
		BattleInfo->Stat_SpAttack = PrepareStatStageRow(*BattleInfo);
		BattleInfo->Stat_SpDefense = PrepareStatStageRow(*BattleInfo);
		BattleInfo->Stat_Speed = PrepareStatStageRow(*BattleInfo);
		BattleInfo->Stat_Accuracy = PrepareStatStageRow(*BattleInfo);
		BattleInfo->Stat_Evasiveness = PrepareStatStageRow(*BattleInfo);
		return BattleInfo;
	}

	static void RefreshBattleInfoForTarget(
		UBattleHUDWidget& HUD,
		const int32 TargetIndex)
	{
		HUD.BattleInfoVisibleTargetIndex = TargetIndex;
		HUD.RefreshBattleInfoProjection();
	}

	static FString GetBattleInfoStatIndicator(
		const UBattleHUDWidget& HUD,
		const EBattleStat Stat,
		const int32 IndicatorIndex)
	{
		const UBattleInfoWidget* BattleInfo = HUD.BattleInfo;
		if (!BattleInfo)
		{
			return FString();
		}

		const UHorizontalBox* Row = nullptr;
		switch (Stat)
		{
		case EBattleStat::Attack:
			Row = BattleInfo->Stat_Attack;
			break;
		case EBattleStat::Defense:
			Row = BattleInfo->Stat_Defense;
			break;
		case EBattleStat::SpecialAttack:
			Row = BattleInfo->Stat_SpAttack;
			break;
		case EBattleStat::SpecialDefense:
			Row = BattleInfo->Stat_SpDefense;
			break;
		case EBattleStat::Speed:
			Row = BattleInfo->Stat_Speed;
			break;
		case EBattleStat::Accuracy:
			Row = BattleInfo->Stat_Accuracy;
			break;
		case EBattleStat::Evasion:
			Row = BattleInfo->Stat_Evasiveness;
			break;
		default:
			return FString();
		}
		if (!Row || IndicatorIndex < 1 || IndicatorIndex >= Row->GetChildrenCount())
		{
			return FString();
		}
		const UUserWidget* Indicator = Cast<UUserWidget>(Row->GetChildAt(IndicatorIndex));
		const UWidgetSwitcher* Switch = Indicator ? Cast<UWidgetSwitcher>(
			Indicator->GetWidgetFromName(TEXT("Switch_Indicator"))) : nullptr;
		return !Switch ? FString() : Switch->GetActiveWidgetIndex() == 1 ? TEXT("↑")
			: Switch->GetActiveWidgetIndex() == 2 ? TEXT("↓") : TEXT("·");
	}

	static FString GetBattleInfoHealthText(const UBattleHUDWidget& HUD)
	{
		const UBattlePokemonHealthPanel* Panel = HUD.BattleInfo
			? HUD.BattleInfo->HealthPanel_SelectedPokemon.Get() : nullptr;
		return Panel && Panel->Text_HPValue
			&& Panel->Text_HPValue->GetVisibility() == ESlateVisibility::Visible
			? Panel->Text_HPValue->GetText().ToString() : FString();
	}

	static void RemoveRequiredBinding(
		UBattleHUDWidget& HUD,
		const int32 BindingIndex)
	{
		switch (BindingIndex)
		{
		case 0:
			HUD.CommandUI = nullptr;
			break;
		case 1:
			HUD.MoveSelector = nullptr;
			break;
		case 2:
			HUD.HealthPanel_Player = nullptr;
			break;
		case 3:
			HUD.HealthPanel_Opponent = nullptr;
			break;
		case 4:
			HUD.BattleInfo = nullptr;
			break;
		case 5:
			HUD.BattleInfo->HealthPanel_SelectedPokemon = nullptr;
			break;
		case 6:
			HUD.BattleInfo->Image_SelectedPokemon = nullptr;
			break;
		case 7:
			HUD.BattleInfo->Text_BattleInfoLeftArrow = nullptr;
			break;
		case 8:
			HUD.BattleInfo->Text_BattleInfoRightArrow = nullptr;
			break;
		case 9:
			HUD.BattleInfo->Stat_Attack = nullptr;
			break;
		case 10:
			HUD.BattleInfo->Stat_Defense = nullptr;
			break;
		case 11:
			HUD.BattleInfo->Stat_SpAttack = nullptr;
			break;
		case 12:
			HUD.BattleInfo->Stat_SpDefense = nullptr;
			break;
		case 13:
			HUD.BattleInfo->Stat_Speed = nullptr;
			break;
		case 14:
			HUD.BattleInfo->Stat_Accuracy = nullptr;
			break;
		case 15:
			HUD.BattleInfo->Stat_Evasiveness = nullptr;
			break;
		default:
			HUD.bNativeConstructed = false;
			break;
		}
	}
};

namespace BattleRuntimePresentationTests
{
	using BattleTest::MakeActiveSlotId;
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;

	FBattleDecisionRequest MakeActionRequest(const uint64 StateVersion)
	{
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = StateVersion;
		Spec.RequestKind = EBattleDecisionRequestKind::Action;
		Spec.DecisionOwnerTrainerId = MakeNumericId<FTrainerId>(1);
		Spec.ActingBattlerId = MakeNumericId<FBattlerId>(11);
		Spec.ActingSlotId = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		Spec.LegalActionKinds.Add(EBattleActionKind::ScriptedEnd);

		FBattleDecisionRequest Request;
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(Spec, Request, Rejection));
		return Request;
	}

	class FScopedNativeTestWorld
	{
	public:
		bool Initialize(FAutomationTestBase& Test)
		{
			if (!WorldWrapper.CreateTestWorld(EWorldType::Game))
			{
				WorldWrapper.ForwardErrorMessages(&Test);
				return false;
			}
			return WorldWrapper.GetTestWorld() != nullptr;
		}

		template <typename ActorType>
		ActorType* SpawnActor()
		{
			UWorld* World = WorldWrapper.GetTestWorld();
			return World ? World->SpawnActor<ActorType>() : nullptr;
		}

	private:
		FTestWorldWrapper WorldWrapper;
	};

	FBattleCommandDisplayState MakeActiveDisplayState()
	{
		FBattleCommandDisplayState State;
		State.NormalPrompt = FText::FromString(TEXT("Choose a command."));
		State.Fight.bAvailable = true;
		State.Bag.bAvailable = true;
		State.Pokemon.bAvailable = true;
		State.Run.bAvailable = true;
		return State;
	}

	FBattleHUDDisplayState MakeValidHUDDisplayState()
	{
		FBattleHUDDisplayState State;
		State.Player.PokemonName = FText::FromString(TEXT("Charizard"));
		State.Player.CurrentHP = 153;
		State.Player.MaxHP = 153;
		State.Opponent.PokemonName = FText::FromString(TEXT("Venusaur"));
		State.Opponent.CurrentHP = 155;
		State.Opponent.MaxHP = 155;
		State.Command = MakeActiveDisplayState();
		return State;
	}

	FBattleMoveSelectorProjection MakeValidMoveProjection()
	{
		const FMoveId MoveId =
			MakeDefinitionId<FMoveId>(TEXT("Move.Step1.HUDAtomic"));
		const FActiveSlotId Target = MakeActiveSlotId(
			EBattleSide::Opponent,
			EBattlePosition::Left);
		FBattleDecisionRequestSpec RequestSpec;
		RequestSpec.StateVersion = 901;
		RequestSpec.RequestKind = EBattleDecisionRequestKind::Action;
		RequestSpec.DecisionOwnerTrainerId = MakeNumericId<FTrainerId>(1);
		RequestSpec.ActingBattlerId = MakeNumericId<FBattlerId>(11);
		RequestSpec.ActingSlotId = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		RequestSpec.LegalActionKinds.Add(EBattleActionKind::Fight);
		RequestSpec.LegalMoveIds.Add(MoveId);
		RequestSpec.LegalActiveTargets.Add(Target);
		RequestSpec.LegalMoveTargets.Add({MoveId, Target});

		FBattleMoveSelectorProjection Projection;
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(
			RequestSpec,
			Projection.Request,
			Rejection));

		FBattleMoveSelectorSlotState Move;
		Move.PresentationPosition = 1;
		Move.Kind = EBattleMoveSelectorSlotKind::Ordinary;
		Move.EquippedSlotIndex = 0;
		Move.NativeMoveId = MoveId;
		Move.MoveDefinitionId = MoveId.GetDefinitionId().GetName();
		Move.DisplayName = FText::FromString(TEXT("HUD test move"));
		Move.ShortDescription =
			FText::FromString(TEXT("HUD test-only description."));
		Move.Type = EBattleMoveDisplayType::Normal;
		Move.Category = EBattleMoveDisplayCategory::Physical;
		Move.Power = 40;
		Move.Accuracy.Kind = EBattleMoveDisplayAccuracyKind::NumericPercent;
		Move.Accuracy.NumericValue = 100;
		Move.PP.Kind = EBattleMoveDisplayPPKind::Numeric;
		Move.PP.CurrentPP = 10;
		Move.PP.MaxPP = 20;
		Move.Effectiveness = EBattleMoveDisplayEffectiveness::Neutral;
		Move.bLegal = true;
		check(FBattleDecision::TryCreateFight(
			Projection.Request.GetStateVersion(),
			Projection.Request.GetDecisionOwnerTrainerId(),
			Projection.Request.GetActingBattlerId(),
			MoveId,
			Target,
			Move.BoundDecision));
		Projection.Slots.Add(Move);
		for (int32 Position = 2; Position <= 4; ++Position)
		{
			FBattleMoveSelectorSlotState Blank;
			Blank.PresentationPosition = Position;
			Projection.Slots.Add(Blank);
		}
		return Projection;
	}

	class FNativeHUDHarness
	{
	public:
		bool Initialize()
		{
			UClass* HealthPanelClass = LoadClass<UBattlePokemonHealthPanel>(
				nullptr,
				TEXT("/Game/UI/Battle/WBP_BattlePokemonHealthPanel.WBP_BattlePokemonHealthPanel_C"));
			if (!HealthPanelClass)
			{
				return false;
			}

			HUD = NewObject<UBattleHUDWidget>(GetTransientPackage());
			CommandUI = NewObject<UBattleCommandWidget>(HUD);
			MoveSelector = NewObject<UBattleMoveSelectorWidget>(HUD);
			PlayerHealthPanel = NewObject<UBattlePokemonHealthPanel>(HUD, HealthPanelClass);
			OpponentHealthPanel = NewObject<UBattlePokemonHealthPanel>(HUD, HealthPanelClass);
			if (!HUD || !CommandUI || !MoveSelector
				|| !PlayerHealthPanel || !OpponentHealthPanel)
			{
				return false;
			}

			FBattleRuntimePresentationTestFixture::PrepareHealthPanel(*PlayerHealthPanel);
			FBattleRuntimePresentationTestFixture::PrepareHealthPanel(*OpponentHealthPanel);
			FBattleRuntimePresentationTestFixture::PrepareHUD(
				*HUD,
				CommandUI,
				MoveSelector,
				PlayerHealthPanel,
				OpponentHealthPanel);
			return true;
		}

		UBattleHUDWidget* HUD = nullptr;
		UBattleCommandWidget* CommandUI = nullptr;
		UBattleMoveSelectorWidget* MoveSelector = nullptr;
		UBattlePokemonHealthPanel* PlayerHealthPanel = nullptr;
		UBattlePokemonHealthPanel* OpponentHealthPanel = nullptr;
	};

	constexpr double ProductionRefreshTimeoutSeconds = 15.0;
	const TCHAR* RuntimeScenarioPath =
		TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario");

	bool TryInstallDeterministicRuntime(ABattleGameMode& GameMode)
	{
		TUniquePtr<IBattleRuntimeSource> RuntimeSource =
			MakeUnique<FBattleDataTableRuntimeSource>(
				TSoftObjectPtr<UDataTable>(FSoftObjectPath(RuntimeScenarioPath)));
		FBattleRuntimePresentationTestFixture::SetRuntimeSource(
			GameMode,
			MoveTemp(RuntimeSource));
		return FBattleRuntimePresentationTestFixture::InitializeRuntime(GameMode);
	}

	bool TryMakeFirstFightDecision(
		const FBattleDecisionRequest& Request,
		FBattleDecision& OutDecision,
		FString& OutError)
	{
		OutDecision = FBattleDecision();
		OutError.Reset();
		if (!Request.GetLegalActionKinds().Contains(EBattleActionKind::Fight)
			|| Request.GetLegalMoveIds().IsEmpty())
		{
			OutError = TEXT("The deterministic runtime did not expose a legal Fight choice.");
			return false;
		}

		const FMoveId MoveId = Request.GetLegalMoveIds()[0];
		if (Request.GetAutomaticallyTargetedMoveIds().Contains(MoveId))
		{
			if (FBattleDecision::TryCreateAutomaticallyTargetedFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				MoveId,
				OutDecision))
			{
				return true;
			}
			OutError = TEXT("The automatically targeted Fight decision was invalid.");
			return false;
		}

		for (const FBattleMoveTargetOption& Target : Request.GetLegalMoveTargets())
		{
			if (Target.MoveId == MoveId
				&& FBattleDecision::TryCreateFight(
					Request.GetStateVersion(),
					Request.GetDecisionOwnerTrainerId(),
					Request.GetActingBattlerId(),
					MoveId,
					Target.ActiveSlotId,
					OutDecision))
			{
				return true;
			}
		}

		OutError = TEXT("The deterministic runtime exposed no legal target for its first move.");
		return false;
	}

	bool TryAdvanceToNextActionRequest(
		FBattleEngine& Engine,
		FString& OutError)
	{
		OutError.Reset();
		int32 DecisionGuard = 0;
		while (Engine.GetPendingDecision().IsSet() && DecisionGuard++ < 4)
		{
			const FBattleDecisionRequest Request =
				Engine.GetPendingDecision().GetValue();
			FBattleDecision Decision;
			if (!TryMakeFirstFightDecision(Request, Decision, OutError))
			{
				return false;
			}
			if (!Engine.SubmitDecision(Decision).WasAccepted())
			{
				OutError = TEXT("The deterministic Fight decision was rejected.");
				return false;
			}
		}
		if (DecisionGuard >= 4 || Engine.GetSnapshot().GetPhase() != EBattlePhase::Locked)
		{
			OutError = TEXT("The deterministic runtime did not lock its first turn.");
			return false;
		}

		int32 ResolutionGuard = 0;
		while ((Engine.GetSnapshot().GetPhase() == EBattlePhase::Locked
				|| Engine.GetSnapshot().GetPhase() == EBattlePhase::Resolving)
			&& !Engine.GetPendingDecision().IsSet()
			&& ResolutionGuard++ < 8)
		{
			if (!Engine.BeginNextLockedAction().WasAccepted())
			{
				OutError = TEXT("The next locked Fight action could not start.");
				return false;
			}
			const TOptional<FBattleLockedAction> CurrentAction =
				Engine.GetCurrentLockedAction();
			if (!CurrentAction.IsSet())
			{
				continue;
			}
			if (CurrentAction->Decision.GetActionKind() != EBattleActionKind::Fight)
			{
				OutError = TEXT("The deterministic turn produced a non-Fight locked action.");
				return false;
			}
			if (!Engine.CommitCurrentMoveAfterPreMoveGates().WasAccepted())
			{
				OutError = TEXT("The current Fight action could not commit.");
				return false;
			}
			if (!Engine.GetCurrentLockedAction().IsSet())
			{
				continue;
			}
			if (!Engine.ResolveCurrentMoveTargets().WasAccepted())
			{
				OutError = TEXT("The current Fight action could not resolve its targets.");
				return false;
			}
			if (!Engine.GetCurrentLockedAction().IsSet())
			{
				continue;
			}
			if (!Engine.ExecuteCurrentMoveEffects().WasAccepted())
			{
				OutError = TEXT("The current Fight action could not execute its effects.");
				return false;
			}
		}
		if (ResolutionGuard >= 8
			|| Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn)
		{
			OutError = TEXT("The deterministic runtime did not reach EndOfTurn.");
			return false;
		}
		if (!Engine.ResolveEndTurn().WasAccepted())
		{
			OutError = TEXT("The deterministic end-turn boundary was rejected.");
			return false;
		}
		if (Engine.GetSnapshot().GetPhase() != EBattlePhase::Selecting
			|| !Engine.GetPendingDecision().IsSet())
		{
			OutError = TEXT("The deterministic runtime did not create the next action request.");
			return false;
		}
		return true;
	}

	class FFaultInjectingDisplayNameResolver final
		: public IBattleDisplayNameResolver
	{
	public:
		FFaultInjectingDisplayNameResolver(
			TSharedPtr<const IBattleDisplayNameResolver> InInner,
			TFunction<void()>&& InFault)
			: Inner(MoveTemp(InInner))
			, Fault(MoveTemp(InFault))
		{
		}

		virtual bool TryResolveSpeciesName(
			const FSpeciesFormId SpeciesFormId,
			FText& OutDisplayName) const override
		{
			if (!Inner.IsValid()
				|| !Inner->TryResolveSpeciesName(SpeciesFormId, OutDisplayName))
			{
				return false;
			}
			if (!bFaultInjected)
			{
				bFaultInjected = true;
				Fault();
			}
			return true;
		}

		bool WasTriggered() const
		{
			return bFaultInjected;
		}

	private:
		TSharedPtr<const IBattleDisplayNameResolver> Inner;
		TFunction<void()> Fault;
		mutable bool bFaultInjected = false;
	};

	/**
	 * Installs the deterministic runtime in the production map, then runs the
	 * scenario after that runtime's initial deployment has finished. GameMode
	 * remembers a presented request only when the deployment is complete.
	 */
	class FProductionRefreshCommandBase : public IAutomationLatentCommand
	{
	public:
		explicit FProductionRefreshCommandBase(FAutomationTestBase& InTest)
			: Test(InTest)
		{
		}

		virtual bool Update() override
		{
			if (FirstUpdateTimeSeconds <= 0.0)
			{
				FirstUpdateTimeSeconds = FPlatformTime::Seconds();
			}

			UWorld* World = AutomationCommon::GetAnyGameWorld();
			if (!IsValid(World) || !World->HasBegunPlay())
			{
				return WaitOrFail(TEXT("the FoundationMap PIE world"));
			}
			ABattleGameMode* GameMode = Cast<ABattleGameMode>(World->GetAuthGameMode());
			ABattlePlayerController* PlayerController =
				Cast<ABattlePlayerController>(World->GetFirstPlayerController());
			UBattleHUDWidget* HUD = PlayerController
				? PlayerController->GetBattleHUDWidget()
				: nullptr;
			if (!IsValid(GameMode)
				|| !IsValid(PlayerController)
				|| !IsValid(HUD)
				|| !PlayerController->IsBattleHUDAvailable()
				|| !HUD->IsPresentationVisible()
				|| !FBattleRuntimePresentationTestFixture::HasPresentedRequest(*GameMode))
			{
				return WaitOrFail(bRuntimeInstalled
					? TEXT("the injected runtime's complete Battle HUD presentation")
					: TEXT("the complete production Battle HUD presentation"));
			}

			if (!bRuntimeInstalled)
			{
				if (!Test.TestTrue(
					TEXT("The injected data-driven runtime initializes"),
					TryInstallDeterministicRuntime(*GameMode)))
				{
					return true;
				}
				bRuntimeInstalled = true;
				FirstUpdateTimeSeconds = FPlatformTime::Seconds();
				return false;
			}

			RunScenario(*GameMode, *PlayerController, *HUD);
			return true;
		}

	protected:
		virtual void RunScenario(
			ABattleGameMode& GameMode,
			ABattlePlayerController& PlayerController,
			UBattleHUDWidget& HUD) = 0;

		FAutomationTestBase& Test;

	private:
		bool WaitOrFail(const TCHAR* WaitingFor)
		{
			if (FPlatformTime::Seconds() - FirstUpdateTimeSeconds
				< ProductionRefreshTimeoutSeconds)
			{
				return false;
			}
			Test.AddError(FString::Printf(
				TEXT("Timed out waiting for %s."),
				WaitingFor));
			return true;
		}

		double FirstUpdateTimeSeconds = 0.0;
		bool bRuntimeInstalled = false;
	};

	class FChangedRequestRefreshCommand final : public FProductionRefreshCommandBase
	{
	public:
		using FProductionRefreshCommandBase::FProductionRefreshCommandBase;

	private:
		virtual void RunScenario(
			ABattleGameMode& GameMode,
			ABattlePlayerController& PlayerController,
			UBattleHUDWidget& HUD) override
		{
			UBattleCommandWidget* CommandUI = Cast<UBattleCommandWidget>(
				HUD.GetWidgetFromName(TEXT("CommandUI")));
			if (!Test.TestNotNull(TEXT("The real HUD exposes CommandUI"), CommandUI))
			{
				return;
			}

			FBattleHUDDisplayState BeforeState;
			if (!Test.TestTrue(
				TEXT("The injected runtime produced a complete initial HUD state"),
				HUD.TryGetLastValidatedDisplayState(BeforeState)))
			{
				return;
			}
			const uint64 BeforeVersion =
				FBattleRuntimePresentationTestFixture::GetPresentedStateVersion(GameMode);
			int32 FocusSignalCount = 0;
			int32 TextSignalCount = 0;
			const FDelegateHandle FocusHandle =
				CommandUI->GetCommandFocusChangedNativeDelegate().AddLambda(
					[&FocusSignalCount](const EBattleUICommand)
					{
						++FocusSignalCount;
					});
			const FDelegateHandle TextHandle =
				CommandUI->GetBattleTextChangedNativeDelegate().AddLambda(
					[&TextSignalCount](const FText&)
					{
						++TextSignalCount;
					});

			Test.TestTrue(
				TEXT("Refreshing the same request succeeds through GameMode"),
				FBattleRuntimePresentationTestFixture::Refresh(GameMode));
			Test.TestEqual(
				TEXT("The same request is not delivered twice"),
				FocusSignalCount,
				0);

			FBattleEngine* Engine =
				FBattleRuntimePresentationTestFixture::GetEngine(GameMode);
			FString AdvanceError;
			if (!Test.TestTrue(
				TEXT("The injected runtime advances to its next action request"),
				Engine && TryAdvanceToNextActionRequest(*Engine, AdvanceError)))
			{
				if (!AdvanceError.IsEmpty())
				{
					Test.AddError(AdvanceError);
				}
				CommandUI->GetCommandFocusChangedNativeDelegate().Remove(FocusHandle);
				CommandUI->GetBattleTextChangedNativeDelegate().Remove(TextHandle);
				return;
			}
			const TOptional<FBattleDecisionRequest> ChangedRequest =
				Engine->GetPendingDecision();
			Test.TestTrue(
				TEXT("The next request has a new state version"),
				ChangedRequest.IsSet()
					&& ChangedRequest->GetStateVersion() != BeforeVersion);

			Test.TestTrue(
				TEXT("GameMode delivers the changed request through the real controller and HUD"),
				FBattleRuntimePresentationTestFixture::Refresh(GameMode));
			CommandUI->GetCommandFocusChangedNativeDelegate().Remove(FocusHandle);
			CommandUI->GetBattleTextChangedNativeDelegate().Remove(TextHandle);
			Test.TestEqual(
				TEXT("Only the changed request emits a new focus notification"),
				FocusSignalCount,
				1);
			Test.TestEqual(
				TEXT("Only the changed request emits new Battle text"),
				TextSignalCount,
				1);
			if (ChangedRequest.IsSet())
			{
				Test.TestEqual(
					TEXT("The cache commits the changed request only after delivery"),
					FBattleRuntimePresentationTestFixture::GetPresentedStateVersion(GameMode),
					ChangedRequest->GetStateVersion());
			}

			FBattleHUDDisplayState AfterState;
			Test.TestTrue(
				TEXT("The real HUD caches the changed full presentation"),
				HUD.TryGetLastValidatedDisplayState(AfterState));
			Test.TestTrue(
				TEXT("The changed full presentation contains authoritative turn damage"),
				AfterState.Player.CurrentHP != BeforeState.Player.CurrentHP
					|| AfterState.Opponent.CurrentHP != BeforeState.Opponent.CurrentHP);
			Test.TestTrue(
				TEXT("The real controller remains ready after changed-request delivery"),
				PlayerController.IsBattleCommandInputReady());
		}
	};

	class FFailedApplyRefreshCommand final : public FProductionRefreshCommandBase
	{
	public:
		using FProductionRefreshCommandBase::FProductionRefreshCommandBase;

	private:
		virtual void RunScenario(
			ABattleGameMode& GameMode,
			ABattlePlayerController& PlayerController,
			UBattleHUDWidget& HUD) override
		{
			FBattleEngine* Engine =
				FBattleRuntimePresentationTestFixture::GetEngine(GameMode);
			FString AdvanceError;
			if (!Test.TestTrue(
				TEXT("The injected runtime advances before fault injection"),
				Engine && TryAdvanceToNextActionRequest(*Engine, AdvanceError)))
			{
				if (!AdvanceError.IsEmpty())
				{
					Test.AddError(AdvanceError);
				}
				return;
			}

			TSharedPtr<const IBattleDisplayNameResolver> InnerResolver =
				FBattleRuntimePresentationTestFixture::GetDisplayNames(GameMode);
			TSharedPtr<FFaultInjectingDisplayNameResolver> FaultResolver =
				MakeShared<FFaultInjectingDisplayNameResolver>(
					InnerResolver,
					[&HUD]()
					{
						FBattleRuntimePresentationTestFixture::RemoveRequiredBinding(
							HUD,
							3);
					});
			FBattleRuntimePresentationTestFixture::SetDisplayNames(
				GameMode,
				FaultResolver);
			Test.AddExpectedError(
				TEXT("The Battle selector update was rejected: The HUD is structurally unavailable for the Step 1 projection."),
				EAutomationExpectedErrorFlags::Contains,
				1);
			Test.TestFalse(
				TEXT("GameMode reports the injected full-state application failure"),
				FBattleRuntimePresentationTestFixture::Refresh(GameMode));
			Test.TestTrue(
				TEXT("The fault was injected during GameMode full-state construction"),
				FaultResolver->WasTriggered());
			Test.TestFalse(
				TEXT("A failed controller/HUD application is not cached"),
				FBattleRuntimePresentationTestFixture::HasPresentedRequest(GameMode));
			Test.TestEqual(
				TEXT("A failed application clears the cached HUD generation"),
				FBattleRuntimePresentationTestFixture::GetPresentedHUDGeneration(GameMode),
				static_cast<uint64>(0));
			Test.TestNull(
				TEXT("The controller discards the structurally invalid HUD"),
				PlayerController.GetBattleHUDWidget());
			Test.TestEqual(
				TEXT("The discarded HUD root is fail-closed"),
				HUD.GetVisibility(),
				ESlateVisibility::Collapsed);
			Test.TestFalse(
				TEXT("The discarded HUD cannot accept command input"),
				HUD.IsCommandInputEnabled());
		}
	};

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleHUDInitialFailClosedTest,
		"PokemonSolarus.UI.Battle.Runtime.HUD.InitialFailuresRemainCollapsed",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleHUDInitialFailClosedTest::RunTest(const FString& Parameters)
	{
		for (int32 MissingBindingIndex = 0; MissingBindingIndex < 17; ++MissingBindingIndex)
		{
			FNativeHUDHarness Harness;
			if (!TestTrue(
				TEXT("A concrete HUD fixture loads for structural validation"),
				Harness.Initialize()))
			{
				return false;
			}
			FBattleRuntimePresentationTestFixture::RemoveRequiredBinding(
				*Harness.HUD,
				MissingBindingIndex);
			AddExpectedError(
				TEXT("Rejected a full Battle HUD display state because required widget bindings are unavailable."),
				EAutomationExpectedErrorFlags::Contains,
				1);
			TestFalse(
				*FString::Printf(
					TEXT("Missing structural requirement %d rejects initial presentation"),
					MissingBindingIndex),
				Harness.HUD->ApplyHUDDisplayState(MakeValidHUDDisplayState()));
			TestEqual(
				TEXT("A structural failure keeps the root collapsed"),
				Harness.HUD->GetVisibility(),
				ESlateVisibility::Collapsed);
			TestFalse(
				TEXT("A structural failure never marks presentation visible"),
				Harness.HUD->IsPresentationVisible());
			TestFalse(
				TEXT("A structural failure keeps command input disabled"),
				Harness.HUD->IsCommandInputEnabled());
			FBattleHUDDisplayState UnsetState;
			TestFalse(
				TEXT("A structural failure caches no full display state"),
				Harness.HUD->TryGetLastValidatedDisplayState(UnsetState));
		}

		TArray<FBattleHUDDisplayState> InvalidStates;
		FBattleHUDDisplayState EmptyPlayerName = MakeValidHUDDisplayState();
		EmptyPlayerName.Player.PokemonName = FText::GetEmpty();
		InvalidStates.Add(EmptyPlayerName);
		FBattleHUDDisplayState PlayerHPAboveMaximum = MakeValidHUDDisplayState();
		PlayerHPAboveMaximum.Player.CurrentHP = PlayerHPAboveMaximum.Player.MaxHP + 1;
		InvalidStates.Add(PlayerHPAboveMaximum);
		FBattleHUDDisplayState EmptyOpponentName = MakeValidHUDDisplayState();
		EmptyOpponentName.Opponent.PokemonName = FText::FromString(TEXT("   "));
		InvalidStates.Add(EmptyOpponentName);
		FBattleHUDDisplayState InvalidOpponentMaximum = MakeValidHUDDisplayState();
		InvalidOpponentMaximum.Opponent.MaxHP = 0;
		InvalidStates.Add(InvalidOpponentMaximum);
		FBattleHUDDisplayState EmptyPrompt = MakeValidHUDDisplayState();
		EmptyPrompt.Command.NormalPrompt = FText::GetEmpty();
		InvalidStates.Add(EmptyPrompt);
		FBattleHUDDisplayState MissingUnavailableReason = MakeValidHUDDisplayState();
		MissingUnavailableReason.Command.Bag.bAvailable = false;
		MissingUnavailableReason.Command.Bag.UnavailableReason = FText::GetEmpty();
		InvalidStates.Add(MissingUnavailableReason);
		FBattleHUDDisplayState InvalidDefenseStage = MakeValidHUDDisplayState();
		InvalidDefenseStage.PlayerStatStages.Defense = 7;
		InvalidStates.Add(InvalidDefenseStage);

		for (int32 InvalidIndex = 0; InvalidIndex < InvalidStates.Num(); ++InvalidIndex)
		{
			FNativeHUDHarness Harness;
			if (!TestTrue(
				TEXT("A concrete HUD fixture loads for full-state validation"),
				Harness.Initialize()))
			{
				return false;
			}
			AddExpectedError(
				TEXT("Rejected an incomplete or invalid full Battle HUD display state."),
				EAutomationExpectedErrorFlags::Contains,
				1);
			TestFalse(
				*FString::Printf(
					TEXT("Invalid initial full state %d is rejected atomically"),
					InvalidIndex),
				Harness.HUD->ApplyHUDDisplayState(InvalidStates[InvalidIndex]));
			TestEqual(
				TEXT("Invalid initial data keeps the root collapsed"),
				Harness.HUD->GetVisibility(),
				ESlateVisibility::Collapsed);
			TestFalse(
				TEXT("Invalid initial data keeps command input disabled"),
				Harness.HUD->IsCommandInputEnabled());
			FBattleHUDDisplayState UnsetState;
			TestFalse(
				TEXT("Invalid initial data is never cached as presented"),
				Harness.HUD->TryGetLastValidatedDisplayState(UnsetState));
		}
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleInfoOpponentExactHPHiddenTest,
		"PokemonSolarus.UI.Battle.Info.OpponentExactHPHidden",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleInfoOpponentExactHPHiddenTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		FNativeHUDHarness Harness;
		if (!TestTrue(TEXT("A native Battle Info fixture loads"), Harness.Initialize()))
		{
			return false;
		}

		const FBattleHUDDisplayState State = MakeValidHUDDisplayState();
		if (!TestTrue(TEXT("The display-ready state applies"),
			Harness.HUD->ApplyHUDDisplayState(State)))
		{
			return false;
		}

		FBattleRuntimePresentationTestFixture::RefreshBattleInfoForTarget(
			*Harness.HUD, 0);
		TestEqual(TEXT("The ally page shows exact HP"),
			FBattleRuntimePresentationTestFixture::GetBattleInfoHealthText(*Harness.HUD),
			FString(TEXT("153/153")));

		FBattleRuntimePresentationTestFixture::RefreshBattleInfoForTarget(
			*Harness.HUD, 1);
		TestTrue(TEXT("The opponent page hides exact HP"),
			FBattleRuntimePresentationTestFixture::GetBattleInfoHealthText(*Harness.HUD).IsEmpty());
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleInfoStatStageArrowsTest,
		"PokemonSolarus.UI.Battle.Info.StatStageArrows",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleInfoStatStageArrowsTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		FNativeHUDHarness Harness;
		if (!TestTrue(TEXT("A native Battle Info fixture loads"), Harness.Initialize()))
		{
			return false;
		}

		FBattleHUDDisplayState State = MakeValidHUDDisplayState();
		State.PlayerStatStages.Defense = -1;
		State.OpponentStatStages.Attack = 2;
		if (!TestTrue(TEXT("The stage-bearing HUD state applies"),
			Harness.HUD->ApplyHUDDisplayState(State)))
		{
			return false;
		}

		FBattleRuntimePresentationTestFixture::RefreshBattleInfoForTarget(
			*Harness.HUD, 0);
		TestEqual(TEXT("A one-stage Defense drop shows one downward arrow"),
			FBattleRuntimePresentationTestFixture::GetBattleInfoStatIndicator(
				*Harness.HUD, EBattleStat::Defense, 1),
			FString(TEXT("↓")));
		TestEqual(TEXT("Unused Defense positions remain neutral dots"),
			FBattleRuntimePresentationTestFixture::GetBattleInfoStatIndicator(
				*Harness.HUD, EBattleStat::Defense, 2),
			FString(TEXT("·")));

		FBattleRuntimePresentationTestFixture::RefreshBattleInfoForTarget(
			*Harness.HUD, 1);
		for (int32 IndicatorIndex = 1; IndicatorIndex <= 2; ++IndicatorIndex)
		{
			TestEqual(TEXT("Each active Attack boost shows an upward arrow"),
				FBattleRuntimePresentationTestFixture::GetBattleInfoStatIndicator(
					*Harness.HUD, EBattleStat::Attack, IndicatorIndex),
				FString(TEXT("↑")));
		}
		TestEqual(TEXT("Inactive Attack positions remain neutral dots"),
			FBattleRuntimePresentationTestFixture::GetBattleInfoStatIndicator(
				*Harness.HUD, EBattleStat::Attack, 3),
			FString(TEXT("·")));
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleHUDLaterInvalidUpdateTest,
		"PokemonSolarus.UI.Battle.Runtime.HUD.LaterInvalidUpdatePreservesVisualsAndDisablesInput",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleHUDLaterInvalidUpdateTest::RunTest(const FString& Parameters)
	{
		FNativeHUDHarness Harness;
		if (!TestTrue(
			TEXT("A concrete structurally ready HUD fixture loads"),
			Harness.Initialize()))
		{
			return false;
		}

		const FBattleHUDDisplayState InitialState = MakeValidHUDDisplayState();
		TestTrue(
			TEXT("A complete initial state reveals the HUD"),
			Harness.HUD->ApplyHUDDisplayState(InitialState));
		TestTrue(
			TEXT("The successful initial presentation is visible"),
			Harness.HUD->IsPresentationVisible());
		TestTrue(
			TEXT("The successful initial presentation enables command input"),
			Harness.HUD->IsCommandInputEnabled());

		FBattleHUDDisplayState InvalidUpdate = InitialState;
		InvalidUpdate.Player.CurrentHP = InvalidUpdate.Player.MaxHP + 1;
		AddExpectedError(
			TEXT("Rejected an incomplete or invalid full Battle HUD display state."),
			EAutomationExpectedErrorFlags::Contains,
			1);
		TestFalse(
			TEXT("A later invalid full-state update is rejected"),
			Harness.HUD->ApplyHUDDisplayState(InvalidUpdate));
		TestEqual(
			TEXT("A later invalid data update preserves the visible root"),
			Harness.HUD->GetVisibility(),
			ESlateVisibility::Visible);
		TestTrue(
			TEXT("The last valid full presentation remains visible"),
			Harness.HUD->IsPresentationVisible());
		TestFalse(
			TEXT("The invalid update disables command input"),
			Harness.HUD->IsCommandInputEnabled());
		TestFalse(
			TEXT("Disabled input blocks navigation"),
			Harness.HUD->NavigateCommandMenu(FVector2D(1.0, 0.0)));
		TestFalse(
			TEXT("Disabled input blocks confirmation"),
			Harness.HUD->ConfirmCommandMenu());

		FBattleHUDDisplayState PreservedState;
		TestTrue(
			TEXT("The last valid full state remains cached"),
			Harness.HUD->TryGetLastValidatedDisplayState(PreservedState));
		TestEqual(
			TEXT("The rejected HP did not replace the visible HP"),
			PreservedState.Player.CurrentHP,
			InitialState.Player.CurrentHP);
		TestEqual(
			TEXT("The rejected update did not replace the visible name"),
			PreservedState.Player.PokemonName.ToString(),
			InitialState.Player.PokemonName.ToString());
		FBattleCommandDisplayState PreservedCommand;
		TestTrue(
			TEXT("The command child keeps its last valid visual state"),
			Harness.CommandUI->TryGetDisplayState(PreservedCommand));
		TestEqual(
			TEXT("The visible command prompt remains unchanged"),
			PreservedCommand.NormalPrompt.ToString(),
			InitialState.Command.NormalPrompt.ToString());

		FBattleHUDDisplayState RecoveryState = InitialState;
		RecoveryState.Player.CurrentHP = 100;
		TestTrue(
			TEXT("A later valid state recovers presentation"),
			Harness.HUD->ApplyHUDDisplayState(RecoveryState));
		TestTrue(
			TEXT("Recovery re-enables command input"),
			Harness.HUD->IsCommandInputEnabled());
		TestTrue(
			TEXT("Recovery replaces the cached state atomically"),
			Harness.HUD->TryGetLastValidatedDisplayState(PreservedState));
		TestEqual(
			TEXT("The recovered HP becomes current"),
			PreservedState.Player.CurrentHP,
			100);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleHUDStep1AtomicApplyTest,
		"PokemonSolarus.Battle.Step1.UI.HUD.AtomicBaseAndSelectorApplication",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleHUDStep1AtomicApplyTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		FNativeHUDHarness Harness;
		if (!TestTrue(TEXT("A native structurally ready HUD fixture loads"),
			Harness.Initialize()))
		{
			return false;
		}

		const FBattleHUDDisplayState InitialState = MakeValidHUDDisplayState();
		const FBattleMoveSelectorProjection InitialProjection =
			MakeValidMoveProjection();
		FBattleSelectionError Error;
		if (!TestTrue(TEXT("A complete base state and selector apply together"),
			Harness.HUD->ApplyStep1HUDDisplayState(
				InitialState,
				InitialProjection,
				false,
				Error)))
		{
			AddError(Error.Diagnostic);
			return false;
		}

		FBattleHUDDisplayState ChangedState = InitialState;
		ChangedState.Player.CurrentHP = 100;
		FBattleMoveSelectorProjection InvalidProjection = InitialProjection;
		InvalidProjection.Slots.Pop();
		TestFalse(TEXT("A partial selector rejects the complete combined refresh"),
			Harness.HUD->ApplyStep1HUDDisplayState(
				ChangedState,
				InvalidProjection,
				true,
				Error));
		TestEqual(TEXT("The partial selector returns a typed contradiction"),
			Error.Code,
			EBattleSelectionErrorCode::ContradictoryMoveData);

		FBattleHUDDisplayState PreservedHUD;
		TestTrue(TEXT("The last complete base state remains cached"),
			Harness.HUD->TryGetLastValidatedDisplayState(PreservedHUD));
		TestEqual(TEXT("Rejected combined refresh does not replace base HP"),
			PreservedHUD.Player.CurrentHP,
			InitialState.Player.CurrentHP);
		FBattleMoveSelectorDisplayState PreservedSelector;
		TestTrue(TEXT("The last complete selector remains readable"),
			Harness.MoveSelector->TryGetDisplayState(PreservedSelector));
		TestEqual(TEXT("Rejected combined refresh retains all four selector positions"),
			PreservedSelector.Slots.Num(),
			4);
		TestFalse(TEXT("Rejected combined refresh disables selector input"),
			PreservedSelector.bInputEnabled);
		TestTrue(TEXT("Rejected combined refresh preserves the visible HUD root"),
			Harness.HUD->IsPresentationVisible());
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleRuntimeFailedApplyCacheTest,
		"PokemonSolarus.UI.Battle.Runtime.Cache.FailedFullStateApplyIsNotRemembered",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleRuntimeFailedApplyCacheTest::RunTest(const FString& Parameters)
	{
		if (!BattleProductionPlaySessionTestSupport::OpenFoundationMap(*this))
		{
			return false;
		}
		ADD_LATENT_AUTOMATION_COMMAND(FFailedApplyRefreshCommand(*this));
		BattleProductionPlaySessionTestSupport::EnqueueEndPlaySession(*this);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleRuntimeSameRequestCacheTest,
		"PokemonSolarus.UI.Battle.Runtime.Cache.SameRequestSameGenerationDeduplicates",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleRuntimeSameRequestCacheTest::RunTest(const FString& Parameters)
	{
		FScopedNativeTestWorld TestWorld;
		if (!TestTrue(TEXT("A native Game world is created"), TestWorld.Initialize(*this)))
		{
			return false;
		}
		ABattleGameMode* GameMode = TestWorld.SpawnActor<ABattleGameMode>();
		if (!TestNotNull(TEXT("A real GameMode actor is spawned"), GameMode))
		{
			return false;
		}

		const FBattleDecisionRequest Request = MakeActionRequest(80);
		constexpr uint64 HUDGeneration = 41;
		TestFalse(
			TEXT("A request is deliverable before any successful presentation"),
			FBattleRuntimePresentationTestFixture::IsSamePresentedRequest(
				*GameMode,
				Request,
				HUDGeneration));
		FBattleRuntimePresentationTestFixture::RememberPresentedRequest(
			*GameMode,
			Request,
			HUDGeneration);
		TestTrue(
			TEXT("The same request and same HUD generation are deduplicated"),
			FBattleRuntimePresentationTestFixture::IsSamePresentedRequest(
				*GameMode,
				Request,
				HUDGeneration));
		TestEqual(
			TEXT("The cache records the exact HUD generation"),
			FBattleRuntimePresentationTestFixture::GetPresentedHUDGeneration(*GameMode),
			HUDGeneration);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleRuntimeChangedRequestCacheTest,
		"PokemonSolarus.UI.Battle.Runtime.Cache.ChangedRequestRemainsDeliverable",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleRuntimeChangedRequestCacheTest::RunTest(const FString& Parameters)
	{
		if (!BattleProductionPlaySessionTestSupport::OpenFoundationMap(*this))
		{
			return false;
		}
		ADD_LATENT_AUTOMATION_COMMAND(FChangedRequestRefreshCommand(*this));
		BattleProductionPlaySessionTestSupport::EnqueueEndPlaySession(*this);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleRuntimeReplacementCacheTest,
		"PokemonSolarus.UI.Battle.Runtime.Cache.ControllerOrHUDReplacementRemainsDeliverable",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleRuntimeReplacementCacheTest::RunTest(const FString& Parameters)
	{
		FScopedNativeTestWorld TestWorld;
		if (!TestTrue(TEXT("A native Game world is created"), TestWorld.Initialize(*this)))
		{
			return false;
		}
		ABattleGameMode* GameMode = TestWorld.SpawnActor<ABattleGameMode>();
		ABattlePlayerController* FirstController =
			TestWorld.SpawnActor<ABattlePlayerController>();
		ABattlePlayerController* ReplacementController =
			TestWorld.SpawnActor<ABattlePlayerController>();
		if (!TestNotNull(TEXT("A real GameMode actor is spawned"), GameMode)
			|| !TestNotNull(TEXT("The first real controller actor is spawned"), FirstController)
			|| !TestNotNull(
				TEXT("The replacement real controller actor is spawned"),
				ReplacementController))
		{
			return false;
		}

		const FBattleDecisionRequest Request = MakeActionRequest(100);
		FBattleRuntimePresentationTestFixture::Attach(*GameMode, *FirstController);
		FBattleRuntimePresentationTestFixture::RememberPresentedRequest(
			*GameMode,
			Request,
			51);
		FBattleRuntimePresentationTestFixture::Attach(*GameMode, *FirstController);
		TestTrue(
			TEXT("Reattaching the same controller preserves the same-view cache"),
			FBattleRuntimePresentationTestFixture::HasPresentedRequest(*GameMode));

		FBattleRuntimePresentationTestFixture::Attach(*GameMode, *ReplacementController);
		TestFalse(
			TEXT("Attaching a replacement controller clears the prior view cache"),
			FBattleRuntimePresentationTestFixture::HasPresentedRequest(*GameMode));

		FBattleRuntimePresentationTestFixture::RememberPresentedRequest(
			*GameMode,
			Request,
			51);
		TestFalse(
			TEXT("The same request on a replacement HUD generation remains deliverable"),
			FBattleRuntimePresentationTestFixture::IsSamePresentedRequest(
				*GameMode,
				Request,
				52));
		return true;
	}
}

#endif
