#if WITH_DEV_AUTOMATION_TESTS

#include "BattleCanonicalIntegrationTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleDexPart2OrdinaryDamagePrivate
{
using namespace BattleCanonicalIntegrationTestSupport;
const TCHAR* MoveIds[] = {
	TEXT("Move.DragonPulse"),
	TEXT("Move.DrillPeck"),
	TEXT("Move.EggBomb"),
	TEXT("Move.HighHorsepower"),
	TEXT("Move.HornAttack"),
	TEXT("Move.HydroPump"),
	TEXT("Move.MegaKick"),
	TEXT("Move.MegaPunch"),
	TEXT("Move.Megahorn"),
	TEXT("Move.Peck"),
	TEXT("Move.Pound"),
	TEXT("Move.PowerGem"),
	TEXT("Move.PowerWhip"),
	TEXT("Move.RockThrow"),
	TEXT("Move.SeedBomb"),
	TEXT("Move.Slam"),
	TEXT("Move.Strength"),
	TEXT("Move.ViceGrip"),
	TEXT("Move.WingAttack"),
	TEXT("Move.XScissor")
};
const bool MakesContact[] = {
	false, true, false, true, true, false, true, true, true, true,
	true, false, true, false, false, true, true, true, true, true
};

int32 CountActionEvents(const FBattleReplayRecord& Replay, FActionId ActionId, EBattleEventType Type)
{
	int32 Count = 0;
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			Count += Event.GetActionId() == ActionId && Event.GetType() == Type ? 1 : 0;
	return Count;
}

const FBattleEvent* FindUsed(const FBattleReplayRecord& Replay, FName MoveId)
{
	for (const FBattleResolution& Resolution : Replay.GetResolutions())
		for (const FBattleEvent& Event : Resolution.GetEvents())
			if (Event.GetType() == EBattleEventType::MoveUsed
				&& Event.GetSource().DefinitionId.GetName() == MoveId) return &Event;
	return nullptr;
}

FSetupSpec MakeSetup(FName MoveId, int32 Index)
{
	FSetupSpec Spec;
	Spec.BattleValue = 12000 + Index;
	Spec.EncounterKind = EBattleEncounterKind::Trainer;
	Spec.Format = EBattleFormat::Single;
	Spec.Trainers = {
		{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
		{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
	FBattlerSpec User;
	User.TrainerValue = 1;
	User.BattlerValue = 11;
	User.SpeciesId = FName(TEXT("Species.Charizard"));
	User.AbilityId = FName(TEXT("Ability.Blaze"));
	User.MoveIds = {MoveId};
	Spec.Battlers.Add(User);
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDexPart2OrdinaryDamageTest,
	"PokemonSolarus.Battle.DexPart2.OrdinaryDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDexPart2OrdinaryDamageTest::RunTest(const FString& Parameters)
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using namespace BattleDexPart2OrdinaryDamagePrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}
	int32 ObservedMisses = 0;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(MoveIds); ++Index)
	{
		const FName MoveName(MoveIds[Index]);
		const FBattleMoveDefinition* Move =
			Fixture.Catalog.FindMove(MakeDefinitionId<FMoveId>(MoveIds[Index]));
		if (!TestNotNull(FString(MoveIds[Index]) + TEXT(" is executable"), Move)) return false;
		if (!TestEqual(FString(MoveIds[Index]) + TEXT(" has one effect"), Move->Effects.Num(), 1)
			|| !TestTrue(FString(MoveIds[Index]) + TEXT(" has resolved-target damage"),
				Move->Effects[0].Kind == EBattleMoveEffectKind::Damage
				&& Move->Effects[0].Target == EBattleEffectTarget::ResolvedTarget)) return false;
		if (!TestEqual(FString(MoveIds[Index]) + TEXT(" contact flag"),
			EnumHasAllFlags(Move->Flags, EBattleMoveFlags::MakesContact), MakesContact[Index])) return false;
		FBattleSetup Setup;
		if (!TryBuildSetup(Fixture.Catalog, MakeSetup(MoveName, Index), Setup, Error))
		{
			AddError(Error);
			return false;
		}
		const FChoiceProvider Provider = [MoveName](
			const FBattleDecisionRequest& Request, FChoice& Out, FString&)
		{
			Out.Kind = EChoiceKind::Fight;
			Out.DefinitionId = Request.GetActingBattlerId() == MakeNumericId<FBattlerId>(11)
				? MoveName : FName(TEXT("Move.SwordsDance"));
			Out.ActiveTarget = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
			return true;
		};
		const FDriveFunction Drive = [Provider](
			FBattleEngine& Engine, FRunEvidence& Evidence, FString& OutError)
		{
			return LockTurn(Engine, Provider, Evidence, OutError)
				&& ExecuteLockedQueue(Engine, Evidence, OutError);
		};
		FRunEvidence Evidence;
		if (!RunDeterministicTwins(
			*this, FString(MoveIds[Index]), Fixture.Catalog, Setup, Drive, &Evidence,
			0xC11A5EEDULL + Index)) return false;
		const FBattleEvent* Used = FindUsed(Evidence.Replay, MoveName);
		if (!TestNotNull(FString(MoveIds[Index]) + TEXT(" publishes MoveUsed"), Used)) return false;
		const int32 Damage = CountActionEvents(
			Evidence.Replay, Used->GetActionId(), EBattleEventType::Damage);
		const int32 Missed = CountActionEvents(
			Evidence.Replay, Used->GetActionId(), EBattleEventType::Missed);
		ObservedMisses += Missed;
		if (!TestTrue(FString(MoveIds[Index]) + TEXT(" damages or visibly misses"),
			(Damage > 0) != (Missed > 0))) return false;
		TestEqual(FString(MoveIds[Index]) + TEXT(" completes exactly once"),
			CountActionEvents(Evidence.Replay, Used->GetActionId(),
				EBattleEventType::ActionCompleted), 1);
		if (!ValidateGlobalInvariants(
			*this, Fixture.Catalog, Evidence, FString(MoveIds[Index]))) return false;
	}
	if (!TestTrue(TEXT("Deterministic ordinary-damage fixtures include a visible miss"),
		ObservedMisses > 0)) return false;
	const auto RunBlockedCase = [this, &Fixture](
		const TCHAR* MoveId, const TCHAR* Label, EBattleEventType ExpectedEvent,
		bool bFairyImmunity)
	{
		FSetupSpec Spec = MakeSetup(FName(MoveId), bFairyImmunity ? 40 : 41);
		if (bFairyImmunity)
		{
			Spec.Battlers[1].SpeciesId = FName(TEXT("Species.Clefable"));
			Spec.Battlers[1].AbilityId = FName(TEXT("Ability.MagicGuard"));
		}
		else
		{
			Spec.Battlers[1].MoveIds = {FName(TEXT("Move.Protect"))};
		}
		FBattleSetup Setup;
		FString CaseError;
		if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, CaseError))
		{
			AddError(CaseError);
			return false;
		}
		const FChoiceProvider Provider = [MoveId, bFairyImmunity](
			const FBattleDecisionRequest& Request, FChoice& Out, FString&)
		{
			Out.Kind = EChoiceKind::Fight;
			Out.DefinitionId = Request.GetActingBattlerId() == MakeNumericId<FBattlerId>(11)
				? FName(MoveId) : FName(bFairyImmunity ? TEXT("Move.SwordsDance") : TEXT("Move.Protect"));
			Out.ActiveTarget = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
			return true;
		};
		const FDriveFunction Drive = [Provider](
			FBattleEngine& Engine, FRunEvidence& Evidence, FString& OutError)
		{
			return LockTurn(Engine, Provider, Evidence, OutError)
				&& ExecuteLockedQueue(Engine, Evidence, OutError);
		};
		FRunEvidence Evidence;
		if (!RunDeterministicTwins(*this, Label, Fixture.Catalog, Setup, Drive, &Evidence))
			return false;
		const FBattleEvent* Used = FindUsed(Evidence.Replay, FName(MoveId));
		if (!TestNotNull(FString(Label) + TEXT(" publishes MoveUsed"), Used)) return false;
		if (!TestEqual(FString(Label) + TEXT(" reports its blocked reason once"),
			CountActionEvents(Evidence.Replay, Used->GetActionId(), ExpectedEvent), 1)) return false;
		if (!TestEqual(FString(Label) + TEXT(" does not deal damage"),
			CountActionEvents(Evidence.Replay, Used->GetActionId(), EBattleEventType::Damage), 0)) return false;
		return ValidateGlobalInvariants(*this, Fixture.Catalog, Evidence, Label);
	};
	if (!RunBlockedCase(TEXT("Move.DragonPulse"), TEXT("Dragon Pulse into Fairy"),
		EBattleEventType::Immunity, true)) return false;
	if (!RunBlockedCase(TEXT("Move.WingAttack"), TEXT("Wing Attack into Protect"),
		EBattleEventType::Protected, false)) return false;
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
