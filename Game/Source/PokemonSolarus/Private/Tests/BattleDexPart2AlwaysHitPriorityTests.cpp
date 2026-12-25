#if WITH_DEV_AUTOMATION_TESTS

#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleHitResolver.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2AlwaysHitPriorityPrivate
{
using namespace BattleCanonicalIntegrationTestSupport;

struct FCase
{
	const TCHAR* Id;
	EPokemonType Type;
	EBattleMoveCategory Category;
	int32 Power;
	int32 PP;
	bool bAlwaysHits;
	int32 Accuracy;
	int32 Priority;
	bool bContact;
	bool bPunch = false;
};

const FCase Cases[] = {
	{TEXT("Move.AerialAce"), EPokemonType::Flying, EBattleMoveCategory::Physical, 60, 20, true, 0, 0, true},
	{TEXT("Move.AuraSphere"), EPokemonType::Fighting, EBattleMoveCategory::Special, 80, 20, true, 0, 0, false},
	{TEXT("Move.FeintAttack"), EPokemonType::Dark, EBattleMoveCategory::Physical, 60, 20, true, 0, 0, true},
	{TEXT("Move.MagicalLeaf"), EPokemonType::Grass, EBattleMoveCategory::Special, 60, 20, true, 0, 0, false},
	{TEXT("Move.MagnetBomb"), EPokemonType::Steel, EBattleMoveCategory::Physical, 60, 20, true, 0, 0, false},
	{TEXT("Move.ShadowPunch"), EPokemonType::Ghost, EBattleMoveCategory::Physical, 60, 20, true, 0, 0, true, true},
	{TEXT("Move.ShockWave"), EPokemonType::Electric, EBattleMoveCategory::Special, 60, 20, true, 0, 0, false},
	{TEXT("Move.AquaJet"), EPokemonType::Water, EBattleMoveCategory::Physical, 40, 20, false, 100, 1, true},
	{TEXT("Move.BulletPunch"), EPokemonType::Steel, EBattleMoveCategory::Physical, 40, 30, false, 100, 1, true, true},
	{TEXT("Move.ExtremeSpeed"), EPokemonType::Normal, EBattleMoveCategory::Physical, 80, 5, false, 100, 2, true},
	{TEXT("Move.IceShard"), EPokemonType::Ice, EBattleMoveCategory::Physical, 40, 30, false, 100, 1, false},
	{TEXT("Move.MachPunch"), EPokemonType::Fighting, EBattleMoveCategory::Physical, 40, 30, false, 100, 1, true, true},
	{TEXT("Move.VacuumWave"), EPokemonType::Fighting, EBattleMoveCategory::Special, 40, 30, false, 100, 1, false},
	{TEXT("Move.VitalThrow"), EPokemonType::Fighting, EBattleMoveCategory::Physical, 70, 10, true, 0, -1, true},
};

FSetupSpec MakeSpec(FName PlayerMove, FName OpponentMove, int32 Index)
{
	FSetupSpec Spec;
	Spec.BattleValue = 16800 + Index;
	Spec.EncounterKind = EBattleEncounterKind::Trainer;
	Spec.Format = EBattleFormat::Single;
	Spec.Trainers = {
		{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
		{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
	FBattlerSpec Player;
	Player.TrainerValue = 1;
	Player.BattlerValue = 11;
	Player.SpeciesId = FName(TEXT("Species.Charizard"));
	Player.AbilityId = FName(TEXT("Ability.Blaze"));
	Player.MoveIds = {PlayerMove};
	Spec.Battlers.Add(Player);
	FBattlerSpec Opponent;
	Opponent.TrainerValue = 2;
	Opponent.BattlerValue = 21;
	Opponent.SpeciesId = FName(TEXT("Species.Blastoise"));
	Opponent.AbilityId = FName(TEXT("Ability.Torrent"));
	Opponent.MoveIds = {OpponentMove};
	Spec.Battlers.Add(Opponent);
	Spec.Active = {
		{EBattleSide::Player, EBattlePosition::Left, 1, 11},
		{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
	return Spec;
}

bool RunTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& Error,
	FName PlayerMove, FName OpponentMove, bool bFinishEndTurn = false)
{
	const FChoiceProvider Provider = [PlayerMove, OpponentMove](
		const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
	{
		const bool bPlayer = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1);
		Choice.Kind = EChoiceKind::Fight;
		Choice.DefinitionId = bPlayer ? PlayerMove : OpponentMove;
		Choice.ActiveTarget = MakeActiveSlotId(
			bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
		return true;
	};
	return LockTurn(Engine, Provider, Evidence, Error)
		&& ExecuteLockedQueue(Engine, Evidence, Error)
		&& (!bFinishEndTurn || Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn
			|| ResolveEndTurn(Engine, Evidence, Error));
}

bool RunOne(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FSetupSpec& Spec, FName PlayerMove, FName OpponentMove,
	FRunEvidence& Evidence, const FString& Label, uint64 Seed = 5)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	const FDriveFunction Drive = [PlayerMove, OpponentMove](
		FBattleEngine& Engine, FRunEvidence& OutEvidence, FString& OutError)
	{
		return RunTurn(Engine, OutEvidence, OutError, PlayerMove, OpponentMove);
	};
	return RunDeterministicTwins(Test, Label, Fixture.Catalog, Setup, Drive, &Evidence, Seed);
}

const FBattleEvent* FindMoveUsed(const FBattleReplayRecord& Replay, FName MoveId)
{
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetType() == EBattleEventType::MoveUsed
				&& Event.GetSource().DefinitionId.GetName() == MoveId)
				return &Event;
	return nullptr;
}

int32 CountActionEvents(const FBattleReplayRecord& Replay, FActionId ActionId, EBattleEventType Type)
{
	int32 Count = 0;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId && Event.GetType() == Type) ++Count;
	return Count;
}

uint64 FirstOrdinal(const FBattleReplayRecord& Replay, FActionId ActionId, EBattleEventType Type)
{
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId && Event.GetType() == Type)
				return Event.GetEventOrdinal();
	return 0;
}

int32 CountAccuracyDraws(const FBattleReplayRecord& Replay, FActionId ActionId)
{
	int32 Count = 0;
	for (const FBattleRandomDraw& Draw : Replay.GetRandomTrace())
		if (Draw.ActionId == ActionId
			&& Draw.RulePurpose == FBattleEffectExecutor::GetAccuracyRulePurpose()) ++Count;
	return Count;
}

bool CheckDefinition(FAutomationTestBase& Test, const FBattleMoveDefinition& Move, const FCase& Case)
{
	const EBattleMoveFlags ExpectedFlags = EBattleMoveFlags::BlockedByProtect
		| (Case.bContact ? EBattleMoveFlags::MakesContact : EBattleMoveFlags::None)
		| (Case.bPunch ? EBattleMoveFlags::Punch : EBattleMoveFlags::None);
	bool bValid = Test.TestTrue(FString(Case.Id) + TEXT(" exact catalog facts"),
		Move.Type == Case.Type && Move.Category == Case.Category
		&& Move.Power == Case.Power && Move.BasePP == Case.PP
		&& Move.bAlwaysHits == Case.bAlwaysHits && Move.Accuracy == Case.Accuracy
		&& Move.Priority == Case.Priority && Move.bUsesPP && Move.bAllowsPPBoosts
		&& Move.TargetClass == EBattleTargetClass::SelectedOpponent
		&& Move.Flags == ExpectedFlags);
	if (!Test.TestEqual(FString(Case.Id) + TEXT(" has one effect"), Move.Effects.Num(), 1)) return false;
	const FBattleMoveEffectDescriptor& Effect = Move.Effects[0];
	bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" has only neutral resolved-target Damage"),
		Effect.Order == 0 && Effect.Kind == EBattleMoveEffectKind::Damage
		&& Effect.Target == EBattleEffectTarget::ResolvedTarget
		&& !Effect.ConditionId.IsValid() && !Effect.ItemId.IsValid()
		&& Effect.HeldItemOperation == EBattleMoveHeldItemOperation::None
		&& static_cast<uint8>(Effect.Stat) == 255
		&& Effect.ChanceNumerator == 1 && Effect.ChanceDenominator == 1
		&& Effect.MagnitudeNumerator == 0 && Effect.MagnitudeDenominator == 1
		&& Effect.MinimumCount == 0 && Effect.MaximumCount == 0
		&& Effect.DurationTurns == 0 && Effect.LayerCount == 0
		&& Effect.Flags == EBattleMoveEffectFlags::None);
	return bValid;
}

