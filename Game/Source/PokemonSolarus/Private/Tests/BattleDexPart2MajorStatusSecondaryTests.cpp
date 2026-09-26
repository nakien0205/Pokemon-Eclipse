#if WITH_DEV_AUTOMATION_TESTS

#include "BattleCanonicalIntegrationTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2MajorStatusSecondaryPrivate
{
using namespace BattleCanonicalIntegrationTestSupport;

struct FCase
{
	const TCHAR* Move;
	const TCHAR* Condition;
	EPokemonType Type;
	EBattleMoveCategory Category;
	int32 Power;
	int32 PP;
	int32 Accuracy;
	int32 Chance;
	bool bContact;
};

const FCase Cases[] = {
	{TEXT("Move.FirePunch"), TEXT("Condition.Burn"), EPokemonType::Fire, EBattleMoveCategory::Physical, 75, 15, 100, 10, true},
	{TEXT("Move.IcePunch"), TEXT("Condition.Freeze"), EPokemonType::Ice, EBattleMoveCategory::Physical, 75, 15, 100, 10, true},
	{TEXT("Move.ThunderPunch"), TEXT("Condition.Paralysis"), EPokemonType::Electric, EBattleMoveCategory::Physical, 75, 15, 100, 10, true},
	{TEXT("Move.PoisonSting"), TEXT("Condition.Poison"), EPokemonType::Poison, EBattleMoveCategory::Physical, 15, 35, 100, 30, false},
	{TEXT("Move.ThunderShock"), TEXT("Condition.Paralysis"), EPokemonType::Electric, EBattleMoveCategory::Special, 40, 30, 100, 10, false},
	{TEXT("Move.Thunderbolt"), TEXT("Condition.Paralysis"), EPokemonType::Electric, EBattleMoveCategory::Special, 90, 15, 100, 10, false},
	{TEXT("Move.Sludge"), TEXT("Condition.Poison"), EPokemonType::Poison, EBattleMoveCategory::Special, 65, 20, 100, 30, false},
	{TEXT("Move.FireBlast"), TEXT("Condition.Burn"), EPokemonType::Fire, EBattleMoveCategory::Special, 110, 5, 85, 10, false},
	{TEXT("Move.PoisonJab"), TEXT("Condition.Poison"), EPokemonType::Poison, EBattleMoveCategory::Physical, 80, 20, 100, 30, true},
	{TEXT("Move.GunkShot"), TEXT("Condition.Poison"), EPokemonType::Poison, EBattleMoveCategory::Physical, 120, 5, 80, 30, false},
};

FSetupSpec MakeSpec(const FCase& Case, int32 Index)
{
	FSetupSpec Spec;
	Spec.BattleValue = 15300 + Index;
	Spec.EncounterKind = EBattleEncounterKind::Trainer;
	Spec.Format = EBattleFormat::Single;
	Spec.Trainers = {
		{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
		{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
	FBattlerSpec Actor;
	Actor.TrainerValue = 1;
	Actor.BattlerValue = 11;
	Actor.SpeciesId = FName(TEXT("Species.Charizard"));
	Actor.AbilityId = FName(TEXT("Ability.Blaze"));
	Actor.MoveIds = {FName(Case.Move)};
	Spec.Battlers.Add(Actor);
	FBattlerSpec Target;
	Target.TrainerValue = 2;
	Target.BattlerValue = 21;
	Target.SpeciesId = FName(TEXT("Species.Blastoise"));
	Target.AbilityId = FName(TEXT("Ability.Torrent"));
	Target.MoveIds = {FName(TEXT("Move.SwordsDance"))};
	Spec.Battlers.Add(Target);
	Spec.Active = {
		{EBattleSide::Player, EBattlePosition::Left, 1, 11},
		{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
	return Spec;
}

bool RunTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& Error,
	const FName PlayerMove, const FName OpponentMove, bool bResolveEndTurn = false)
{
	const FChoiceProvider Provider = [PlayerMove, OpponentMove](
		const FBattleDecisionRequest& Request, FChoice& Out, FString&)
	{
		const bool bPlayer = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1);
		Out.Kind = EChoiceKind::Fight;
		Out.DefinitionId = bPlayer ? PlayerMove : OpponentMove;
		Out.ActiveTarget = MakeActiveSlotId(
			bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
		return true;
	};
	return LockTurn(Engine, Provider, Evidence, Error)
		&& ExecuteLockedQueue(Engine, Evidence, Error)
		&& (!bResolveEndTurn || Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn
			|| ResolveEndTurn(Engine, Evidence, Error));
}

bool RunOne(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FSetupSpec& Spec, FName PlayerMove, FName OpponentMove,
	uint64 Seed, FRunEvidence& Evidence, const FString& Label)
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

const FBattleEvent* FindUsed(const FBattleReplayRecord& Replay, FName MoveId)
{
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetType() == EBattleEventType::MoveUsed
				&& Event.GetSource().DefinitionId.GetName() == MoveId) return &Event;
	return nullptr;
}

int32 CountActionEvents(const FBattleReplayRecord& Replay, FActionId ActionId, EBattleEventType Type)
{
	int32 Count = 0;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			Count += Event.GetActionId() == ActionId && Event.GetType() == Type ? 1 : 0;
	return Count;
}

uint64 FirstActionOrdinal(const FBattleReplayRecord& Replay, FActionId ActionId, EBattleEventType Type)
{
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetActionId() == ActionId && Event.GetType() == Type)
				return Event.GetEventOrdinal();
	return 0;
}

bool CheckDamageAndPP(FAutomationTestBase& Test, const FCase& Case,
	const FRunEvidence& Evidence, bool bExpectDamage)
{
	const FString Label(Case.Move);
	const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Case.Move));
	if (!Test.TestNotNull(Label + TEXT(" publishes MoveUsed"), Used)) return false;
	const FActionId ActionId = Used->GetActionId();
	const FBattlePartyEntrySetup* Actor =
		Evidence.Replay.GetFinalSnapshot().FindBattler(MakeNumericId<FBattlerId>(11));
	const FBattleObservedBattler* Target =
		Evidence.Replay.GetFinalSnapshot().FindObservedBattler(MakeNumericId<FBattlerId>(21));
	bool bValid = Test.TestTrue(Label + TEXT(" consumes one PP"),
		Actor != nullptr && Actor->Moves.Num() == 1 && Actor->Moves[0].CurrentPP == Case.PP - 1);
	bValid &= Test.TestEqual(Label + TEXT(" damage event matches reachability"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Damage) > 0, bExpectDamage);
	bValid &= Test.TestEqual(Label + TEXT(" action completes exactly once"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::ActionCompleted), 1);
	if (bExpectDamage)
	{
		bValid &= Test.TestTrue(Label + TEXT(" reduces public target HP"),
			Target != nullptr && Target->CurrentHP < Target->MaxHP);
	}
	return bValid;
}

bool RunDenial(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, FSetupSpec Spec, FName OpponentMove,
	EBattleEventType DenialType, uint64 Seed)
{
	FRunEvidence Evidence;
	if (!RunOne(Test, Fixture, Spec, FName(Case.Move), OpponentMove, Seed,
		Evidence, FString(Case.Move) + TEXT(" denied"))) return false;
	const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Case.Move));
	if (!Test.TestNotNull(TEXT("Denied action publishes MoveUsed"), Used)) return false;
	const FActionId ActionId = Used->GetActionId();
	bool bValid = Test.TestTrue(TEXT("Denial event belongs to the new move"),
		CountActionEvents(Evidence.Replay, ActionId, DenialType) > 0);
	bValid &= Test.TestEqual(TEXT("Denial prevents damage"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Damage), 0);
	bValid &= Test.TestEqual(TEXT("Denial prevents status"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::StatusChanged), 0);
	bValid &= CheckDamageAndPP(Test, Case, Evidence, false);
	return bValid && ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, Case.Move);
}

