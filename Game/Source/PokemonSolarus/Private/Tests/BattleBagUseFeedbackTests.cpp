#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleBagItem.h"
#include "Battle/BattleItemDisplayResolver.h"
#include "BattleTestFactories.h"
#include "Misc/AutomationTest.h"
#include "UI/BattleBagUseFeedback.h"

namespace BattleBagUseFeedbackTests
{
	using BattleTest::MakeActiveSlotId;
	using BattleTest::MakeNumericId;

	class FItemDisplayResolver final : public IBattleItemDisplayResolver
	{
	public:
		bool TryResolveItem(
			const FItemId ItemId,
			FBattleItemDisplayFacts& OutFacts) const override
		{
			OutFacts = FBattleItemDisplayFacts();
			OutFacts.ItemId = ItemId;
			OutFacts.Category = EBattleBagCategory::Medicine;
			OutFacts.Description = FText::FromString(TEXT("Test description"));
			if (ItemId == FBattleBagItemRules::GetHyperPotionId())
			{
				OutFacts.DisplayName = FText::FromString(TEXT("Hyper Potion"));
			}
			else if (ItemId == FBattleBagItemRules::GetReviveId())
			{
				OutFacts.DisplayName = FText::FromString(TEXT("Revive"));
			}
			else if (ItemId == FBattleBagItemRules::GetFullHealId())
			{
				OutFacts.DisplayName = FText::FromString(TEXT("Full Heal"));
			}
			return OutFacts.IsValid();
		}
	};

	bool TryCreateItemEvent(
		const uint64 EventOrdinal,
		const EBattleEventType Type,
		const FItemId ItemId,
		const FBattlerId TargetBattlerId,
		const TOptional<int64> NumericBefore,
		const TOptional<int64> NumericAfter,
		const TOptional<int64> NumericDelta,
		FBattleEvent& OutEvent)
	{
		FBattleEventSpec Spec;
		Spec.EventOrdinal = EventOrdinal;
		Spec.BattleId = MakeNumericId<FBattleId>(8101);
		Spec.TurnId = MakeNumericId<FTurnId>(8102);
		Spec.ActionId = MakeNumericId<FActionId>(8103);
		Spec.ResolutionId = MakeNumericId<FResolutionId>(8104);
		Spec.Type = Type;
		Spec.Cause = EBattleEventCause::Item;
		Spec.CauseActionKind = EBattleActionKind::Bag;
		Spec.Source.TrainerId = MakeNumericId<FTrainerId>(1);
		Spec.Source.BattlerId = MakeNumericId<FBattlerId>(11);
		Spec.Source.ActiveSlotId = MakeActiveSlotId(
			EBattleSide::Player, EBattlePosition::Left);
		Spec.Source.DefinitionId = ItemId.GetDefinitionId();
		FBattleEventTarget& Target = Spec.Targets.AddDefaulted_GetRef();
		Target.TrainerId = MakeNumericId<FTrainerId>(1);
		Target.BattlerId = TargetBattlerId;
		Spec.NumericBefore = NumericBefore;
		Spec.NumericAfter = NumericAfter;
		Spec.NumericDelta = NumericDelta;
		Spec.Visibility.Level = EBattleVisibilityLevel::Public;
		Spec.Visibility.bRevealSourceDefinition = Type == EBattleEventType::ItemUsed;
		return FBattleEvent::TryCreate(Spec, OutEvent);
	}