bool CheckHitAndPP(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, const FRunEvidence& Evidence, bool bExpectDamage,
	EBattleEventType ExpectedBlock = EBattleEventType::Damage)
{
	const FBattleEvent* Used = FindMoveUsed(Evidence.Replay, FName(Case.Id));
	if (!Test.TestNotNull(FString(Case.Id) + TEXT(" publishes MoveUsed"), Used)) return false;
	const FActionId ActionId = Used->GetActionId();
	const FBattlePartyEntrySetup* Actor =
		Evidence.Replay.GetFinalSnapshot().FindBattler(MakeNumericId<FBattlerId>(11));
	bool bValid = Test.TestTrue(FString(Case.Id) + TEXT(" consumes one PP"),
		Actor != nullptr && !Actor->Moves.IsEmpty()
		&& Actor->Moves[0].CurrentPP == Case.PP - 1);
	bValid &= Test.TestEqual(FString(Case.Id) + TEXT(" damage event matches reachability"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Damage) > 0, bExpectDamage);
	bValid &= Test.TestEqual(FString(Case.Id) + TEXT(" action completes once"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::ActionCompleted), 1);
	if (bExpectDamage)
	{
		const FBattleObservedBattler* Target =
			Evidence.Replay.GetFinalSnapshot().FindObservedBattler(MakeNumericId<FBattlerId>(21));
		bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" reduces target HP"),
			Target != nullptr && Target->CurrentHP < Target->MaxHP);
		bValid &= Test.TestTrue(FString(Case.Id) + TEXT(" feedback precedes completion"),
			FirstOrdinal(Evidence.Replay, ActionId, EBattleEventType::Damage) > 0
			&& FirstOrdinal(Evidence.Replay, ActionId, EBattleEventType::Damage)
				< FirstOrdinal(Evidence.Replay, ActionId, EBattleEventType::ActionCompleted));
	}
	else
	{
		bValid &= Test.TestEqual(FString(Case.Id) + TEXT(" publishes exact block feedback"),
			CountActionEvents(Evidence.Replay, ActionId, ExpectedBlock), 1);
	}
	bValid &= Test.TestEqual(FString(Case.Id) + TEXT(" uses expected accuracy RNG"),
		CountAccuracyDraws(Evidence.Replay, ActionId), Case.bAlwaysHits ? 0 : (bExpectDamage ? 1 : 0));
	return bValid && ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, Case.Id);
}