bool RunSubstituteAndOccupiedStatus(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
	const FCase& Case, bool bSubstitute)
{
	FSetupSpec Spec = MakeSpec(Case, bSubstitute ? 120 : 121);
	Spec.Battlers[0].MoveIds = {FName(bSubstitute ? TEXT("Move.SwordsDance") : TEXT("Move.ThunderWave")), FName(Case.Move)};
	Spec.Battlers[1].MoveIds = bSubstitute
		? TArray<FName>{FName(TEXT("Move.Substitute")), FName(TEXT("Move.SwordsDance"))}
		: TArray<FName>{FName(TEXT("Move.SwordsDance"))};
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	const FDriveFunction Drive = [&Case, bSubstitute](FBattleEngine& Engine,
		FRunEvidence& Evidence, FString& DriveError)
	{
		if (!RunTurn(Engine, Evidence, DriveError,
			FName(bSubstitute ? TEXT("Move.SwordsDance") : TEXT("Move.ThunderWave")),
			FName(bSubstitute ? TEXT("Move.Substitute") : TEXT("Move.SwordsDance")), true)) return false;
		const FBattleSnapshot Before = Engine.GetSnapshot();
		const FBattleObservedBattler* Target = Before.FindObservedBattler(MakeNumericId<FBattlerId>(21));
		if (Target == nullptr || (!bSubstitute && Target->MajorStatusId
			!= MakeDefinitionId<FConditionId>(TEXT("Condition.Paralysis"))))
		{
			DriveError = TEXT("Setup did not establish the occupied major-status slot.");
			return false;
		}
		const int32 BeforeHP = Target->CurrentHP;
		if (!RunTurn(Engine, Evidence, DriveError, FName(Case.Move),
			FName(TEXT("Move.SwordsDance")))) return false;
		if (bSubstitute)
		{
			const FBattleSnapshot After = Engine.GetSnapshot();
			const FBattleObservedBattler* AfterTarget = After.FindObservedBattler(MakeNumericId<FBattlerId>(21));
			if (AfterTarget == nullptr || AfterTarget->CurrentHP != BeforeHP)
			{
				DriveError = TEXT("Attack behind Substitute changed the underlying target HP.");
				return false;
			}
		}
		return true;
	};
	FRunEvidence Evidence;
	const FString Label = FString(Case.Move) + (bSubstitute ? TEXT(" Substitute") : TEXT(" occupied status"));
	if (!RunDeterministicTwins(Test, Label, Fixture.Catalog, Setup, Drive, &Evidence, 5)) return false;
	const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Case.Move));
	if (!Test.TestNotNull(Label + TEXT(" publishes MoveUsed"), Used)) return false;
	const FActionId ActionId = Used->GetActionId();
	const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(MakeNumericId<FBattlerId>(11));
	const FBattleObservedBattler* Target = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(MakeNumericId<FBattlerId>(21));
	bool bValid = Test.TestTrue(Label + TEXT(" commits PP"), Actor != nullptr
		&& Actor->Moves.Num() == 2 && Actor->Moves[1].CurrentPP == Case.PP - 1);
	bValid &= Test.TestEqual(Label + TEXT(" does not inflict another status"),
		CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::StatusChanged), 0);
	if (bSubstitute)
	{
		bValid &= Test.TestTrue(Label + TEXT(" leaves underlying target without status"),
			Target != nullptr && !Target->MajorStatusId.IsValid());
	}
	else
	{
		bValid &= Test.TestTrue(Label + TEXT(" commits damage despite occupied status"),
			CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Damage) > 0
			&& Target != nullptr && Target->CurrentHP < Target->MaxHP
			&& Target->MajorStatusId == MakeDefinitionId<FConditionId>(TEXT("Condition.Paralysis")));
	}
	return bValid && ValidateGlobalInvariants(Test, Fixture.Catalog, Evidence, Label);
}

