#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleMoveDisplayResolver.h"
#include "Battle/BattleRandom.h"
#include "Battle/BattleSnapshot.h"
#include "Battle/BattleVolatile.h"
#include "BattleCanonicalIntegrationTestSupport.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattleEndTurnFeedbackQueue.h"
#include "UI/BattleGameMode.h"

class FStep6MoveDisplays final : public IBattleMoveDisplayResolver
{
public:
	virtual FBattleSnapshotReference GetCatalogReference() const override
	{
		return FBattleSnapshotReference();
	}

	virtual bool TryResolveOrdinaryMove(
		const FMoveId MoveId,
		FBattleOrdinaryMoveDisplayFacts& OutFacts) const override
	{
		OutFacts = FBattleOrdinaryMoveDisplayFacts();
		if (!MoveId.IsValid())
		{
			return false;
		}
		OutFacts.MoveId = MoveId;
		OutFacts.Type = EPokemonType::Normal;
		OutFacts.Category = EBattleMoveCategory::Status;
		OutFacts.BasePP = 20;
		OutFacts.Text.DisplayName = FText::FromName(
			MoveId.GetDefinitionId().GetName());
		OutFacts.Text.ShortDescription = FText::FromString(TEXT("Test move"));
		return OutFacts.Text.IsValid();
	}

	virtual bool TryResolveStruggle(
		FBattleMovePresentationText& OutText) const override
	{
		OutText = FBattleMovePresentationText();
		return false;
	}
};

class FBattleSpecialEffectFeedbackTestFixture
{
public:
	static void Configure(ABattleGameMode& GameMode)
	{
		GameMode.LocalTrainerId = MakeNumericId<FTrainerId>(1);
		GameMode.DisplayedPlayerBattlerId = MakeNumericId<FBattlerId>(11);
		GameMode.DisplayedOpponentBattlerId = MakeNumericId<FBattlerId>(21);
		GameMode.BattleDisplayNames = MakeShared<FStep6DisplayNames>();
		GameMode.BattleMoveDisplays = MakeShared<FStep6MoveDisplays>();
	}

	static bool TryAppend(
		const ABattleGameMode& GameMode,
		const FBattleLockedAction& Action,
		const FBattleSnapshot& Before,
		const FBattleSnapshot& After,
		const TConstArrayView<FBattleEvent> Events,
		TArray<FText>& InOutMessages,
		FString& OutError)
	{
		return GameMode.TryAppendAppliedSpecialEffectFeedback(
			Action, Before, After, Events, InOutMessages, OutError);
	}

	static bool TryBuildFight(
		const ABattleGameMode& GameMode,
		const FBattleLockedAction& Action,
		const FBattleSnapshot& Before,
		const FBattleSnapshot& After,
		const TConstArrayView<FBattleEvent> Events,
		TArray<FText>& OutMessages,
		FString& OutError)
	{
		return GameMode.TryBuildFightActionFeedback(
			Action, Before, After, Events, OutMessages, OutError);
	}

	static bool TryBuildStatusPrevention(
		const ABattleGameMode& GameMode,
		const FBattleLockedAction& Action,
		const FBattleSnapshot& Before,
		const TConstArrayView<FBattleEvent> Events,
		bool& bOutHandled,
		FText& OutMessage,
		FString& OutError)
	{
		return GameMode.TryBuildMajorStatusActionPreventionFeedback(
			Action, Before, Events, bOutHandled, OutMessage, OutError);
	}

	static bool TryBuildEndTurnQueue(
		ABattleGameMode& GameMode,
		const FBattleSnapshot& Before,
		const FBattleSnapshot& After,
		const TConstArrayView<FBattleEvent> Events,
		bool& bOutPresented,
		FString& OutError)
	{
		return GameMode.TryPresentEndTurnSpecialEffectFeedback(
			Before, After, Events, bOutPresented, OutError);
	}

	static int32 NumQueued(const ABattleGameMode& GameMode)
	{
		return GameMode.PendingEndTurnSpecialEffectFeedback
			? GameMode.PendingEndTurnSpecialEffectFeedback->NumRemaining()
			: 0;
	}

	static bool TryDequeue(
		ABattleGameMode& GameMode,
		FBattleEndTurnFeedbackStep& OutStep)
	{
		return GameMode.PendingEndTurnSpecialEffectFeedback
			&& GameMode.PendingEndTurnSpecialEffectFeedback->TryDequeue(OutStep);
	}

	static void SetEngine(
		ABattleGameMode& GameMode,
		TUniquePtr<FBattleEngine>&& Engine)
	{
		GameMode.BattleEngine = MoveTemp(Engine);
	}

	static bool ContinueAfterEndTurn(
		ABattleGameMode& GameMode,
		FString& OutError)
	{
		return GameMode.TryContinueAfterEndTurnSpecialEffectFeedback(OutError);
	}

	static bool IsPostTurnPresentationDeferred(const ABattleGameMode& GameMode)
	{
		return GameMode.IsPostTurnPresentationDeferred();
	}

private:
	class FStep6DisplayNames final : public IBattleDisplayNameResolver
	{
	public:
		virtual bool TryResolveSpeciesName(
			const FSpeciesFormId SpeciesFormId,
			FText& OutDisplayName) const override
		{
			OutDisplayName = FText::GetEmpty();
			const FName Name = SpeciesFormId.GetDefinitionId().GetName();
			if (Name == FName(TEXT("Species.Charizard")))
			{
				OutDisplayName = FText::FromString(TEXT("Charizard"));
				return true;
			}
			if (Name == FName(TEXT("Species.Blastoise")))
			{
				OutDisplayName = FText::FromString(TEXT("Blastoise"));
				return true;
			}
			if (Name == FName(TEXT("Species.Primeape")))
			{
				OutDisplayName = FText::FromString(TEXT("Primeape"));
				return true;
			}
			return false;
		}
	};

	template <typename IdType>
	static IdType MakeNumericId(const uint64 Value)
	{
		IdType Id;
		check(IdType::TryCreate(Value, Id));
		return Id;
	}
};

namespace BattleSpecialEffectFeedbackTestsPrivate
{
	namespace Canonical = BattleCanonicalIntegrationTestSupport;

	template <typename IdType>
	IdType MakeStep6DefinitionId(const TCHAR* Value)
	{
		IdType Id;
		check(IdType::TryCreate(FName(Value), Id));
		return Id;
	}

	struct FActionEvidence
	{
		FBattleLockedAction Action;
		FBattleSnapshot Before;
		FBattleSnapshot After;
		TArray<FBattleEvent> Events;
	};

	struct FEndTurnEvidence
	{
		FBattleSnapshot Before;
		FBattleSnapshot After;
		TArray<FBattleEvent> Events;
	};