bool CheckAdverseAccuracy(FAutomationTestBase& Test, const FCase& Case)
{
	FBattleAccuracyCheckInput Input;
	Input.bAlwaysHits = Case.bAlwaysHits;
	Input.BaseAccuracy = Case.Accuracy;
	Input.AttackerStages.ApplyChange(EBattleStat::Accuracy, -6);
	Input.DefenderStages.ApplyChange(EBattleStat::Evasion, 6);
	Input.RandomContext.BattleId = MakeNumericId<FBattleId>(17001);
	Input.RandomContext.TurnId = MakeNumericId<FTurnId>(1);
	Input.RandomContext.ActionId = MakeNumericId<FActionId>(1);
	Input.RandomContext.ResolutionId = MakeNumericId<FResolutionId>(1);
	Input.RandomContext.RulePurpose = FBattleEffectExecutor::GetAccuracyRulePurpose();
	BattleTest::FSequenceBattleRandom Random(Case.bAlwaysHits
		? TArray<uint32>{} : TArray<uint32>{99});
	FBattleAccuracyCheckResult Result;
	EBattleHitResolverError Error = EBattleHitResolverError::None;
	if (!Test.TestTrue(FString(Case.Id) + TEXT(" resolves adverse accuracy stages"),
		FBattleHitResolver::TryResolveAccuracy(Input, Random, Result, Error))) return false;
	return Test.TestTrue(FString(Case.Id) + TEXT(" distinguishes literal hit from numeric miss"),
		Result.Outcome == (Case.bAlwaysHits
			? EBattleAccuracyCheckOutcome::Hit : EBattleAccuracyCheckOutcome::Miss)
		&& Result.bDrawConsumed != Case.bAlwaysHits
		&& Random.GetTrace().Num() == (Case.bAlwaysHits ? 0 : 1));
}