bool RunStatusImmunityAndFaint(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FSetupSpec Immune = MakeSpec(Cases[8], 122);
	Immune.Battlers[1].SpeciesId = FName(TEXT("Species.Muk"));
	Immune.Battlers[1].AbilityId = FName(TEXT("Ability.Stench"));
	FRunEvidence ImmuneEvidence;
	if (!RunOne(Test, Fixture, Immune, FName(Cases[8].Move), FName(TEXT("Move.SwordsDance")),
		5, ImmuneEvidence, TEXT("Poison Jab versus Poison immunity"))) return false;
	const FBattleEvent* ImmuneUsed = FindUsed(ImmuneEvidence.Replay, FName(Cases[8].Move));
	if (!Test.TestNotNull(TEXT("Poison Jab publishes MoveUsed"), ImmuneUsed)) return false;
	const FActionId ImmuneAction = ImmuneUsed->GetActionId();
	bool bValid = Test.TestTrue(TEXT("Poison-type target still takes Poison Jab damage"),
		CountActionEvents(ImmuneEvidence.Replay, ImmuneAction, EBattleEventType::Damage) > 0);
	bValid &= Test.TestEqual(TEXT("Poison-type target rejects poison status"),
		CountActionEvents(ImmuneEvidence.Replay, ImmuneAction, EBattleEventType::StatusChanged), 0);
	bValid &= CheckDamageAndPP(Test, Cases[8], ImmuneEvidence, true);
	bValid &= ValidateGlobalInvariants(Test, Fixture.Catalog, ImmuneEvidence, TEXT("Poison status immunity"));

	FSetupSpec Faint = MakeSpec(Cases[0], 123);
	Faint.Battlers[1].CurrentHP = 1;
	FRunEvidence FaintEvidence;
	if (!RunOne(Test, Fixture, Faint, FName(Cases[0].Move), FName(TEXT("Move.SwordsDance")),
		5, FaintEvidence, TEXT("Fire Punch faints target"))) return false;
	const FBattleEvent* FaintUsed = FindUsed(FaintEvidence.Replay, FName(Cases[0].Move));
	if (!Test.TestNotNull(TEXT("Fire Punch publishes MoveUsed"), FaintUsed)) return false;
	const FActionId FaintAction = FaintUsed->GetActionId();
	bValid &= Test.TestTrue(TEXT("Fire Punch damage faints target"),
		CountActionEvents(FaintEvidence.Replay, FaintAction, EBattleEventType::Damage) > 0
		&& CountActionEvents(FaintEvidence.Replay, FaintAction, EBattleEventType::Fainted) > 0);
	bValid &= Test.TestEqual(TEXT("Fainted target cannot gain burn"),
		CountActionEvents(FaintEvidence.Replay, FaintAction, EBattleEventType::StatusChanged), 0);
	bValid &= CheckDamageAndPP(Test, Cases[0], FaintEvidence, true);
	bValid &= ValidateGlobalInvariants(Test, Fixture.Catalog, FaintEvidence, TEXT("Target faint"));
	return bValid;
}

