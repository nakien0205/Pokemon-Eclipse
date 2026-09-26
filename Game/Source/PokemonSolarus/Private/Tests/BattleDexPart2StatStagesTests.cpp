#include "BattleCanonicalIntegrationTestSupport.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

namespace BattleDexPart2StatStagesPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	struct FCase
	{
		const TCHAR* Move;
		EPokemonType Type;
		int32 PP;
		int32 Accuracy;
		EBattleTargetClass TargetClass;
		EBattleEffectTarget EffectTarget;
		EBattleStat Stat;
		int32 Delta;
		bool bBypassesSubstitute;
	};

	const FCase Cases[] = {
		{TEXT("Move.AcidArmor"), EPokemonType::Poison, 20, 0, EBattleTargetClass::Self, EBattleEffectTarget::User, EBattleStat::Defense, 2, false},
		{TEXT("Move.Agility"), EPokemonType::Psychic, 30, 0, EBattleTargetClass::Self, EBattleEffectTarget::User, EBattleStat::Speed, 2, false},
		{TEXT("Move.Amnesia"), EPokemonType::Psychic, 20, 0, EBattleTargetClass::Self, EBattleEffectTarget::User, EBattleStat::SpecialDefense, 2, false},
		{TEXT("Move.Harden"), EPokemonType::Normal, 30, 0, EBattleTargetClass::Self, EBattleEffectTarget::User, EBattleStat::Defense, 1, false},
		{TEXT("Move.IronDefense"), EPokemonType::Steel, 15, 0, EBattleTargetClass::Self, EBattleEffectTarget::User, EBattleStat::Defense, 2, false},
		{TEXT("Move.ScaryFace"), EPokemonType::Normal, 10, 100, EBattleTargetClass::SelectedOpponent, EBattleEffectTarget::ResolvedTarget, EBattleStat::Speed, -2, false},
		{TEXT("Move.Screech"), EPokemonType::Normal, 40, 85, EBattleTargetClass::SelectedOpponent, EBattleEffectTarget::ResolvedTarget, EBattleStat::Defense, -2, true},
		{TEXT("Move.Sharpen"), EPokemonType::Normal, 30, 0, EBattleTargetClass::Self, EBattleEffectTarget::User, EBattleStat::Attack, 1, false},
		{TEXT("Move.TailWhip"), EPokemonType::Normal, 30, 100, EBattleTargetClass::FixedOpponentSpreadSet, EBattleEffectTarget::AllResolvedTargets, EBattleStat::Defense, -1, false},
		{TEXT("Move.Withdraw"), EPokemonType::Water, 40, 0, EBattleTargetClass::Self, EBattleEffectTarget::User, EBattleStat::Defense, 1, false},
	};

	FSetupSpec MakeSpec(const FCase& Case, const int32 Index)
	{
		FSetupSpec Spec;
		Spec.BattleValue = 15150 + Index;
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
		FBattlerSpec Opponent;
		Opponent.TrainerValue = 2;
		Opponent.BattlerValue = 21;
		Opponent.SpeciesId = FName(TEXT("Species.Clefable"));
		Opponent.AbilityId = FName(TEXT("Ability.MagicGuard"));
		Opponent.MoveIds = {FName(TEXT("Move.SwordsDance"))};
		Spec.Battlers.Add(Opponent);
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, 1, 11},
			{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
		return Spec;
	}

	bool RunTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& Error,
		const FName PlayerMove, const FName OpponentMove, const bool bEndTurn)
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
			&& (!bEndTurn || Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn
				|| ResolveEndTurn(Engine, Evidence, Error));
	}

	bool TestProtectionAndSubstitute(FAutomationTestBase& Test,
		const FCatalogFixture& Fixture, const FCase& Case)
	{
		FSetupSpec ProtectSpec = MakeSpec(Case, 100);
		ProtectSpec.Battlers[1].MoveIds = {FName(TEXT("Move.Protect"))};
		FBattleSetup ProtectSetup;
		FString Error;
		if (!TryBuildSetup(Fixture.Catalog, ProtectSpec, ProtectSetup, Error))
		{
			Test.AddError(Error);
			return false;
		}
		const FDriveFunction ProtectDrive = [&Case](
			FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
		{
			return RunTurn(Engine, Evidence, DriveError, FName(Case.Move),
				FName(TEXT("Move.Protect")), false);
		};
		FRunEvidence Protected;
		if (!RunDeterministicTwins(Test, FString(Case.Move) + TEXT(" Protect"),
			Fixture.Catalog, ProtectSetup, ProtectDrive, &Protected, 5))
		{
			return false;
		}
		const FBattleObservedBattler* ProtectedTarget =
			Protected.Replay.GetFinalSnapshot().FindObservedBattler(MakeNumericId<FBattlerId>(21));
		int32 ProtectedStage = 0;
		bool bValid = Test.TestTrue(FString(Case.Move) + TEXT(" respects Protect"),
			HasEvent(Protected.Replay, EBattleEventType::Protected)
			&& ProtectedTarget != nullptr
			&& ProtectedTarget->StatStages.TryGetStage(Case.Stat, ProtectedStage)
			&& ProtectedStage == 0);

		FSetupSpec SubstituteSpec = MakeSpec(Case, 101);
		SubstituteSpec.Battlers[0].MoveIds = {
			FName(TEXT("Move.SwordsDance")), FName(Case.Move)};
		SubstituteSpec.Battlers[1].MoveIds = {
			FName(TEXT("Move.Substitute")), FName(TEXT("Move.SwordsDance"))};
		FBattleSetup SubstituteSetup;
		if (!TryBuildSetup(Fixture.Catalog, SubstituteSpec, SubstituteSetup, Error))
		{
			Test.AddError(Error);
			return false;
		}
		const FDriveFunction SubstituteDrive = [&Case](
			FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
		{
			return RunTurn(Engine, Evidence, DriveError,
					FName(TEXT("Move.SwordsDance")), FName(TEXT("Move.Substitute")), true)
				&& RunTurn(Engine, Evidence, DriveError,
					FName(Case.Move), FName(TEXT("Move.SwordsDance")), false);
		};
		FRunEvidence Substituted;
		if (!RunDeterministicTwins(Test, FString(Case.Move) + TEXT(" Substitute"),
			Fixture.Catalog, SubstituteSetup, SubstituteDrive, &Substituted, 5))
		{
			return false;
		}
		const FBattleObservedBattler* Target =
			Substituted.Replay.GetFinalSnapshot().FindObservedBattler(MakeNumericId<FBattlerId>(21));
		int32 Stage = 0;
		bValid &= Test.TestTrue(FString(Case.Move) + TEXT(" follows its Substitute rule"),
			Target != nullptr && Target->StatStages.TryGetStage(Case.Stat, Stage)
			&& Stage == (Case.bBypassesSubstitute ? Case.Delta : 0));
		return bValid;
	}

	bool TestCap(FAutomationTestBase& Test, const FCatalogFixture& Fixture,
		const FCase& Case)
	{
		FSetupSpec Spec = MakeSpec(Case, 102);
		FBattleSetup Setup;
		FString Error;
		if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, Error))
		{
			Test.AddError(Error);
			return false;
		}
		const FName MoveName(Case.Move);
		const FDriveFunction Drive = [MoveName](FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
		{
			for (int32 Turn = 0; Turn < 7; ++Turn)
			{
				if (!RunTurn(Engine, Evidence, DriveError,
					MoveName, FName(TEXT("Move.SwordsDance")), Turn < 6))
				{
					return false;
				}
			}
			return true;
		};
		FRunEvidence Evidence;
		if (!RunDeterministicTwins(Test, FString(Case.Move) + TEXT(" stage cap"), Fixture.Catalog,
			Setup, Drive, &Evidence, 5))
		{
			return false;
		}
		const uint64 SubjectId = Case.TargetClass == EBattleTargetClass::Self ? 11 : 21;
		const FBattleObservedBattler* Subject =
			Evidence.Replay.GetFinalSnapshot().FindObservedBattler(MakeNumericId<FBattlerId>(SubjectId));
		int32 Stage = 0;
		return Test.TestTrue(FString(Case.Move) + TEXT(" caps at the correct stage with an effect-capped event"),
			Subject != nullptr && Subject->StatStages.TryGetStage(Case.Stat, Stage)
			&& Stage == (Case.Delta > 0 ? 6 : -6)
			&& HasEvent(Evidence.Replay, EBattleEventType::EffectCapped));
	}

	bool TestScreechMiss(FAutomationTestBase& Test, const FCatalogFixture& Fixture)
	{
		const FCase& Case = Cases[6];
		FBattleSetup Setup;
		FString Error;
		if (!TryBuildSetup(Fixture.Catalog, MakeSpec(Case, 103), Setup, Error))
		{
			Test.AddError(Error);
			return false;
		}
		const FDriveFunction Drive = [](FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
		{
			return RunTurn(Engine, Evidence, DriveError,
				FName(TEXT("Move.Screech")), FName(TEXT("Move.SwordsDance")), false);
		};
		for (uint64 Seed = 1; Seed <= 64; ++Seed)
		{
			FRunEvidence Evidence;
			if (!RunDeterministicTwins(Test, TEXT("Screech miss seed"),
				Fixture.Catalog, Setup, Drive, &Evidence, Seed))
			{
				return false;
			}
			if (!HasEvent(Evidence.Replay, EBattleEventType::Missed))
			{
				continue;
			}
			const FBattleObservedBattler* Target =
				Evidence.Replay.GetFinalSnapshot().FindObservedBattler(MakeNumericId<FBattlerId>(21));
			const FBattlePartyEntrySetup* Actor =
				Evidence.Replay.GetFinalSnapshot().FindBattler(MakeNumericId<FBattlerId>(11));
			int32 Stage = 0;
			return Test.TestTrue(TEXT("Screech miss consumes PP without changing Defense"),
				Target != nullptr && Target->StatStages.TryGetStage(EBattleStat::Defense, Stage)
				&& Stage == 0 && Actor != nullptr && Actor->Moves.Num() == 1
				&& Actor->Moves[0].CurrentPP == Case.PP - 1);
		}
		return Test.TestTrue(TEXT("A deterministic Screech miss seed was found"), false);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDexPart2StatStagesTest,
	"PokemonSolarus.Battle.DexPart2.StatStages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDexPart2StatStagesTest::RunTest(const FString&)
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using namespace BattleDexPart2StatStagesPrivate;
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
		const FBattleMoveDefinition* Move = Fixture.Catalog.FindMove(MakeDefinitionId<FMoveId>(Case.Move));
		if (!TestNotNull(Label + TEXT(" is catalog-backed"), Move)) return false;
		bValid &= TestTrue(Label + TEXT(" has exact USUM move and single stage descriptor"),
			Move->Type == Case.Type && Move->Category == EBattleMoveCategory::Status
			&& Move->Power == 0 && Move->BasePP == Case.PP && Move->Accuracy == Case.Accuracy
			&& Move->bAlwaysHits == (Case.TargetClass == EBattleTargetClass::Self)
			&& Move->TargetClass == Case.TargetClass && Move->Effects.Num() == 1
			&& Move->Effects[0].Kind == EBattleMoveEffectKind::ModifyStatStage
			&& Move->Effects[0].Target == Case.EffectTarget
			&& Move->Effects[0].Stat == Case.Stat
			&& Move->Effects[0].MagnitudeNumerator == Case.Delta
			&& Move->Effects[0].MagnitudeDenominator == 1
			&& EnumHasAnyFlags(Move->Flags, EBattleMoveFlags::BypassesSubstitute)
				== Case.bBypassesSubstitute);
		FBattleSetup Setup;
		if (!TryBuildSetup(Fixture.Catalog, MakeSpec(Case, Index), Setup, Error))
		{
			AddError(Error);
			return false;
		}
		const FName MoveName(Case.Move);
		const FChoiceProvider Provider = [MoveName](const FBattleDecisionRequest& Request, FChoice& Out, FString&)
		{
			Out.Kind = EChoiceKind::Fight;
			Out.DefinitionId = Request.GetActingBattlerId() == MakeNumericId<FBattlerId>(11)
				? MoveName : FName(TEXT("Move.SwordsDance"));
			Out.ActiveTarget = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
			return true;
		};
		const FDriveFunction Drive = [Provider](FBattleEngine& Engine, FRunEvidence& Evidence, FString& DriveError)
		{
			return LockTurn(Engine, Provider, Evidence, DriveError)
				&& ExecuteLockedQueue(Engine, Evidence, DriveError);
		};
		FRunEvidence Evidence;
		if (!RunDeterministicTwins(*this, Label, Fixture.Catalog, Setup, Drive, &Evidence, 5))
		{
			return false;
		}
		const uint64 SubjectId = Case.TargetClass == EBattleTargetClass::Self ? 11 : 21;
		const FBattleObservedBattler* Subject = Evidence.Replay.GetFinalSnapshot().FindObservedBattler(
			MakeNumericId<FBattlerId>(SubjectId));
		int32 Stage = 0;
		bValid &= TestTrue(Label + TEXT(" mutates the specified battler's stage"),
			Subject != nullptr && Subject->StatStages.TryGetStage(Case.Stat, Stage)
			&& Stage == Case.Delta);
		bValid &= TestTrue(Label + TEXT(" publishes a stat-stage event"),
			HasEvent(Evidence.Replay, EBattleEventType::StatStageChanged));
		const FBattlePartyEntrySetup* Actor = Evidence.Replay.GetFinalSnapshot().FindBattler(
			MakeNumericId<FBattlerId>(11));
		bValid &= TestTrue(Label + TEXT(" consumes one PP"),
			Actor != nullptr && Actor->Moves.Num() == 1 && Actor->Moves[0].CurrentPP == Case.PP - 1);
		bValid &= ValidateGlobalInvariants(*this, Fixture.Catalog, Evidence, Label);
	}
	bValid &= TestProtectionAndSubstitute(*this, Fixture, Cases[5]);
	bValid &= TestProtectionAndSubstitute(*this, Fixture, Cases[6]);
	bValid &= TestCap(*this, Fixture, Cases[7]);
	bValid &= TestCap(*this, Fixture, Cases[8]);
	bValid &= TestScreechMiss(*this, Fixture);
	return bValid;
}

#endif