	TArray<FBattleEvent> MakeEvents(
		const FItemId ItemId,
		const FBattlerId TargetBattlerId,
		const EBattleEventType EffectType,
		const int64 NumericBefore,
		const int64 NumericAfter,
		const int64 NumericDelta)
	{
		TArray<FBattleEvent> Events;
		FBattleEvent ItemUsed;
		FBattleEvent Effect;
		check(TryCreateItemEvent(
			1, EBattleEventType::ItemUsed, ItemId, TargetBattlerId,
			{}, {}, {}, ItemUsed));
		check(TryCreateItemEvent(
			2, EffectType, ItemId, TargetBattlerId,
			NumericBefore, NumericAfter, NumericDelta, Effect));
		Events.Add(MoveTemp(ItemUsed));
		Events.Add(MoveTemp(Effect));
		return Events;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleBagUseFeedbackResolvedIdentityTest,
	"PokemonSolarus.Battle.Step8.Bag.ResolvedItemAndTargetFeedback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleBagUseFeedbackResolvedIdentityTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleBagUseFeedbackTests;
	const FItemDisplayResolver Resolver;
	const FBattlerId CharizardId = MakeNumericId<FBattlerId>(11);
	const FBattlerId VenusaurId = MakeNumericId<FBattlerId>(12);
	FBattleBagUseFeedbackPresentation Feedback;
	FString Error;

	const TArray<FBattleEvent> HyperPotionEvents = MakeEvents(
		FBattleBagItemRules::GetHyperPotionId(), CharizardId,
		EBattleEventType::Healing, 69, 138, 69);
	TestTrue(TEXT("Hyper Potion feedback builds from its resolved events"),
		BattleBagUseFeedback::TryBuild(
			FBattleBagItemRules::GetHyperPotionId(), CharizardId,
			FText::FromString(TEXT("Charizard")), Resolver,
			HyperPotionEvents, Feedback, Error));
	TestEqual(TEXT("Hyper Potion keeps its own item and target names"),
		Feedback.Message.ToString(),
		FString(TEXT("Hyper Potion restored 69 HP to Charizard!")));
	TestTrue(TEXT("Healing feedback requests the HP animation"), Feedback.bAnimateHP);

	const TArray<FBattleEvent> ReviveEvents = MakeEvents(
		FBattleBagItemRules::GetReviveId(), VenusaurId,
		EBattleEventType::Healing, 0, 70, 70);
	TestTrue(TEXT("Revive feedback builds from its resolved events"),
		BattleBagUseFeedback::TryBuild(
			FBattleBagItemRules::GetReviveId(), VenusaurId,
			FText::FromString(TEXT("Venusaur")), Resolver,
			ReviveEvents, Feedback, Error));
	TestEqual(TEXT("Revive cannot reuse Hyper Potion or Charizard text"),
		Feedback.Message.ToString(),
		FString(TEXT("Revive restored 70 HP to Venusaur!")));
	TestTrue(TEXT("Revive feedback requests the HP animation"), Feedback.bAnimateHP);

	const TArray<FBattleEvent> FullHealEvents = MakeEvents(
		FBattleBagItemRules::GetFullHealId(), VenusaurId,
		EBattleEventType::StatusChanged, 1, 0, -1);
	TestTrue(TEXT("Full Heal feedback builds from its resolved status event"),
		BattleBagUseFeedback::TryBuild(
			FBattleBagItemRules::GetFullHealId(), VenusaurId,
			FText::FromString(TEXT("Venusaur")), Resolver,
			FullHealEvents, Feedback, Error));
	TestEqual(TEXT("Full Heal uses status feedback rather than healing text"),
		Feedback.Message.ToString(),
		FString(TEXT("Full Heal cured Venusaur's status conditions!")));
	TestFalse(TEXT("Full Heal does not request an HP animation"), Feedback.bAnimateHP);

	TestFalse(TEXT("A mismatched selected target is rejected"),
		BattleBagUseFeedback::TryBuild(
			FBattleBagItemRules::GetReviveId(), CharizardId,
			FText::FromString(TEXT("Charizard")), Resolver,
			ReviveEvents, Feedback, Error));
	TestFalse(TEXT("A mismatched selected item is rejected"),
		BattleBagUseFeedback::TryBuild(
			FBattleBagItemRules::GetHyperPotionId(), VenusaurId,
			FText::FromString(TEXT("Venusaur")), Resolver,
			ReviveEvents, Feedback, Error));
	return true;
}

#endif