bool RunRejectedSelection(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
{
	FBattleSetup Setup;
	FString Error;
	if (!TryBuildSetup(Fixture.Catalog, MakeSpec(Cases[0], 124), Setup, Error))
	{
		Test.AddError(Error);
		return false;
	}
	TUniquePtr<FBattleEngine> Engine;
	FBattleRejection Rejection;
	if (!FBattleEngine::TryCreate(Setup, Fixture.Catalog,
		MakeUnique<FSeededBattleRandom>(5), Engine, Rejection)
		|| !Engine->TryBeginActionDecisionSequence(Rejection))
	{
		Test.AddError(TEXT("Could not start the rejected-selection scenario."));
		return false;
	}
	const TArray<FBattleDecisionRequest> Requests = Engine->GetPendingDecisionRequests();
	if (!Test.TestTrue(TEXT("Player has a decision request"), Requests.Num() == 1
		&& Requests[0].GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1))) return false;
	FBattleDecision Illegal;
	if (!Test.TestTrue(TEXT("Can construct a typed choice for an unowned catalog move"),
		FBattleDecision::TryCreateFight(Requests[0].GetStateVersion(),
			Requests[0].GetDecisionOwnerTrainerId(), Requests[0].GetActingBattlerId(),
			MakeDefinitionId<FMoveId>(TEXT("Move.GunkShot")),
			MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left), Illegal))) return false;
	const FString Before = SnapshotSignature(Engine->GetSnapshot());
	const FBattleResolution Result = Engine->SubmitDecision(Illegal);
	return Test.TestTrue(TEXT("Directly armed unowned move is rejected without mutation"),
		!Result.WasAccepted() && SnapshotSignature(Engine->GetSnapshot()) == Before
		&& Engine->GetPendingDecisionRequests().Num() == 1);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDexPart2MajorStatusSecondaryTest,
	"PokemonSolarus.Battle.DexPart2.MajorStatusSecondary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDexPart2MajorStatusSecondaryTest::RunTest(const FString&)
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using namespace BattleDexPart2MajorStatusSecondaryPrivate;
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
		const FString Label(Case.Move);
		const FBattleMoveDefinition* Move =
			Fixture.Catalog.FindMove(MakeDefinitionId<FMoveId>(Case.Move));
		if (!TestNotNull(Label + TEXT(" is catalog-backed"), Move)) return false;
		if (!TestEqual(Label + TEXT(" has Damage then ApplyCondition"), Move->Effects.Num(), 2))
			return false;
		const FBattleMoveEffectDescriptor& Damage = Move->Effects[0];
		const FBattleMoveEffectDescriptor& Status = Move->Effects[1];
		bValid &= TestTrue(Label + TEXT(" has exact USUM definition"),
			Move->Type == Case.Type && Move->Category == Case.Category
			&& Move->Power == Case.Power && Move->BasePP == Case.PP
			&& Move->Accuracy == Case.Accuracy && !Move->bAlwaysHits
			&& Move->bUsesPP && Move->bAllowsPPBoosts && Move->Priority == 0
			&& Move->TargetClass == EBattleTargetClass::SelectedOpponent
			&& EnumHasAllFlags(Move->Flags, EBattleMoveFlags::BlockedByProtect)
			&& EnumHasAllFlags(Move->Flags, EBattleMoveFlags::MakesContact) == Case.bContact
			&& Damage.Order == 0 && Damage.Kind == EBattleMoveEffectKind::Damage
			&& Damage.Target == EBattleEffectTarget::ResolvedTarget
			&& Damage.ChanceNumerator == 1 && Damage.ChanceDenominator == 1
			&& Status.Order == 1 && Status.Kind == EBattleMoveEffectKind::ApplyCondition
			&& Status.Target == EBattleEffectTarget::ResolvedTarget
			&& Status.ConditionId == MakeDefinitionId<FConditionId>(Case.Condition)
			&& Status.ChanceNumerator == Case.Chance && Status.ChanceDenominator == 100);
		const FSetupSpec Spec = MakeSpec(Case, Index);
		bool bFoundStatus = false;
		bool bFoundNoStatus = false;
		for (uint64 Seed = 1; Seed <= 128 && (!bFoundStatus || !bFoundNoStatus); ++Seed)
		{
			FRunEvidence Evidence;
			if (!RunOne(*this, Fixture, Spec, FName(Case.Move),
				FName(TEXT("Move.SwordsDance")), Seed, Evidence, Label)) return false;
			const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Case.Move));
			if (!TestNotNull(Label + TEXT(" has a public move event"), Used)) return false;
			const FActionId ActionId = Used->GetActionId();
			const int32 DamageCount = CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Damage);
			const int32 MissCount = CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::Missed);
			if (MissCount > 0)
			{
				bValid &= TestEqual(Label + TEXT(" miss cannot apply status"),
					CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::StatusChanged), 0);
				continue;
			}
			if (!TestTrue(Label + TEXT(" reaches damage"), DamageCount > 0)) return false;
			bValid &= CheckDamageAndPP(*this, Case, Evidence, true);
			const FBattleObservedBattler* Target =
				Evidence.Replay.GetFinalSnapshot().FindObservedBattler(MakeNumericId<FBattlerId>(21));
			const bool bApplied = CountActionEvents(Evidence.Replay, ActionId, EBattleEventType::StatusChanged) > 0;
			if (bApplied)
			{
				bFoundStatus = true;
				const FBattleEvent* Applied = nullptr;
				for (const FBattleResolution& Resolution : Evidence.Replay.GetResolutions())
					for (const FBattleEvent& Event : Resolution.GetEvents())
						if (Event.GetActionId() == ActionId && Event.GetType() == EBattleEventType::StatusChanged)
							Applied = &Event;
				bValid &= TestTrue(Label + TEXT(" publishes readable public status facts"),
					Applied != nullptr && Applied->GetVisibility().Level == EBattleVisibilityLevel::Public
					&& Applied->GetAffectedConditionId().IsSet()
					&& Applied->GetAffectedConditionId().GetValue()
						== MakeDefinitionId<FConditionId>(Case.Condition));
				bValid &= TestTrue(Label + TEXT(" applies the expected major status"),
					Target != nullptr && Target->MajorStatusId
						== MakeDefinitionId<FConditionId>(Case.Condition));
				bValid &= TestTrue(Label + TEXT(" damage precedes status, which precedes completion"),
					FirstActionOrdinal(Evidence.Replay, ActionId, EBattleEventType::Damage)
						< FirstActionOrdinal(Evidence.Replay, ActionId, EBattleEventType::StatusChanged)
					&& FirstActionOrdinal(Evidence.Replay, ActionId, EBattleEventType::StatusChanged)
						< FirstActionOrdinal(Evidence.Replay, ActionId, EBattleEventType::ActionCompleted));
			}
			else
			{
				bFoundNoStatus = true;
				bValid &= TestTrue(Label + TEXT(" failed chance leaves status absent"),
					Target != nullptr && !Target->MajorStatusId.IsValid());
			}
			bValid &= ValidateGlobalInvariants(*this, Fixture.Catalog, Evidence, Label);
		}
		bValid &= TestTrue(Label + TEXT(" has deterministic proc and no-proc seeds"),
			bFoundStatus && bFoundNoStatus);
	}
	FSetupSpec ProtectedSpec = MakeSpec(Cases[0], 100);
	ProtectedSpec.Battlers[1].MoveIds = {FName(TEXT("Move.Protect"))};
	bValid &= RunDenial(*this, Fixture, Cases[0], ProtectedSpec,
		FName(TEXT("Move.Protect")), EBattleEventType::Protected, 5);
	FSetupSpec ImmuneSpec = MakeSpec(Cases[5], 101);
	ImmuneSpec.Battlers[1].SpeciesId = FName(TEXT("Species.Dugtrio"));
	ImmuneSpec.Battlers[1].AbilityId = FName(TEXT("Ability.SandVeil"));
	bValid &= RunDenial(*this, Fixture, Cases[5], ImmuneSpec,
		FName(TEXT("Move.SwordsDance")), EBattleEventType::Immunity, 5);
	bValid &= RunSubstituteAndOccupiedStatus(*this, Fixture, Cases[3], true);
	bValid &= RunSubstituteAndOccupiedStatus(*this, Fixture, Cases[8], false);
	bValid &= RunStatusImmunityAndFaint(*this, Fixture);
	bValid &= RunRejectedSelection(*this, Fixture);
	for (const int32 Index : {7, 9})
	{
		bool bFoundMiss = false;
		for (uint64 Seed = 1; Seed <= 64 && !bFoundMiss; ++Seed)
		{
			FRunEvidence Evidence;
			if (!RunOne(*this, Fixture, MakeSpec(Cases[Index], 110 + Index),
				FName(Cases[Index].Move), FName(TEXT("Move.SwordsDance")), Seed,
				Evidence, FString(Cases[Index].Move) + TEXT(" miss"))) return false;
			const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(Cases[Index].Move));
			if (!TestNotNull(TEXT("Accuracy case has MoveUsed"), Used)) return false;
			bFoundMiss = CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::Missed) > 0;
			if (bFoundMiss)
			{
				bValid &= CheckDamageAndPP(*this, Cases[Index], Evidence, false);
				bValid &= TestEqual(TEXT("A miss does not apply major status"),
					CountActionEvents(Evidence.Replay, Used->GetActionId(),
						EBattleEventType::StatusChanged), 0);
			}
		}
		bValid &= TestTrue(TEXT("A deterministic Fire Blast or Gunk Shot miss exists"), bFoundMiss);
	}
	return bValid;
}

#endif // WITH_DEV_AUTOMATION_TESTS
