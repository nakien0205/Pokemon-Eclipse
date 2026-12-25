#if WITH_DEV_AUTOMATION_TESTS

// FBattleTurnHistory answers over hand-built event logs, including situations the scenario
// harness does not play: Struggle, disobedience, Bag actions, and mixed spread results.

#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleActionQueue.h"
#include "../Battle/BattleState.h"
#include "../Battle/BattleTurnHistory.h"
#include "Misc/AutomationTest.h"

namespace BattleTurnHistoryTestsPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using EType = EBattleEventType;
	using ECause = EBattleEventCause;

	constexpr uint64 Me = 11;
	constexpr uint64 Foe = 21;
	constexpr uint64 OtherFoe = 22;
	constexpr uint64 Now = 5;

	/** Battlers 11 to 19 belong to trainer 1, the rest to trainer 2. */
	FTrainerId TrainerOf(const uint64 Battler)
	{
		return MakeNumericId<FTrainerId>(Battler < 20 ? 1 : 2);
	}

	/** Builds an event log one event at a time; turn, action, and resolution hold until changed. */
	struct FLog
	{
		TArray<FBattleEvent> Events;
		uint64 Turn = Now;
		uint64 Resolution = 1;
		const TCHAR* Move = TEXT("Move.Tackle");
		EBattleActionKind Kind = EBattleActionKind::Fight;

		FLog& Add(
			const EType Type,
			const ECause Cause,
			const uint64 Source,
			const uint64 Target = 0,
			const TOptional<int64> Delta = {},
			const bool bHit = false)
		{
			FBattleEventSpec Spec;
			Spec.EventOrdinal = Events.Num() + 1;
			Spec.BattleId = MakeNumericId<FBattleId>(1);
			Spec.TurnId = MakeNumericId<FTurnId>(Turn);
			// One action per battler and turn.
			Spec.ActionId = MakeNumericId<FActionId>(Turn * 100 + Source);
			Spec.ResolutionId = MakeNumericId<FResolutionId>(Resolution);
			Spec.Type = Type;
			Spec.Cause = Cause;
			Spec.CauseActionKind = Kind;
			Spec.Source.TrainerId = TrainerOf(Source);
			Spec.Source.BattlerId = MakeNumericId<FBattlerId>(Source);
			Spec.Source.DefinitionId = MakeDefinitionId<FDefinitionId>(Move);
			if (Target != 0)
			{
				FBattleEventTarget& Entry = Spec.Targets.AddDefaulted_GetRef();
				Entry.TrainerId = TrainerOf(Target);
				Entry.BattlerId = MakeNumericId<FBattlerId>(Target);
			}
			Spec.NumericDelta = Delta;
			if (bHit)
			{
				Spec.HitIndex = static_cast<uint16>(1);
				Spec.HitCount = static_cast<uint16>(1);
			}
			FBattleEvent Event;
			const bool bCreated = FBattleEvent::TryCreate(Spec, Event);
			check(bCreated);
			Events.Add(MoveTemp(Event));
			return *this;
		}

		/** Damage and the HP loss it causes; a move's own hits carry a hit index. */
		FLog& Hurt(const ECause Cause, const uint64 Source, const uint64 Target, const bool bHit)
		{
			return Add(EType::Damage, Cause, Source, Target, -10, bHit)
				.Add(EType::HPChanged, Cause, Source, Target, -10, bHit);
		}

		FLog& NextResolution()
		{
			++Resolution;
			return *this;
		}

		FBattleTurnHistory History() const
		{
			return FBattleTurnHistory(Events, MakeNumericId<FTurnId>(Now));
		}
	};

	FBattlerId Id(const uint64 Battler)
	{
		return MakeNumericId<FBattlerId>(Battler);
	}

	FBattleLockedActionState MakeLockedAction(const uint64 Battler, const EBattleActionKind Kind)
	{
		FBattleLockedActionState Action;
		const bool bCreated = Kind == EBattleActionKind::Bag
			? FBattleDecision::TryCreateBag(1, TrainerOf(Battler), Id(Battler),
				MakeDefinitionId<FItemId>(TEXT("Item.Potion")), MakePartySlotId(0), FActiveSlotId(), Action.Decision)
			: FBattleDecision::TryCreateFight(1, TrainerOf(Battler), Id(Battler),
				MakeDefinitionId<FMoveId>(TEXT("Move.Tackle")),
				MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left), Action.Decision);
		check(bCreated);
		return Action;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTurnHistoryActionLeftTest,
	"PokemonSolarus.Battle.TurnHistory.HasNoActionLeft",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTurnHistoryActionLeftTest::RunTest(const FString& Parameters)
{
	using namespace BattleTurnHistoryTestsPrivate;
	const FTurnId Earlier = MakeNumericId<FTurnId>(Now - 1);
	const auto Done = [Earlier](const TArray<FBattleLockedActionState>& Actions, const FTurnId Entered)
	{
		return FLog().History().HasNoActionLeft(Actions, Id(Foe), Entered);
	};
	for (const EBattleActionKind Kind : {EBattleActionKind::Fight, EBattleActionKind::Bag})
	{
		const FString Name = Kind == EBattleActionKind::Bag ? TEXT("a Bag action ") : TEXT("a move ");
		FBattleLockedActionState Action = MakeLockedAction(Foe, Kind);
		TestFalse(*(Name + TEXT("still to come")), Done({Action}, Earlier));
		Action.bFinished = true;
		TestTrue(*(Name + TEXT("removed before it started")), Done({Action}, Earlier));
		Action.bStarted = true;
		TestTrue(*(Name + TEXT("already done")), Done({Action}, Earlier));
		TestFalse(*(Name + TEXT("of a battler that entered this turn")),
			Done({Action}, MakeNumericId<FTurnId>(Now)));
	}
	TestTrue(TEXT("another battler's waiting action does not matter"),
		Done({MakeLockedAction(OtherFoe, EBattleActionKind::Fight)}, Earlier));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTurnHistoryDamageTest,
	"PokemonSolarus.Battle.TurnHistory.Damage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTurnHistoryDamageTest::RunTest(const FString& Parameters)
{
	using namespace BattleTurnHistoryTestsPrivate;
	const auto Damaged = [](const FLog& Log) { return Log.History().WasDamagedThisTurn(Id(Me)); };
	const auto HitByFoe = [](const FLog& Log) { return Log.History().WasHitThisTurn(Id(Me), Id(Foe)); };

	const FLog Hit = FLog().Hurt(ECause::Move, Foe, Me, true);
	TestTrue(TEXT("a hit is damage"), Damaged(Hit));
	TestTrue(TEXT("a hit is a hit by its user"), HitByFoe(Hit));
	TestFalse(TEXT("a hit is not a hit by another opponent"), Hit.History().WasHitThisTurn(Id(Me), Id(OtherFoe)));
	TestFalse(TEXT("the attacker was not damaged"), Hit.History().WasDamagedThisTurn(Id(Foe)));

	const FLog Contact = FLog().Hurt(ECause::Rule, Foe, Me, false);
	TestTrue(TEXT("contact damage is damage"), Damaged(Contact));
	TestFalse(TEXT("contact damage is not a move's hit"), HitByFoe(Contact));

	TestTrue(TEXT("recoil is damage"), Damaged(FLog().Hurt(ECause::Move, Me, Me, false)));
	const FString StruggleName =
		FBattleBuiltInMoveDefinitions::GetStruggleMoveId().GetDefinitionId().GetName().ToString();
	FLog Struggle;
	Struggle.Move = *StruggleName;
	TestFalse(TEXT("Struggle's recoil does not count"), Damaged(Struggle.Hurt(ECause::Move, Me, Me, false)));
	FLog Struck;
	Struck.Move = *StruggleName;
	TestTrue(TEXT("being hit by Struggle counts"), Damaged(Struck.Hurt(ECause::Move, Foe, Me, true)));

	FLog Cost;
	Cost.Move = TEXT("Move.Substitute");
	TestFalse(TEXT("the HP paid for a Substitute does not count"),
		Damaged(Cost.Add(EType::HPChanged, ECause::Move, Me, Me, -10)));
	const FLog Shielded = FLog().Add(EType::Damage, ECause::Move, Foe, Me, -10, true);
	TestFalse(TEXT("a hit on the Substitute is not damage"), Damaged(Shielded));
	TestFalse(TEXT("a hit on the Substitute is not a hit"), HitByFoe(Shielded));
	TestFalse(TEXT("healing is not damage"), Damaged(FLog()
		.Add(EType::Healing, ECause::Item, Me, Me, 10).Add(EType::HPChanged, ECause::Item, Me, Me, 10)));

	FLog Older;
	Older.Turn = Now - 1;
	Older.Hurt(ECause::Move, Foe, Me, true);
	Older.Turn = Now;
	Older.Add(EType::ActionStarted, ECause::Action, Me);
	TestFalse(TEXT("last turn's damage does not count"), Damaged(Older));
	TestFalse(TEXT("last turn's hit does not count"), HitByFoe(Older));

	FLog Entered = FLog().Hurt(ECause::Move, Foe, Me, true).Add(EType::EnteredActiveSlot, ECause::Action, Me, Me);
	TestFalse(TEXT("damage before entering does not count"), Damaged(Entered));
	TestFalse(TEXT("a hit before entering does not count"), HitByFoe(Entered));
	TestTrue(TEXT("hazard damage after entering counts"), Damaged(Entered.Hurt(ECause::Rule, Me, Me, false)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTurnHistoryLastActionTest,
	"PokemonSolarus.Battle.TurnHistory.LastActionFailed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTurnHistoryLastActionTest::RunTest(const FString& Parameters)
{
	using namespace BattleTurnHistoryTestsPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}

	struct FCase
	{
		const TCHAR* Label;
		bool bFailed;
		const TCHAR* Move;
		/** Appends what happens between the start and the completion of the action. */
		TFunction<void(FLog&)> Play;
	};
	const auto Used = [](FLog& Log) -> FLog&
	{
		return Log.NextResolution().Add(EType::MoveUsed, ECause::Move, Me).NextResolution();
	};
	const auto Reports = [Used](const EType Type)
	{
		return [Used, Type](FLog& Log) { Used(Log).Add(Type, ECause::Move, Me, Foe); };
	};
	const TArray<FCase> Cases{
		{TEXT("a hit"), false, TEXT("Move.Tackle"), [Used](FLog& L) { Used(L).Hurt(ECause::Move, Me, Foe, true); }},
		{TEXT("a miss"), true, TEXT("Move.Tackle"), Reports(EType::Missed)},
		{TEXT("an immune target"), true, TEXT("Move.Tackle"), Reports(EType::Immunity)},
		{TEXT("an unreachable target"), true, TEXT("Move.Tackle"), Reports(EType::Unreachable)},
		{TEXT("a protected target"), false, TEXT("Move.Tackle"), Reports(EType::Protected)},
		{TEXT("a charging turn"), false, TEXT("Move.SolarBeam"), [Used](FLog& L) { Used(L); }},
		{TEXT("no target"), true, TEXT("Move.Tackle"), [Used](FLog& L)
			{ Used(L).Add(EType::ActionCanceled, ECause::Targeting, Me); }},
		{TEXT("stopped before the move"), true, TEXT("Move.Tackle"), [](FLog& L)
			{ L.NextResolution().Add(EType::ActionCanceled, ECause::Rule, Me); }},
		{TEXT("recharging"), false, TEXT("Move.HyperBeam"), [](FLog& L)
			{ L.Add(EType::ActionCanceled, ECause::Rule, Me); }},
		{TEXT("disobedience"), true, TEXT("Move.Tackle"), [](FLog& L)
			{ L.Add(EType::ObedienceRefused, ECause::Rule, Me); }},
		{TEXT("a spread move that missed one target and hit the other"), false, TEXT("Move.Surf"), [Used](FLog& L)
			{ Used(L).Add(EType::Missed, ECause::Move, Me, Foe).Hurt(ECause::Move, Me, OtherFoe, true); }},
		{TEXT("a spread move that missed one target and met Protect"), true, TEXT("Move.Surf"), [Used](FLog& L)
			{ Used(L).Add(EType::Missed, ECause::Move, Me, Foe).Add(EType::Protected, ECause::Move, Me, OtherFoe); }},
		{TEXT("a hit whose added effect failed"), false, TEXT("Move.Tackle"), [Used](FLog& L)
			{ Used(L).Hurt(ECause::Move, Me, Foe, true).Add(EType::EffectFailed, ECause::Move, Me, Foe); }},
		{TEXT("a status move that worked"), false, TEXT("Move.Growl"), Reports(EType::StatStageChanged)},
		{TEXT("a status move at the limit"), true, TEXT("Move.Growl"), Reports(EType::EffectCapped)},
		{TEXT("a status move that changed one stat of two"), false, TEXT("Move.Tickle"), [Used](FLog& L)
			{ Used(L).Add(EType::EffectCapped, ECause::Move, Me, Foe)
				.Add(EType::StatStageChanged, ECause::Move, Me, Foe); }},
		{TEXT("a failed status move and an item's change"), true, TEXT("Move.Growl"), [Used](FLog& L)
			{ Used(L).Add(EType::EffectFailed, ECause::Move, Me, Foe)
				.Add(EType::StatStageChanged, ECause::Item, Me, Me); }}};
	for (const FCase& Case : Cases)
	{
		FLog Log;
		Log.Turn = Now - 1;
		Log.Move = Case.Move;
		Log.Add(EType::ActionStarted, ECause::Action, Me);
		Case.Play(Log);
		Log.Add(EType::ActionCompleted, ECause::Action, Me);
		FLog Left = Log;
		Left.NextResolution().Add(EType::LeftActiveSlot, ECause::Action, Me, Me);
		// The other side's failure and this turn's own start must not change the answer.
		Log.NextResolution().Add(EType::ActionStarted, ECause::Action, Foe)
			.Add(EType::Missed, ECause::Move, Foe, Me).Add(EType::ActionCompleted, ECause::Action, Foe);
		Log.Turn = Now;
		Log.NextResolution().Add(EType::ActionStarted, ECause::Action, Me);
		TestEqual(Case.Label, Log.History().DidLastActionFail(Id(Me), Fixture.Catalog), Case.bFailed);
		TestFalse(*FString::Printf(TEXT("%s, a turn later"), Case.Label),
			FBattleTurnHistory(Log.Events, MakeNumericId<FTurnId>(Now + 1)).DidLastActionFail(Id(Me), Fixture.Catalog));
		TestFalse(*FString::Printf(TEXT("%s, then leaving the field"), Case.Label),
			Left.History().DidLastActionFail(Id(Me), Fixture.Catalog));
	}

	FLog Bag;
	Bag.Turn = Now - 1;
	Bag.Kind = EBattleActionKind::Bag;
	Bag.Add(EType::ActionStarted, ECause::Action, Me).NextResolution()
		.Add(EType::ActionCanceled, ECause::Action, Me).Add(EType::ActionCompleted, ECause::Action, Me);
	TestFalse(TEXT("a Bag action is not a move"), Bag.History().DidLastActionFail(Id(Me), Fixture.Catalog));
	TestFalse(TEXT("no action at all"), FLog().History().DidLastActionFail(Id(Me), Fixture.Catalog));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTurnHistoryPartyFaintTest,
	"PokemonSolarus.Battle.TurnHistory.PartyMemberFainted",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTurnHistoryPartyFaintTest::RunTest(const FString& Parameters)
{
	using namespace BattleTurnHistoryTestsPrivate;
	const auto Fainted = [](const uint64 Turn, const uint64 Battler)
	{
		FLog Log;
		Log.Turn = Turn;
		Log.Add(EType::Fainted, ECause::Rule, Battler, Battler);
		// A replacement entering does not end a party's history.
		Log.Add(EType::EnteredActiveSlot, ECause::Action, Me, Me);
		return Log.History().DidPartyMemberFaintLastTurn(TrainerOf(Me));
	};
	TestTrue(TEXT("a party member fainted last turn"), Fainted(Now - 1, 12));
	TestFalse(TEXT("a party member fainted two turns ago"), Fainted(Now - 2, 12));
	TestFalse(TEXT("a party member fainted this turn"), Fainted(Now, 12));
	TestFalse(TEXT("an opponent fainted last turn"), Fainted(Now - 1, Foe));
	return true;
}

#endif