bool CheckPriorityPair(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	FName PlayerMove, FName OpponentMove, int32 Index, bool bPlayerFirst)
{
	FSetupSpec Spec = MakeSpec(PlayerMove, OpponentMove, Index);
	Spec.Battlers[0].SpeciesId = FName(TEXT("Species.Blastoise"));
	Spec.Battlers[0].AbilityId = FName(TEXT("Ability.Torrent"));
	Spec.Battlers[1].SpeciesId = FName(TEXT("Species.Charizard"));
	Spec.Battlers[1].AbilityId = FName(TEXT("Ability.Blaze"));
	FRunEvidence Evidence;
	const FString Label = FString::Printf(TEXT("%s versus %s priority"),
		*PlayerMove.ToString(), *OpponentMove.ToString());
	if (!RunOne(Test, Fixture, Spec, PlayerMove, OpponentMove, Evidence, Label)) return false;
	const FBattleEvent* PlayerUsed = FindMoveUsed(Evidence.Replay, PlayerMove);
	const FBattleEvent* OpponentUsed = FindMoveUsed(Evidence.Replay, OpponentMove);
	if (!Test.TestNotNull(Label + TEXT(" player MoveUsed"), PlayerUsed)
		|| !Test.TestNotNull(Label + TEXT(" opponent MoveUsed"), OpponentUsed)) return false;
	return Test.TestEqual(Label + TEXT(" orders real actions by frozen priority"),
		PlayerUsed->GetEventOrdinal() < OpponentUsed->GetEventOrdinal(), bPlayerFirst)
		&& ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, Label);
}