	FBattleMoveDefinition MakeStatusMove(
		const TCHAR* MoveName,
		const FConditionId ConditionId)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeStep6DefinitionId<FMoveId>(MoveName);
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = true;
		Move.Accuracy = 0;
		Move.BasePP = 20;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		FBattleMoveEffectDescriptor Effect;
		Effect.Order = 0;
		Effect.Kind = EBattleMoveEffectKind::ApplyCondition;
		Effect.Target = EBattleEffectTarget::ResolvedTarget;
		Effect.ConditionId = ConditionId;
		Move.Effects.Add(Effect);
		return Move;
	}

	FBattleMoveDefinition MakeStatMove(
		const TCHAR* MoveName,
		const EBattleStat Stat,
		const int32 Delta)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeStep6DefinitionId<FMoveId>(MoveName);
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = true;
		Move.Accuracy = 0;
		Move.BasePP = 20;
		Move.TargetClass = EBattleTargetClass::Self;
		FBattleMoveEffectDescriptor Effect;
		Effect.Order = 0;
		Effect.Kind = EBattleMoveEffectKind::ModifyStatStage;
		Effect.Target = EBattleEffectTarget::User;
		Effect.Stat = Stat;
		Effect.MagnitudeNumerator = Delta;
		Move.Effects.Add(Effect);
		return Move;
	}

	template <typename ValueType>
	void CopyValues(const TConstArrayView<ValueType> Values, TArray<ValueType>& Out)
	{
		for (const ValueType& Value : Values)
		{
			Out.Add(Value);
		}
	}

	bool TryBuildStep6Catalog(
		const FBattleDefinitionCatalog& Production,
		FBattleDefinitionCatalog& OutCatalog,
		FString& OutError)
	{
		FBattleDefinitionCatalogInput Input;
		for (int32 Attack = 0; Attack < FBattleTypeChart::TypeCount; ++Attack)
		{
			for (int32 Defense = 0; Defense < FBattleTypeChart::TypeCount; ++Defense)
			{
				Input.TypeChartEntries.Add({
					static_cast<EPokemonType>(Attack),
					static_cast<EPokemonType>(Defense),
					1,
					1});
			}
		}
		CopyValues(Production.GetSpeciesForms(), Input.SpeciesForms);
		CopyValues(Production.GetNatures(), Input.Natures);
		CopyValues(Production.GetMoves(), Input.Moves);
		CopyValues(Production.GetAbilities(), Input.Abilities);
		CopyValues(Production.GetItems(), Input.Items);
		CopyValues(Production.GetConditions(), Input.Conditions);

		struct FStatusMoveSpec
		{
			const TCHAR* Move;
			FConditionId Status;
		};
		const FStatusMoveSpec StatusMoves[] = {
			{TEXT("Move.Step6.Burn"), FBattleMajorStatusRules::GetBurnId()},
			{TEXT("Move.Step6.Paralysis"), FBattleMajorStatusRules::GetParalysisId()},
			{TEXT("Move.Step6.Sleep"), FBattleMajorStatusRules::GetSleepId()},
			{TEXT("Move.Step6.Freeze"), FBattleMajorStatusRules::GetFreezeId()},
			{TEXT("Move.Step6.Poison"), FBattleMajorStatusRules::GetPoisonId()},
			{TEXT("Move.Step6.Toxic"), FBattleMajorStatusRules::GetToxicId()},
			{TEXT("Move.Step6.Volatile"),
				MakeStep6DefinitionId<FConditionId>(TEXT("Condition.Confusion"))}};
		for (const FStatusMoveSpec& Spec : StatusMoves)
		{
			Input.Moves.Add(MakeStatusMove(Spec.Move, Spec.Status));
		}

		struct FStatMoveSpec
		{
			const TCHAR* Move;
			EBattleStat Stat;
			int32 Delta;
		};
		const FStatMoveSpec StatMoves[] = {
			{TEXT("Move.Step6.AttackOne"), EBattleStat::Attack, 1},
			{TEXT("Move.Step6.DefenseTwo"), EBattleStat::Defense, 2},
			{TEXT("Move.Step6.SpecialAttackThree"), EBattleStat::SpecialAttack, 3},
			{TEXT("Move.Step6.SpecialDefenseMinusOne"), EBattleStat::SpecialDefense, -1},
			{TEXT("Move.Step6.SpeedMinusTwo"), EBattleStat::Speed, -2},
			{TEXT("Move.Step6.AccuracyMinusThree"), EBattleStat::Accuracy, -3},
			{TEXT("Move.Step6.EvasionOne"), EBattleStat::Evasion, 1}};
		for (const FStatMoveSpec& Spec : StatMoves)
		{
			Input.Moves.Add(MakeStatMove(Spec.Move, Spec.Stat, Spec.Delta));
		}

		TArray<FBattleCatalogDiagnostic> Diagnostics;
		if (!FBattleDefinitionCatalog::TryCreate(
				Input, OutCatalog, Diagnostics))
		{
			OutError = FString::Printf(
				TEXT("The Step 6 test catalog has %d diagnostic(s)."),
				Diagnostics.Num());
			return false;
		}
		return true;
	}

	Canonical::FSetupSpec MakeStep6Setup(
		const uint64 BattleValue,
		const FName PlayerMove,
		const FName OpponentMove,
		const int32 OpponentCurrentHP = INDEX_NONE,
		const FName PlayerAdditionalMove = NAME_None)
	{
		Canonical::FSetupSpec Spec;
		Spec.BattleValue = BattleValue;
		Spec.EncounterKind = EBattleEncounterKind::Trainer;
		Spec.Format = EBattleFormat::Single;
		Spec.Policies.bShiftPromptEligible = false;
		Spec.Trainers = {
			{1, EBattleSide::Player, EBattleTrainerRole::Player,
				EBattleDecisionController::Human, {}},
			{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent,
				EBattleDecisionController::EnemyAI, {}}};

		Canonical::FBattlerSpec Player;
		Player.TrainerValue = 1;
		Player.BattlerValue = 11;
		Player.SpeciesId = FName(TEXT("Species.Charizard"));
		Player.AbilityId = FName(TEXT("Ability.Blaze"));
		Player.MoveIds = {PlayerMove};
		if (PlayerAdditionalMove != NAME_None)
		{
			Player.MoveIds.Add(PlayerAdditionalMove);
		}
		Player.EffortValues.Speed = 252;
		Spec.Battlers.Add(Player);

		Canonical::FBattlerSpec Opponent;
		Opponent.TrainerValue = 2;
		Opponent.BattlerValue = 21;
		Opponent.SpeciesId = FName(TEXT("Species.Blastoise"));
		Opponent.AbilityId = FName(TEXT("Ability.Torrent"));
		Opponent.MoveIds = {OpponentMove};
		Opponent.CurrentHP = OpponentCurrentHP;
		Spec.Battlers.Add(Opponent);
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, 1, 11},
			{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
		return Spec;
	}

	bool TryCreateEngine(
		const FBattleDefinitionCatalog& Catalog,
		const Canonical::FSetupSpec& Spec,
		TUniquePtr<FBattleEngine>& OutEngine,
		FString& OutError)
	{
		FBattleSetup Setup;
		if (!Canonical::TryBuildSetup(Catalog, Spec, Setup, OutError))
		{
			return false;
		}
		FBattleRejection Rejection;
		if (!FBattleEngine::TryCreate(
				Setup,
				Catalog,
				MakeUnique<FSeededBattleRandom>(5),
				OutEngine,
				Rejection)
			|| !OutEngine->TryBeginActionDecisionSequence(Rejection))
		{
			OutError = FString::Printf(
				TEXT("The Step 6 test battle could not begin; rejection %d."),
				static_cast<int32>(Rejection.Reason));
			return false;
		}
		return true;
	}

	bool TrySubmitFight(
		FBattleEngine& Engine,
		const FName Move,
		FString& OutError)
	{
		const TArray<FBattleDecisionRequest> Requests =
			Engine.GetPendingDecisionRequests();
		if (Requests.Num() != 1)
		{
			OutError = FString::Printf(
				TEXT("Expected one pending decision; found %d."), Requests.Num());
			return false;
		}
		Canonical::FChoice Choice;
		Choice.Kind = Canonical::EChoiceKind::Fight;
		Choice.DefinitionId = Move;
		FBattleDecision Decision;
		return Canonical::TryMakeDecision(Requests[0], Choice, Decision, OutError)
			&& Engine.SubmitDecision(Decision).WasAccepted();
	}

	bool TryLockFightTurn(
		FBattleEngine& Engine,
		const FName PlayerMove,
		const FName OpponentMove,
		FString& OutError)
	{
		return TrySubmitFight(Engine, PlayerMove, OutError)
			&& TrySubmitFight(Engine, OpponentMove, OutError)
			&& Engine.GetSnapshot().GetPhase() == EBattlePhase::Locked;
	}

	void AppendResolutionEvents(
		const FBattleResolution& Resolution,
		TArray<FBattleEvent>& OutEvents)
	{
		OutEvents.Append(
			Resolution.GetEvents().GetData(), Resolution.GetEvents().Num());
	}

	bool TryResolveNextFightAction(
		FBattleEngine& Engine,
		FActionEvidence& OutEvidence,
		FString& OutError)
	{
		OutEvidence = FActionEvidence();
		const FBattleResolution Started = Engine.BeginNextLockedAction();
		const TOptional<FBattleLockedAction> Action =
			Engine.GetCurrentLockedAction();
		if (!Started.WasAccepted() || !Action.IsSet()
			|| Action->Decision.GetActionKind() != EBattleActionKind::Fight)
		{
			OutError = TEXT("The next Step 6 Fight action did not start.");
			return false;
		}
		OutEvidence.Action = Action.GetValue();
		OutEvidence.Before = Engine.GetSnapshotForObserver(
			Canonical::MakeNumericId<FTrainerId>(1));
		if (!OutEvidence.Before.IsValid())
		{
			OutError = TEXT("The pre-effect observer snapshot is invalid.");
			return false;
		}

		const FBattleResolution Committed =
			Engine.CommitCurrentMoveAfterPreMoveGates();
		if (!Committed.WasAccepted())
		{
			OutError = TEXT("The Step 6 Fight action did not commit.");
			return false;
		}
		AppendResolutionEvents(Committed, OutEvidence.Events);
		if (Engine.GetCurrentLockedAction().IsSet())
		{
			const FBattleResolution Targets = Engine.ResolveCurrentMoveTargets();
			if (!Targets.WasAccepted())
			{
				OutError = TEXT("The Step 6 Fight targets did not resolve.");
				return false;
			}
			AppendResolutionEvents(Targets, OutEvidence.Events);
		}
		if (Engine.GetCurrentLockedAction().IsSet())
		{
			const FBattleResolution Effects = Engine.ExecuteCurrentMoveEffects();
			if (!Effects.WasAccepted())
			{
				OutError = TEXT("The Step 6 Fight effects did not resolve.");
				return false;
			}
			AppendResolutionEvents(Effects, OutEvidence.Events);
		}
		OutEvidence.After = Engine.GetSnapshotForObserver(
			Canonical::MakeNumericId<FTrainerId>(1));
		return OutEvidence.After.IsValid();
	}

	bool TryResolveEndTurn(
		FBattleEngine& Engine,
		FEndTurnEvidence& OutEvidence,
		FString& OutError)
	{
		while (Engine.GetSnapshot().GetPhase() == EBattlePhase::Locked
			|| Engine.GetSnapshot().GetPhase() == EBattlePhase::Resolving)
		{
			FActionEvidence Ignored;
			if (!TryResolveNextFightAction(Engine, Ignored, OutError))
			{
				return false;
			}
		}
		if (Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn)
		{
			OutError = TEXT("The Step 6 Fight queue did not reach end turn.");
			return false;
		}
		OutEvidence.Before = Engine.GetSnapshotForObserver(
			Canonical::MakeNumericId<FTrainerId>(1));
		const FBattleResolution Resolution = Engine.ResolveEndTurn();
		OutEvidence.After = Engine.GetSnapshotForObserver(
			Canonical::MakeNumericId<FTrainerId>(1));
		OutEvidence.Events.Append(
			Resolution.GetEvents().GetData(), Resolution.GetEvents().Num());
		if (!Resolution.WasAccepted()
			|| !OutEvidence.Before.IsValid() || !OutEvidence.After.IsValid())
		{
			OutError = TEXT("The Step 6 end turn did not resolve with valid snapshots.");
			return false;
		}
		return true;
	}

	ABattleGameMode* SpawnGameMode(
		FAutomationTestBase& Test,
		FTestWorldWrapper& World)
	{
		if (!World.CreateTestWorld(EWorldType::Game))
		{
			World.ForwardErrorMessages(&Test);
			return nullptr;
		}
		ABattleGameMode* GameMode = World.GetTestWorld()
			? World.GetTestWorld()->SpawnActor<ABattleGameMode>()
			: nullptr;
		if (GameMode != nullptr)
		{
			FBattleSpecialEffectFeedbackTestFixture::Configure(*GameMode);
		}
		return GameMode;
	}

	bool HasEvent(
		const TConstArrayView<FBattleEvent> Events,
		const EBattleEventType Type)
	{
		return Events.ContainsByPredicate(
			[Type](const FBattleEvent& Event)
			{
				return Event.GetType() == Type;
			});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleSpecialEffectAppliedMessageTest,
	"PokemonSolarus.Battle.Step6.SpecialEffectFeedback.AppliedMessages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSpecialEffectAppliedMessageTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleSpecialEffectFeedbackTestsPrivate;
	Canonical::FCatalogFixture Production;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Production, Error))
	{
		AddError(Error);
		return false;
	}
	FBattleDefinitionCatalog Catalog;
	if (!TryBuildStep6Catalog(Production.Catalog, Catalog, Error))
	{
		AddError(Error);
		return false;
	}
	FTestWorldWrapper World;
	ABattleGameMode* GameMode = SpawnGameMode(*this, World);
	if (!TestNotNull(TEXT("The Step 6 feedback GameMode exists"), GameMode))
	{
		return false;
	}

	struct FMessageCase
	{
		const TCHAR* Move;
		const TCHAR* Expected;
	};
	const FMessageCase StatusCases[] = {
		{TEXT("Move.Step6.Burn"), TEXT("Blastoise was burned!")},
		{TEXT("Move.Step6.Paralysis"),
			TEXT("Blastoise is paralyzed! It may be unable to move!")},
		{TEXT("Move.Step6.Sleep"), TEXT("Blastoise fell asleep!")},
		{TEXT("Move.Step6.Freeze"), TEXT("Blastoise was frozen solid!")},
		{TEXT("Move.Step6.Poison"), TEXT("Blastoise was poisoned!")},
		{TEXT("Move.Step6.Toxic"), TEXT("Blastoise was badly poisoned!")}};
	uint64 BattleValue = 11600;
	for (const FMessageCase& Case : StatusCases)
	{
		TUniquePtr<FBattleEngine> Engine;
		if (!TryCreateEngine(
				Catalog,
				MakeStep6Setup(BattleValue++, Case.Move, TEXT("Move.SwordsDance")),
				Engine,
				Error)
			|| !TryLockFightTurn(*Engine, Case.Move, TEXT("Move.SwordsDance"), Error))
		{
			AddError(Error);
			return false;
		}
		FActionEvidence Evidence;
		if (!TryResolveNextFightAction(*Engine, Evidence, Error))
		{
			AddError(Error);
			return false;
		}
		TArray<FText> Messages;
		if (!TestTrue(FString(Case.Move) + TEXT(" produces applied feedback"),
			FBattleSpecialEffectFeedbackTestFixture::TryAppend(
				*GameMode, Evidence.Action, Evidence.Before, Evidence.After,
				Evidence.Events, Messages, Error)))
		{
			AddError(Error);
			return false;
		}
		TestEqual(FString(Case.Move) + TEXT(" has one exact message"),
			Messages.Num(), 1);
		TestEqual(FString(Case.Move) + TEXT(" uses the accepted wording"),
			Messages.IsEmpty() ? FString() : Messages[0].ToString(),
			FString(Case.Expected));
	}

	const FMessageCase StatCases[] = {
		{TEXT("Move.Step6.AttackOne"), TEXT("Charizard's Attack rose!")},
		{TEXT("Move.Step6.DefenseTwo"),
			TEXT("Charizard's Defense rose sharply!")},
		{TEXT("Move.Step6.SpecialAttackThree"),
			TEXT("Charizard's Special Attack rose drastically!")},
		{TEXT("Move.Step6.SpecialDefenseMinusOne"),
			TEXT("Charizard's Special Defense fell!")},
		{TEXT("Move.Step6.SpeedMinusTwo"),
			TEXT("Charizard's Speed harshly fell!")},
		{TEXT("Move.Step6.AccuracyMinusThree"),
			TEXT("Charizard's Accuracy severely fell!")},
		{TEXT("Move.Step6.EvasionOne"), TEXT("Charizard's Evasion rose!")}};
	for (const FMessageCase& Case : StatCases)
	{
		TUniquePtr<FBattleEngine> Engine;
		if (!TryCreateEngine(
				Catalog,
				MakeStep6Setup(BattleValue++, Case.Move, TEXT("Move.SwordsDance")),
				Engine,
				Error)
			|| !TryLockFightTurn(*Engine, Case.Move, TEXT("Move.SwordsDance"), Error))
		{
			AddError(Error);
			return false;
		}
		FActionEvidence Evidence;
		if (!TryResolveNextFightAction(*Engine, Evidence, Error))
		{
			AddError(Error);
			return false;
		}
		TArray<FText> Messages;
		if (!TestTrue(FString(Case.Move) + TEXT(" produces stat feedback"),
			FBattleSpecialEffectFeedbackTestFixture::TryAppend(
				*GameMode, Evidence.Action, Evidence.Before, Evidence.After,
				Evidence.Events, Messages, Error)))
		{
			AddError(Error);
			return false;
		}
		TestEqual(FString(Case.Move) + TEXT(" has one exact message"),
			Messages.Num(), 1);
		TestEqual(FString(Case.Move) + TEXT(" uses the accepted wording"),
			Messages.IsEmpty() ? FString() : Messages[0].ToString(),
			FString(Case.Expected));
	}

	const auto VerifyStatCapMessage =
		[this, &Catalog, GameMode, &Error](
			const uint64 CapBattleValue,
			const FName PlayerMove,
			const FString& ExpectedMessage)
		{
			TUniquePtr<FBattleEngine> Engine;
			if (!TryCreateEngine(
					Catalog,
					MakeStep6Setup(
						CapBattleValue, PlayerMove, TEXT("Move.SwordsDance")),
					Engine,
					Error))
			{
				AddError(Error);
				return false;
			}
			for (int32 Turn = 0; Turn < 6; ++Turn)
			{
				if (!TryLockFightTurn(
						*Engine, PlayerMove, TEXT("Move.SwordsDance"), Error))
				{
					AddError(Error);
					return false;
				}
				FActionEvidence AppliedAction;
				FEndTurnEvidence EndTurn;
				if (!TryResolveNextFightAction(*Engine, AppliedAction, Error)
					|| !TryResolveEndTurn(*Engine, EndTurn, Error))
				{
					AddError(Error);
					return false;
				}
			}
			if (!TryLockFightTurn(
					*Engine, PlayerMove, TEXT("Move.SwordsDance"), Error))
			{
				AddError(Error);
				return false;
			}
			FActionEvidence CappedAction;
			if (!TryResolveNextFightAction(*Engine, CappedAction, Error))
			{
				AddError(Error);
				return false;
			}
			TArray<FText> Messages;
			if (!FBattleSpecialEffectFeedbackTestFixture::TryAppend(
					*GameMode,
					CappedAction.Action,
					CappedAction.Before,
					CappedAction.After,
					CappedAction.Events,
					Messages,
					Error))
			{
				AddError(Error);
				return false;
			}
			if (Messages.Num() == 1 && Messages[0].ToString() == ExpectedMessage)
			{
				return true;
			}
			FString ObservedMessages;
			for (const FText& Message : Messages)
			{
				if (!ObservedMessages.IsEmpty())
				{
					ObservedMessages += TEXT(" | ");
				}
				ObservedMessages += Message.ToString();
			}
			const FBattleEvent* CappedEvent = CappedAction.Events.FindByPredicate(
				[](const FBattleEvent& Event)
				{
					return Event.GetType() == EBattleEventType::EffectCapped;
				});
			AddError(FString::Printf(
				TEXT("Expected cap message '%s'; observed '%s'; cap stat %d before %lld after %lld delta %lld."),
				*ExpectedMessage,
				*ObservedMessages,
				CappedEvent != nullptr && CappedEvent->GetAffectedStat().IsSet()
					? static_cast<int32>(CappedEvent->GetAffectedStat().GetValue()) : -1,
				CappedEvent != nullptr && CappedEvent->GetNumericBefore().IsSet()
					? CappedEvent->GetNumericBefore().GetValue() : -99,
				CappedEvent != nullptr && CappedEvent->GetNumericAfter().IsSet()
					? CappedEvent->GetNumericAfter().GetValue() : -99,
				CappedEvent != nullptr && CappedEvent->GetNumericDelta().IsSet()
					? CappedEvent->GetNumericDelta().GetValue() : -99));
			return false;
		};
	TestTrue(
		TEXT("A stat already at +6 uses the accepted maximum message"),
		VerifyStatCapMessage(
			11610,
			TEXT("Move.Step6.AttackOne"),
			TEXT("Charizard's Attack won't go any higher!")));
	TestTrue(
		TEXT("A stat already at -6 uses the accepted minimum message"),
		VerifyStatCapMessage(
			11611,
			TEXT("Move.Step6.SpecialDefenseMinusOne"),
			TEXT("Charizard's Special Defense won't go any lower!")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleSpecialEffectDuplicateMajorStatusFailureTest,
	"PokemonSolarus.Battle.Step6.SpecialEffectFeedback.DuplicateMajorStatusFails",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSpecialEffectDuplicateMajorStatusFailureTest::RunTest(
	const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleSpecialEffectFeedbackTestsPrivate;
	Canonical::FCatalogFixture Production;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Production, Error))
	{
		AddError(Error);
		return false;
	}
	FBattleDefinitionCatalog Catalog;
	if (!TryBuildStep6Catalog(Production.Catalog, Catalog, Error))
	{
		AddError(Error);
		return false;
	}
	TUniquePtr<FBattleEngine> Engine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(11640, TEXT("Move.Step6.Poison"), TEXT("Move.SwordsDance")),
			Engine,
			Error)
		|| !TryLockFightTurn(
			*Engine, TEXT("Move.Step6.Poison"), TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence Applied;
	FEndTurnEvidence EndTurn;
	if (!TryResolveNextFightAction(*Engine, Applied, Error)
		|| !TryResolveEndTurn(*Engine, EndTurn, Error)
		|| !TryLockFightTurn(
			*Engine, TEXT("Move.Step6.Poison"), TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence Duplicate;
	if (!TryResolveNextFightAction(*Engine, Duplicate, Error))
	{
		AddError(Error);
		return false;
	}
	const FBattleEvent* Failed = Duplicate.Events.FindByPredicate(
		[](const FBattleEvent& Event)
		{
			return Event.GetType() == EBattleEventType::EffectFailed;
		});
	if (!TestTrue(
			TEXT("A duplicate major-status attempt publishes its affected status"),
			Failed != nullptr
				&& Failed->GetAffectedConditionId()
					== TOptional<FConditionId>(FBattleMajorStatusRules::GetPoisonId())))
	{
		return false;
	}
	FTestWorldWrapper World;
	ABattleGameMode* GameMode = SpawnGameMode(*this, World);
	if (!TestNotNull(TEXT("The duplicate-status feedback GameMode exists"), GameMode))
	{
		return false;
	}
	TArray<FText> Messages;
	if (!TestTrue(
			TEXT("Duplicate major-status feedback builds from public facts"),
			FBattleSpecialEffectFeedbackTestFixture::TryBuildFight(
				*GameMode,
				Duplicate.Action,
				Duplicate.Before,
				Duplicate.After,
				Duplicate.Events,
				Messages,
				Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Duplicate major-status feedback has two messages"), Messages.Num(), 2);
	TestEqual(
		TEXT("Duplicate major-status feedback uses the accepted failure wording"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("But it failed!")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleSpecialEffectConfusionWithMajorStatusTest,
	"PokemonSolarus.Battle.Step6.SpecialEffectFeedback.ConfusionWithMajorStatus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSpecialEffectConfusionWithMajorStatusTest::RunTest(
	const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleSpecialEffectFeedbackTestsPrivate;
	Canonical::FCatalogFixture Production;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Production, Error))
	{
		AddError(Error);
		return false;
	}
	FBattleDefinitionCatalog Catalog;
	if (!TryBuildStep6Catalog(Production.Catalog, Catalog, Error))
	{
		AddError(Error);
		return false;
	}
	TUniquePtr<FBattleEngine> Engine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(
				11641,
				TEXT("Move.Step6.Poison"),
				TEXT("Move.SwordsDance"),
				INDEX_NONE,
				TEXT("Move.Step6.Volatile")),
			Engine,
			Error)
		|| !TryLockFightTurn(
			*Engine, TEXT("Move.Step6.Poison"), TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence PoisonApplied;
	FEndTurnEvidence PoisonTurn;
	if (!TryResolveNextFightAction(*Engine, PoisonApplied, Error)
		|| !TryResolveEndTurn(*Engine, PoisonTurn, Error)
		|| !TryLockFightTurn(
			*Engine, TEXT("Move.Step6.Volatile"), TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence Confusion;
	if (!TryResolveNextFightAction(*Engine, Confusion, Error))
	{
		AddError(Error);
		return false;
	}
	const FBattlerId TargetId = Canonical::MakeNumericId<FBattlerId>(21);
	const FBattleObservedBattler* BeforeTarget =
		Confusion.Before.FindObservedBattler(TargetId);
	TestTrue(
		TEXT("Confusion may target a battler with a major status"),
		BeforeTarget != nullptr
			&& BeforeTarget->MajorStatusId == FBattleMajorStatusRules::GetPoisonId());
	const FBattleEvent* ConfusionEvent = Confusion.Events.FindByPredicate(
		[](const FBattleEvent& Event)
		{
			return Event.GetType() == EBattleEventType::StatusChanged
				&& Event.GetAffectedConditionId()
					== TOptional<FConditionId>(FBattleVolatileRules::GetConfusionId());
		});
	if (!TestNotNull(TEXT("Confusion publishes a public StatusChanged event"), ConfusionEvent))
	{
		return false;
	}
	FTestWorldWrapper World;
	ABattleGameMode* GameMode = SpawnGameMode(*this, World);
	if (!TestNotNull(TEXT("The confusion feedback GameMode exists"), GameMode))
	{
		return false;
	}
	TArray<FText> Messages;
	if (!TestTrue(
			TEXT("Full Fight feedback accepts a move-caused Confusion application"),
			FBattleSpecialEffectFeedbackTestFixture::TryBuildFight(
				*GameMode,
				Confusion.Action,
				Confusion.Before,
				Confusion.After,
				Confusion.Events,
				Messages,
				Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Full Confusion application feedback has two messages"),
		Messages.Num(), 2);
	TestEqual(
		TEXT("Full Fight feedback preserves the affected-target Confusion wording"),
		Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
		FString(TEXT("Blastoise became confused!")));
	Messages.Reset();
	if (!TestTrue(
			TEXT("Confusion feedback builds for a major-status target"),
			FBattleSpecialEffectFeedbackTestFixture::TryAppend(
				*GameMode,
				Confusion.Action,
				Confusion.Before,
				Confusion.After,
				Confusion.Events,
				Messages,
				Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Confusion has one exact message"), Messages.Num(), 1);
	TestEqual(
		TEXT("Confusion uses the accepted affected-target wording"),
		Messages.IsValidIndex(0) ? Messages[0].ToString() : FString(),
		FString(TEXT("Blastoise became confused!")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleSpecialEffectSuppressionTest,
	"PokemonSolarus.Battle.Step6.SpecialEffectFeedback.Suppression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSpecialEffectSuppressionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleSpecialEffectFeedbackTestsPrivate;
	Canonical::FCatalogFixture Production;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Production, Error))
	{
		AddError(Error);
		return false;
	}
	FBattleDefinitionCatalog Catalog;
	if (!TryBuildStep6Catalog(Production.Catalog, Catalog, Error))
	{
		AddError(Error);
		return false;
	}
	FTestWorldWrapper World;
	ABattleGameMode* GameMode = SpawnGameMode(*this, World);
	if (!TestNotNull(TEXT("The suppression-test GameMode exists"), GameMode))
	{
		return false;
	}

	TUniquePtr<FBattleEngine> SleepEngine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(
				11619, TEXT("Move.Step6.AttackOne"), TEXT("Move.Step6.Sleep")),
			SleepEngine,
			Error)
		|| !TryLockFightTurn(
			*SleepEngine,
			TEXT("Move.Step6.AttackOne"), TEXT("Move.Step6.Sleep"), Error))
	{
		AddError(Error);
		return false;
	}
	FEndTurnEvidence SleepAppliedTurn;
	if (!TryResolveEndTurn(*SleepEngine, SleepAppliedTurn, Error)
		|| !TryLockFightTurn(
			*SleepEngine,
			TEXT("Move.Step6.AttackOne"), TEXT("Move.Step6.Sleep"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence SleepingAction;
	if (!TryResolveNextFightAction(*SleepEngine, SleepingAction, Error))
	{
		AddError(Error);
		return false;
	}
	TestTrue(TEXT("The sleeping action publishes a prevention fact"),
		HasEvent(SleepingAction.Events, EBattleEventType::EffectPrevented));
	TestTrue(TEXT("The sleeping action publishes a cancellation fact"),
		HasEvent(SleepingAction.Events, EBattleEventType::ActionCanceled));
	bool bStatusPreventionHandled = false;
	FText StatusPreventionMessage;
	if (!TestTrue(TEXT("Sleep prevention feedback is derived from public action facts"),
		FBattleSpecialEffectFeedbackTestFixture::TryBuildStatusPrevention(
			*GameMode,
			SleepingAction.Action,
			SleepingAction.Before,
			SleepingAction.Events,
			bStatusPreventionHandled,
			StatusPreventionMessage,
			Error)))
	{
		AddError(Error);
		return false;
	}
	TestTrue(TEXT("Sleep replaces the generic canceled-action text"),
		bStatusPreventionHandled);
	TestEqual(TEXT("Sleep uses the accepted affected-turn wording"),
		StatusPreventionMessage.ToString(),
		FString(TEXT("Charizard is fast asleep.")));

	TUniquePtr<FBattleEngine> VolatileEngine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(
				11620, TEXT("Move.Step6.Volatile"), TEXT("Move.SwordsDance")),
			VolatileEngine,
			Error)
		|| !TryLockFightTurn(
			*VolatileEngine,
			TEXT("Move.Step6.Volatile"),
			TEXT("Move.SwordsDance"),
			Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence Volatile;
	if (!TryResolveNextFightAction(*VolatileEngine, Volatile, Error))
	{
		AddError(Error);
		return false;
	}
	TArray<FText> Messages;
	TestTrue(TEXT("The volatile action publishes a StatusChanged fact"),
		HasEvent(Volatile.Events, EBattleEventType::StatusChanged));
	const FBattleEvent* ConfusionEvent = Volatile.Events.FindByPredicate(
		[](const FBattleEvent& Event)
		{
			return Event.GetType() == EBattleEventType::StatusChanged;
		});
	TestTrue(TEXT("The volatile event identifies Confusion without move-specific UI logic"),
		ConfusionEvent != nullptr
			&& ConfusionEvent->GetAffectedConditionId()
				== TOptional<FConditionId>(FBattleVolatileRules::GetConfusionId()));
	if (!TestTrue(TEXT("Volatile lifecycle produces public feedback"),
		FBattleSpecialEffectFeedbackTestFixture::TryAppend(
			*GameMode, Volatile.Action, Volatile.Before, Volatile.After,
			Volatile.Events, Messages, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Confusion application gets one exact message"), Messages.Num(), 1);
	if (Messages.Num() == 1)
	{
		TestEqual(TEXT("Confusion uses the accepted affected-target wording"),
			Messages[0].ToString(), FString(TEXT("Blastoise became confused!")));
	}
	Messages.Reset();

	TUniquePtr<FBattleEngine> StaleEngine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(
				11621, TEXT("Move.Step6.AttackOne"), TEXT("Move.SwordsDance")),
			StaleEngine,
			Error)
		|| !TryLockFightTurn(
			*StaleEngine,
			TEXT("Move.Step6.AttackOne"), TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence Changed;
	if (!TryResolveNextFightAction(*StaleEngine, Changed, Error))
	{
		AddError(Error);
		return false;
	}
	TestFalse(TEXT("A stale stat snapshot fails closed"),
		FBattleSpecialEffectFeedbackTestFixture::TryAppend(
			*GameMode, Changed.Action, Changed.Before, Changed.Before,
			Changed.Events, Messages, Error));
	TestTrue(TEXT("Fail-closed stat feedback publishes no partial text"),
		Messages.IsEmpty());

	TUniquePtr<FBattleEngine> CappedEngine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(
				11622, TEXT("Move.Step6.SpecialAttackThree"),
				TEXT("Move.SwordsDance")),
			CappedEngine,
			Error))
	{
		AddError(Error);
		return false;
	}
	for (int32 Turn = 0; Turn < 3; ++Turn)
	{
		if (!TryLockFightTurn(
				*CappedEngine,
				TEXT("Move.Step6.SpecialAttackThree"),
				TEXT("Move.SwordsDance"),
				Error))
		{
			AddError(Error);
			return false;
		}
		FActionEvidence PlayerAction;
		if (!TryResolveNextFightAction(*CappedEngine, PlayerAction, Error))
		{
			AddError(Error);
			return false;
		}
		if (Turn == 2)
		{
			TestTrue(TEXT("The third +3 attempt publishes the real cap fact"),
				HasEvent(PlayerAction.Events, EBattleEventType::EffectCapped));
			Messages.Reset();
			if (!TestTrue(TEXT("A capped attempt produces accepted cap feedback"),
				FBattleSpecialEffectFeedbackTestFixture::TryAppend(
					*GameMode, PlayerAction.Action, PlayerAction.Before,
					PlayerAction.After, PlayerAction.Events, Messages, Error)))
			{
				AddError(Error);
				return false;
			}
			TestEqual(TEXT("A capped attempt uses the accepted maximum message"),
				Messages.Num(), 1);
			TestEqual(TEXT("A capped attempt names the capped stat"),
				Messages.IsEmpty() ? FString() : Messages[0].ToString(),
				TEXT("Charizard's Special Attack won't go any higher!"));
		}
		FEndTurnEvidence EndTurn;
		if (!TryResolveEndTurn(*CappedEngine, EndTurn, Error))
		{
			AddError(Error);
			return false;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleSpecialEffectResidualOrderingTest,
	"PokemonSolarus.Battle.Step6.SpecialEffectFeedback.ResidualOrdering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSpecialEffectResidualOrderingTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleSpecialEffectFeedbackTestsPrivate;
	Canonical::FCatalogFixture Production;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Production, Error))
	{
		AddError(Error);
		return false;
	}
	FBattleDefinitionCatalog Catalog;
	if (!TryBuildStep6Catalog(Production.Catalog, Catalog, Error))
	{
		AddError(Error);
		return false;
	}
	FTestWorldWrapper World;
	ABattleGameMode* GameMode = SpawnGameMode(*this, World);
	if (!TestNotNull(TEXT("The residual-test GameMode exists"), GameMode))
	{
		return false;
	}

	TUniquePtr<FBattleEngine> DualEngine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(
				11630, TEXT("Move.Step6.Poison"), TEXT("Move.Step6.Toxic")),
			DualEngine,
			Error)
		|| !TryLockFightTurn(
			*DualEngine,
			TEXT("Move.Step6.Poison"), TEXT("Move.Step6.Toxic"), Error))
	{
		AddError(Error);
		return false;
	}
	FEndTurnEvidence DualEndTurn;
	if (!TryResolveEndTurn(*DualEngine, DualEndTurn, Error))
	{
		AddError(Error);
		return false;
	}
	bool bPresented = false;
	TestFalse(TEXT("A headless queue stops at the existing HUD boundary"),
		FBattleSpecialEffectFeedbackTestFixture::TryBuildEndTurnQueue(
			*GameMode, DualEndTurn.Before, DualEndTurn.After,
			DualEndTurn.Events, bPresented, Error));
	TestTrue(TEXT("The supported residual sequence was selected for presentation"),
		bPresented);
	TestEqual(TEXT("Headless presentation reports the exact missing dependency"),
		Error, FString(TEXT("The Battle HUD is unavailable for end-turn feedback.")));
	TestEqual(TEXT("Two poisoned battlers queue two ordered HP steps"),
		FBattleSpecialEffectFeedbackTestFixture::NumQueued(*GameMode), 2);
	TestTrue(TEXT("Pending poison feedback defers command-menu presentation"),
		FBattleSpecialEffectFeedbackTestFixture::IsPostTurnPresentationDeferred(
			*GameMode));

	FBattleEndTurnFeedbackStep First;
	FBattleEndTurnFeedbackStep Second;
	if (!TestTrue(TEXT("Both residual steps remain available in engine event order"),
		FBattleSpecialEffectFeedbackTestFixture::TryDequeue(*GameMode, First)
			&& FBattleSpecialEffectFeedbackTestFixture::TryDequeue(*GameMode, Second)))
	{
		return false;
	}
	TestTrue(TEXT("Both residual steps animate exact HP targets"),
		First.bAnimateHP && Second.bAnimateHP);
	TestTrue(TEXT("The dual residual queue targets each displayed battler once"),
		First.BattlerId != Second.BattlerId
			&& ((First.bPlayerTarget && !Second.bPlayerTarget)
				|| (!First.bPlayerTarget && Second.bPlayerTarget)));
	TestTrue(TEXT("Both dual residual messages use poison wording"),
		First.Message.ToString().Contains(TEXT("was hurt by poison!"))
			&& Second.Message.ToString().Contains(TEXT("was hurt by poison!")));
	const FBattleObservedBattler* DualPlayerBefore =
		DualEndTurn.Before.FindObservedBattler(
			Canonical::MakeNumericId<FBattlerId>(11));
	const FBattleObservedBattler* DualOpponentBefore =
		DualEndTurn.Before.FindObservedBattler(
			Canonical::MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("The dual residual proof includes Toxic and regular poison"),
		DualPlayerBefore != nullptr && DualOpponentBefore != nullptr
			&& DualPlayerBefore->MajorStatusId
				== FBattleMajorStatusRules::GetToxicId()
			&& DualOpponentBefore->MajorStatusId
				== FBattleMajorStatusRules::GetPoisonId());
	const FBattleObservedBattler* FirstAfter =
		DualEndTurn.After.FindObservedBattler(First.BattlerId);
	const FBattleObservedBattler* SecondAfter =
		DualEndTurn.After.FindObservedBattler(Second.BattlerId);
	TestTrue(TEXT("Both poison HP steps use the exact post-resolution snapshot values"),
		FirstAfter != nullptr && SecondAfter != nullptr
			&& First.TargetHP == FirstAfter->CurrentHP
			&& First.MaxHP == FirstAfter->MaxHP
			&& Second.TargetHP == SecondAfter->CurrentHP
			&& Second.MaxHP == SecondAfter->MaxHP);

	FTestWorldWrapper BurnWorld;
	ABattleGameMode* BurnGameMode = SpawnGameMode(*this, BurnWorld);
	if (!TestNotNull(TEXT("The burn-residual GameMode exists"), BurnGameMode))
	{
		return false;
	}
	TUniquePtr<FBattleEngine> BurnEngine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(
				11632, TEXT("Move.Step6.Burn"), TEXT("Move.SwordsDance")),
			BurnEngine,
			Error)
		|| !TryLockFightTurn(
			*BurnEngine,
			TEXT("Move.Step6.Burn"), TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FEndTurnEvidence BurnEndTurn;
	if (!TryResolveEndTurn(*BurnEngine, BurnEndTurn, Error))
	{
		AddError(Error);
		return false;
	}
	bPresented = false;
	TestFalse(TEXT("Headless burn feedback stops at the HUD boundary"),
		FBattleSpecialEffectFeedbackTestFixture::TryBuildEndTurnQueue(
			*BurnGameMode, BurnEndTurn.Before, BurnEndTurn.After,
			BurnEndTurn.Events, bPresented, Error));
	TestTrue(TEXT("Burn residual damage was selected for presentation"),
		bPresented);
	TestEqual(TEXT("Headless burn feedback reaches the existing HUD boundary"),
		Error, FString(TEXT("The Battle HUD is unavailable for end-turn feedback.")));
	TestEqual(TEXT("One burned battler queues one HP step"),
		FBattleSpecialEffectFeedbackTestFixture::NumQueued(*BurnGameMode), 1);
	FBattleEndTurnFeedbackStep Burn;
	if (!TestTrue(TEXT("The burn residual step remains available"),
		FBattleSpecialEffectFeedbackTestFixture::TryDequeue(*BurnGameMode, Burn)))
	{
		return false;
	}
	const FBattleObservedBattler* BurnAfter =
		BurnEndTurn.After.FindObservedBattler(Burn.BattlerId);
	TestEqual(TEXT("Burn residual uses the accepted wording"),
		Burn.Message.ToString(), FString(TEXT("Blastoise was hurt by its burn!")));
	TestTrue(TEXT("Burn animates the exact post-resolution HP value"),
		BurnAfter != nullptr && Burn.bAnimateHP && !Burn.bPlayerTarget
			&& Burn.TargetHP == BurnAfter->CurrentHP
			&& Burn.MaxHP == BurnAfter->MaxHP);

	FTestWorldWrapper FaintWorld;
	ABattleGameMode* FaintGameMode = SpawnGameMode(*this, FaintWorld);
	if (!TestNotNull(TEXT("The residual-faint GameMode exists"), FaintGameMode))
	{
		return false;
	}
	TUniquePtr<FBattleEngine> FaintEngine;
	if (!TryCreateEngine(
			Catalog,
			MakeStep6Setup(
				11631, TEXT("Move.Step6.Poison"), TEXT("Move.SwordsDance"), 1),
			FaintEngine,
			Error)
		|| !TryLockFightTurn(
			*FaintEngine,
			TEXT("Move.Step6.Poison"), TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence PoisonApplied;
	if (!TryResolveNextFightAction(*FaintEngine, PoisonApplied, Error))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("The low-HP target is poisoned by the expected move"),
		PoisonApplied.Action.Decision.GetMoveId().GetDefinitionId().GetName(),
		FName(TEXT("Move.Step6.Poison")));
	TestTrue(TEXT("The low-HP target receives the major-status event"),
		HasEvent(PoisonApplied.Events, EBattleEventType::StatusChanged));
	FEndTurnEvidence FaintEndTurn;
	if (!TryResolveEndTurn(*FaintEngine, FaintEndTurn, Error))
	{
		AddError(Error);
		return false;
	}
	bPresented = false;
	TestFalse(TEXT("Headless faint feedback stops at the HUD boundary"),
		FBattleSpecialEffectFeedbackTestFixture::TryBuildEndTurnQueue(
			*FaintGameMode, FaintEndTurn.Before, FaintEndTurn.After,
			FaintEndTurn.Events, bPresented, Error));
	TestEqual(TEXT("Headless faint feedback reaches the existing HUD boundary"),
		Error, FString(TEXT("The Battle HUD is unavailable for end-turn feedback.")));
	TestTrue(TEXT("Residual damage and fainting were selected for presentation"),
		bPresented);
	TestEqual(TEXT("Residual damage followed by faint queues two steps"),
		FBattleSpecialEffectFeedbackTestFixture::NumQueued(*FaintGameMode), 2);
	FBattleEndTurnFeedbackStep Damage;
	FBattleEndTurnFeedbackStep Fainted;
	if (!TestTrue(TEXT("The damage and faint steps dequeue in event order"),
		FBattleSpecialEffectFeedbackTestFixture::TryDequeue(*FaintGameMode, Damage)
			&& FBattleSpecialEffectFeedbackTestFixture::TryDequeue(
				*FaintGameMode, Fainted)))
	{
		return false;
	}
	TestEqual(TEXT("Residual cause text appears before faint text"),
		Damage.Message.ToString(), FString(TEXT("Blastoise was hurt by poison!")));
	TestTrue(TEXT("The residual damage step animates exactly to zero HP"),
		Damage.bAnimateHP && Damage.TargetHP == 0 && !Damage.bPlayerTarget);
	TestEqual(TEXT("Opponent faint feedback follows its residual HP step"),
		Fainted.Message.ToString(),
		FString(TEXT("The opposing Blastoise fainted!")));
	TestFalse(TEXT("The faint text does not start a second HP animation"),
		Fainted.bAnimateHP);

	Canonical::FSetupSpec ReserveSpec = MakeStep6Setup(
		11633, TEXT("Move.Step6.Poison"), TEXT("Move.SwordsDance"), 1);
	Canonical::FBattlerSpec Reserve;
	Reserve.TrainerValue = 2;
	Reserve.BattlerValue = 22;
	Reserve.PartyIndex = 1;
	Reserve.SpeciesId = FName(TEXT("Species.Gyarados"));
	Reserve.AbilityId = FName(TEXT("Ability.Intimidate"));
	Reserve.MoveIds = {FName(TEXT("Move.SwordsDance"))};
	ReserveSpec.Battlers.Add(MoveTemp(Reserve));
	TUniquePtr<FBattleEngine> ReserveEngine;
	if (!TryCreateEngine(Catalog, ReserveSpec, ReserveEngine, Error)
		|| !TryLockFightTurn(
			*ReserveEngine,
			TEXT("Move.Step6.Poison"), TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence ReservePoisonApplied;
	if (!TryResolveNextFightAction(
			*ReserveEngine, ReservePoisonApplied, Error))
	{
		AddError(Error);
		return false;
	}
	FEndTurnEvidence ReserveFaintEndTurn;
	if (!TryResolveEndTurn(*ReserveEngine, ReserveFaintEndTurn, Error))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Residual fainting with a reserve requests replacement"),
		ReserveEngine->GetSnapshot().GetPhase(),
		EBattlePhase::MandatoryReplacement);
	const TArray<FBattleDecisionRequest> ReplacementRequests =
		ReserveEngine->GetPendingDecisionRequests();
	FPartySlotId ReservePartySlot;
	check(FPartySlotId::TryCreate(1, ReservePartySlot));
	FBattleDecision Replacement;
	FBattleRejection ReplacementRejection;
	if (!TestTrue(TEXT("The fixed opponent reserve can enter after residual fainting"),
		ReplacementRequests.Num() == 1
			&& FBattleDecision::TryCreateReplacement(
				ReplacementRequests[0].GetStateVersion(),
				ReplacementRequests[0].GetDecisionOwnerTrainerId(),
				ReservePartySlot,
				ReplacementRequests[0].GetActingSlotId(),
				Replacement)
			&& ReplacementRequests[0].Allows(
				Replacement, ReplacementRejection)
			&& ReserveEngine->SubmitDecision(Replacement).WasAccepted()))
	{
		return false;
	}
	TestEqual(TEXT("Replacement returns the interrupted residual turn to its boundary"),
		ReserveEngine->GetSnapshot().GetPhase(), EBattlePhase::EndOfTurn);
	FTestWorldWrapper ContinuationWorld;
	ABattleGameMode* ContinuationGameMode = SpawnGameMode(
		*this, ContinuationWorld);
	if (!TestNotNull(TEXT("The residual continuation GameMode exists"),
		ContinuationGameMode))
	{
		return false;
	}
	FBattleEngine* ContinuedEngine = ReserveEngine.Get();
	FBattleSpecialEffectFeedbackTestFixture::SetEngine(
		*ContinuationGameMode, MoveTemp(ReserveEngine));
	TestFalse(TEXT("Headless continuation stops only at the next HUD boundary"),
		FBattleSpecialEffectFeedbackTestFixture::ContinueAfterEndTurn(
			*ContinuationGameMode, Error));
	TestEqual(TEXT("Residual replacement continuation reaches command selection"),
		ContinuedEngine->GetSnapshot().GetPhase(), EBattlePhase::Selecting);
	TestEqual(TEXT("The old active-phase Battle Error is not returned"),
		Error, FString(TEXT("The next Battle command request could not be presented.")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleFightEffectivenessFeedbackTest,
	"PokemonSolarus.Battle.Step6.SpecialEffectFeedback.FightEffectiveness",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleFightEffectivenessFeedbackTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleSpecialEffectFeedbackTestsPrivate;
	Canonical::FCatalogFixture Production;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Production, Error))
	{
		AddError(Error);
		return false;
	}
	FTestWorldWrapper World;
	ABattleGameMode* GameMode = SpawnGameMode(*this, World);
	if (!TestNotNull(TEXT("The effectiveness feedback GameMode exists"), GameMode))
	{
		return false;
	}
	TUniquePtr<FBattleEngine> Engine;
	if (!TryCreateEngine(Production.Catalog,
			MakeStep6Setup(11650, TEXT("Move.Flamethrower"), TEXT("Move.WaterPulse")),
			Engine, Error)
		|| !TryLockFightTurn(*Engine, TEXT("Move.Flamethrower"),
			TEXT("Move.WaterPulse"), Error))
	{
		AddError(Error);
		return false;
	}
	const TCHAR* ExpectedLines[] = {
		TEXT("It's not very effective..."), TEXT("It's super effective!")};
	for (int32 ActionIndex = 0; ActionIndex < 2; ++ActionIndex)
	{
		FActionEvidence Evidence;
		if (!TryResolveNextFightAction(*Engine, Evidence, Error))
		{
			AddError(Error);
			return false;
		}
		TArray<FText> Messages;
		if (!TestTrue(TEXT("Resolved Fight feedback builds"),
				FBattleSpecialEffectFeedbackTestFixture::TryBuildFight(
					*GameMode, Evidence.Action, Evidence.Before, Evidence.After,
					Evidence.Events, Messages, Error)))
		{
			AddError(Error);
			return false;
		}
		TestTrue(TEXT("The move announcement precedes effectiveness"),
			Messages.Num() >= 2
				&& Messages[0].ToString().Contains(TEXT(" used ")));
		TestEqual(TEXT("The hit reports its resolved effectiveness"),
			Messages.IsValidIndex(1) ? Messages[1].ToString() : FString(),
			FString(ExpectedLines[ActionIndex]));
	}

	TUniquePtr<FBattleEngine> NeutralEngine;
	if (!TryCreateEngine(Production.Catalog,
			MakeStep6Setup(11651, TEXT("Move.Tackle"), TEXT("Move.SwordsDance")),
			NeutralEngine, Error)
		|| !TryLockFightTurn(*NeutralEngine, TEXT("Move.Tackle"),
			TEXT("Move.SwordsDance"), Error))
	{
		AddError(Error);
		return false;
	}
	FActionEvidence Neutral;
	if (!TryResolveNextFightAction(*NeutralEngine, Neutral, Error))
	{
		AddError(Error);
		return false;
	}
	TArray<FText> NeutralMessages;
	if (!TestTrue(TEXT("Neutral Fight feedback builds"),
			FBattleSpecialEffectFeedbackTestFixture::TryBuildFight(
				*GameMode, Neutral.Action, Neutral.Before, Neutral.After,
				Neutral.Events, NeutralMessages, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("A neutral hit has no effectiveness line"),
		NeutralMessages.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleSpecialEffectSeveralStatChangesTest,
	"PokemonSolarus.Battle.Step6.SpecialEffectFeedback.SeveralStatChanges",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// One action may change several stats, or one stat twice when an ability answers a drop.
bool FBattleSpecialEffectSeveralStatChangesTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleSpecialEffectFeedbackTestsPrivate;
	Canonical::FCatalogFixture Production;
	FString Error;
	if (!Canonical::TryLoadProductionFixture(*this, Production, Error))
	{
		AddError(Error);
		return false;
	}
	FTestWorldWrapper World;
	ABattleGameMode* GameMode = SpawnGameMode(*this, World);
	if (!TestNotNull(TEXT("The Step 6 feedback GameMode exists"), GameMode))
	{
		return false;
	}

	struct FCase
	{
		const TCHAR* Move;
		const TCHAR* OpponentSpecies;
		const TCHAR* OpponentAbility;
		const TCHAR* Expected;
	};
	const FCase Cases[] = {
		{TEXT("Move.DragonDance"), TEXT("Species.Blastoise"), TEXT("Ability.Torrent"),
			TEXT("Charizard's Attack rose! | Charizard's Speed rose!")},
		{TEXT("Move.Growl"), TEXT("Species.Blastoise"), TEXT("Ability.Torrent"),
			TEXT("Blastoise's Attack fell!")},
		{TEXT("Move.Growl"), TEXT("Species.Primeape"), TEXT("Ability.Defiant"),
			TEXT("Primeape's Attack fell!")}};
	uint64 BattleValue = 11700;
	for (const FCase& Case : Cases)
	{
		const FString Label = FString::Printf(TEXT("%s against %s"), Case.Move, Case.OpponentAbility);
		Canonical::FSetupSpec Setup =
			MakeStep6Setup(BattleValue++, Case.Move, TEXT("Move.SwordsDance"));
		Setup.Battlers[1].SpeciesId = FName(Case.OpponentSpecies);
		Setup.Battlers[1].AbilityId = FName(Case.OpponentAbility);
		TUniquePtr<FBattleEngine> Engine;
		FActionEvidence Evidence;
		if (!TryCreateEngine(Production.Catalog, Setup, Engine, Error)
			|| !TryLockFightTurn(*Engine, Case.Move, TEXT("Move.SwordsDance"), Error)
			|| !TryResolveNextFightAction(*Engine, Evidence, Error))
		{
			AddError(Label + TEXT(": ") + Error);
			return false;
		}
		TArray<FText> Messages;
		if (!TestTrue(Label + TEXT(" builds feedback"),
			FBattleSpecialEffectFeedbackTestFixture::TryAppend(
				*GameMode, Evidence.Action, Evidence.Before, Evidence.After,
				Evidence.Events, Messages, Error)))
		{
			AddError(Error);
			continue;
		}
		TArray<FString> Lines;
		for (const FText& Message : Messages)
		{
			Lines.Add(Message.ToString());
		}
		TestEqual(Label + TEXT(" names every change the move made"),
			FString::Join(Lines, TEXT(" | ")), FString(Case.Expected));
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