bool CheckSubstituteOrFly(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	bool bSubstitute)
{
	const FName Attack(TEXT("Move.AerialAce"));
	const FName FirstOpponent = bSubstitute ? FName(TEXT("Move.Substitute"))
		: FName(TEXT("Move.Fly"));
	const FString Label = bSubstitute ? TEXT("Aerial Ace into Substitute")
		: TEXT("Aerial Ace into Fly charge");
	FSetupSpec Spec = MakeSpec(TEXT("Move.SwordsDance"), FirstOpponent,
		bSubstitute ? 102 : 103);
	Spec.Battlers[0].MoveIds.Add(Attack);
	if (bSubstitute) Spec.Battlers[1].MoveIds.Add(TEXT("Move.SwordsDance"));
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	const FDriveFunction Drive = [bSubstitute, FirstOpponent, Attack](
		FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
	{
		if (!RunTurn(Engine, Evidence, DriveError, TEXT("Move.SwordsDance"),
			FirstOpponent, true)) return false;
		const FBattleObservedBattler* Before = Engine.GetSnapshot().FindObservedBattler(
			MakeNumericId<FBattlerId>(21));
		if (Before == nullptr)
		{
			DriveError = TEXT("Target missing after setup turn.");
			return false;
		}
		const int32 BeforeHP = Before->CurrentHP;
		if (!RunTurn(Engine, Evidence, DriveError, Attack,
			bSubstitute ? FName(TEXT("Move.SwordsDance")) : FirstOpponent)) return false;
		const FBattleObservedBattler* After = Engine.GetSnapshot().FindObservedBattler(
			MakeNumericId<FBattlerId>(21));
		if (After == nullptr || After->CurrentHP != BeforeHP)
		{
			DriveError = TEXT("Attack bypassed Substitute or Fly charge and changed target HP.");
			return false;
		}
		return true;
	};
	FRunEvidence Evidence;
	if (!RunDeterministicTwins(Test, Label, Fixture.Catalog, Setup, Drive, &Evidence, 5))
		return false;
	const FBattleEvent* Used = FindMoveUsed(Evidence.Replay, Attack);
	if (!Test.TestNotNull(Label + TEXT(" publishes MoveUsed"), Used)) return false;
	const FActionId ActionId = Used->GetActionId();
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
		MakeNumericId<FBattlerId>(11));
	bool bValid = Test.TestTrue(Label + TEXT(" consumes one attack PP"), Actor != nullptr
		&& Actor->Moves.Num() == 2 && Actor->Moves[1].CurrentPP == 19);
	bValid &= Test.TestEqual(Label + TEXT(" skips accuracy RNG"),
		CountAccuracyDraws(Evidence.Replay, ActionId), 0);
	bValid &= Test.TestEqual(Label + TEXT(" completes the attack"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::ActionCompleted), 1);
	bValid &= Test.TestEqual(Label + TEXT(" publishes no underlying HP change"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::HPChanged), 0);
	if (bSubstitute)
	{
		bValid &= Test.TestTrue(Label + TEXT(" damages the Substitute"),
			CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Damage) > 0);
	}
	else
	{
		bValid &= Test.TestEqual(Label + TEXT(" emits unreachable feedback"),
			CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Unreachable), 1);
		bValid &= Test.TestEqual(Label + TEXT(" does not deal damage"),
			CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Damage), 0);
	}
	return bValid && ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, Label);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDexPart2AlwaysHitPriorityTest,
	"PokemonSolarus.Battle.DexPart2.AlwaysHitPriority",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDexPart2AlwaysHitPriorityTest::RunTest(const FString& Parameters)
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using namespace BattleDexPart2AlwaysHitPriorityPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}
	bool bValid = true;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Cases); ++Index)
	{
		const FCase& Case = Cases[Index];
		const FBattleMoveDefinition* Move =
			Fixture.Catalog.FindMove(MakeDefinitionId<FMoveId>(Case.Id));
		if (!TestNotNull(FString(Case.Id) + TEXT(" is catalog-backed"), Move)) return false;
		bValid &= CheckDefinition(*this, *Move, Case);
		bValid &= CheckAdverseAccuracy(*this, Case);
		const FSetupSpec Spec = MakeSpec(FName(Case.Id), FName(TEXT("Move.SwordsDance")), Index);
		FRunEvidence Evidence;
		if (!RunOne(*this, Fixture, Spec, FName(Case.Id),
			FName(TEXT("Move.SwordsDance")), Evidence, Case.Id, 5 + Index)) return false;
		bValid &= CheckHitAndPP(*this, Fixture, Case, Evidence, true);
	}
	FSetupSpec Immune = MakeSpec(TEXT("Move.ShockWave"), TEXT("Move.SwordsDance"), 100);
	Immune.Battlers[1].SpeciesId = FName(TEXT("Species.Dugtrio"));
	Immune.Battlers[1].AbilityId = FName(TEXT("Ability.SandVeil"));
	FRunEvidence ImmuneEvidence;
	if (!RunOne(*this, Fixture, Immune, TEXT("Move.ShockWave"),
		TEXT("Move.SwordsDance"), ImmuneEvidence, TEXT("Shock Wave into Ground"))) return false;
	bValid &= CheckHitAndPP(*this, Fixture, Cases[6], ImmuneEvidence, false, EBattleEventType::Immunity);

	FSetupSpec Protected = MakeSpec(TEXT("Move.AerialAce"), TEXT("Move.Protect"), 101);
	FRunEvidence ProtectedEvidence;
	if (!RunOne(*this, Fixture, Protected, TEXT("Move.AerialAce"),
		TEXT("Move.Protect"), ProtectedEvidence, TEXT("Aerial Ace into Protect"))) return false;
	bValid &= CheckHitAndPP(*this, Fixture, Cases[0], ProtectedEvidence, false, EBattleEventType::Protected);
	bValid &= CheckSubstituteOrFly(*this, Fixture, true);
	bValid &= CheckSubstituteOrFly(*this, Fixture, false);

	bValid &= CheckPriorityPair(*this, Fixture, TEXT("Move.ExtremeSpeed"), TEXT("Move.AquaJet"), 110, true);
	bValid &= CheckPriorityPair(*this, Fixture, TEXT("Move.AquaJet"), TEXT("Move.Scratch"), 111, true);
	bValid &= CheckPriorityPair(*this, Fixture, TEXT("Move.AerialAce"), TEXT("Move.AquaJet"), 112, false);
	bValid &= CheckPriorityPair(*this, Fixture, TEXT("Move.VitalThrow"), TEXT("Move.Scratch"), 113, false);
	return bValid;
}

#endif // WITH_DEV_AUTOMATION_TESTS
