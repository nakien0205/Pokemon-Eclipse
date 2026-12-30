#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleBagItem.h"
#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleItemDisplayResolver.h"
#include "Battle/BattleMoveDisplayResolver.h"
#include "Battle/BattleRandom.h"
#include "BattleTestFactories.h"
#include "Misc/AutomationTest.h"
#include "UI/BattleCommandWidget.h"
#include "UI/BattleBagFlowState.h"
#include "UI/BattleHUDDisplayState.h"
#include "UI/BattleMoveSelectorState.h"
#include "UI/BattlePresentationAdapter.h"

namespace BattlePresentationAdapterTests
{
	using BattleTest::MakeActiveSlotId;
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;
	using BattleTest::MakePartySlotId;

	constexpr uint64 PlayerTrainerValue = 8101;
	constexpr uint64 OpponentTrainerValue = 8102;
	constexpr uint64 PlayerBattlerValue = 8111;
	constexpr uint64 PlayerReserveBattlerValue = 8112;
	constexpr uint64 OpponentBattlerValue = 8121;
	const TCHAR* SpeciesName = TEXT("Species.UI.Presentation");
	const TCHAR* MoveName = TEXT("Move.UI.Presentation");
	const TCHAR* AbilityName = TEXT("Ability.UI.Presentation");

	struct FPresentationScenario
	{
		bool bHasReserve = true;
		bool bHasUsableItem = true;
		bool bStatusMove = false;
		EBattleTargetClass MoveTargetClass = EBattleTargetClass::SelectedOpponent;
	};

	class FPresentationDisplayNameResolver final
		: public IBattleDisplayNameResolver
	{
	public:
		explicit FPresentationDisplayNameResolver(const bool bInCanResolve = true)
			: bCanResolve(bInCanResolve)
		{
		}

		virtual bool TryResolveSpeciesName(
			const FSpeciesFormId SpeciesFormId,
			FText& OutDisplayName) const override
		{
			OutDisplayName = FText::GetEmpty();
			if (!bCanResolve
				|| SpeciesFormId != MakeDefinitionId<FSpeciesFormId>(SpeciesName))
			{
				return false;
			}
			OutDisplayName = FText::FromString(TEXT("Presentation Pokemon"));
			return true;
		}

	private:
		bool bCanResolve = true;
	};

	class FPresentationMoveDisplayResolver final
		: public IBattleMoveDisplayResolver
	{
	public:
		FPresentationMoveDisplayResolver()
		{
			CatalogReference = {
				MakeDefinitionId<FDefinitionId>(TEXT("Catalog.UI.Presentation")),
				1};
			Facts.MoveId = MakeDefinitionId<FMoveId>(MoveName);
			Facts.Type = EPokemonType::Normal;
			Facts.Category = EBattleMoveCategory::Physical;
			Facts.Power = 40;
			Facts.BasePP = 20;
			Facts.Accuracy = 100;
			Facts.Text.DisplayName = FText::FromString(TEXT("Presentation Move"));
			Facts.Text.ShortDescription =
				FText::FromString(TEXT("Presentation move description."));
			StruggleText.DisplayName = FText::FromString(TEXT("Presentation Struggle"));
			StruggleText.ShortDescription =
				FText::FromString(TEXT("Presentation Struggle description."));
		}

		virtual FBattleSnapshotReference GetCatalogReference() const override
		{
			return CatalogReference;
		}

		virtual bool TryResolveOrdinaryMove(
			const FMoveId MoveId,
			FBattleOrdinaryMoveDisplayFacts& OutFacts) const override
		{
			OutFacts = FBattleOrdinaryMoveDisplayFacts();
			if (!bResolveOrdinary || MoveId != MakeDefinitionId<FMoveId>(MoveName))
			{
				return false;
			}
			OutFacts = Facts;
			return true;
		}

		virtual bool TryResolveStruggle(
			FBattleMovePresentationText& OutText) const override
		{
			OutText = StruggleText;
			return StruggleText.IsValid();
		}

		FBattleSnapshotReference CatalogReference;
		FBattleOrdinaryMoveDisplayFacts Facts;
		FBattleMovePresentationText StruggleText;
		bool bResolveOrdinary = true;
	};

	class FPresentationItemDisplayResolver final
		: public IBattleItemDisplayResolver
	{
	public:
		virtual bool TryResolveItem(
			const FItemId ItemId,
			FBattleItemDisplayFacts& OutFacts) const override
		{
			OutFacts = FBattleItemDisplayFacts();
			if (!bCanResolve
				|| ItemId != FBattleBagItemRules::GetHyperPotionId())
			{
				return false;
			}
			OutFacts.ItemId = ItemId;
			OutFacts.Category = EBattleBagCategory::Medicine;
			OutFacts.DisplayName = FText::FromString(TEXT("Hyper Potion"));
			OutFacts.Description = FText::FromString(
				TEXT("Restores a Pokémon's HP by 120 points"));
			return true;
		}

		bool bCanResolve = true;
	};

	TArray<FBattleTypeChartEntry> MakePresentationTypeChart()
	{
		TArray<FBattleTypeChartEntry> Entries;
		Entries.Reserve(FBattleTypeChart::EntryCount);
		for (int32 AttackingIndex = 0;
			AttackingIndex < FBattleTypeChart::TypeCount;
			++AttackingIndex)
		{
			for (int32 DefendingIndex = 0;
				DefendingIndex < FBattleTypeChart::TypeCount;
				++DefendingIndex)
			{
				Entries.Add(
					{
						static_cast<EPokemonType>(AttackingIndex),
						static_cast<EPokemonType>(DefendingIndex),
						1,
						1
					});
			}
		}
		return Entries;
	}

	FBattleDefinitionCatalog MakePresentationCatalog(
		const FPresentationScenario& Scenario)
	{
		FBattleDefinitionCatalogInput Input;
		Input.TypeChartEntries = MakePresentationTypeChart();

		FBattleSpeciesFormDefinition Species;
		Species.Id = MakeDefinitionId<FSpeciesFormId>(SpeciesName);
		Species.PrimaryType = EPokemonType::Normal;
		Species.BaseStats = {80, 80, 80, 80, 80, 80};
		Species.CatchRate = 45;
		Species.AbilityChoices.Add(MakeDefinitionId<FAbilityId>(AbilityName));
		Input.SpeciesForms.Add(Species);
		Input.Abilities.Add({MakeDefinitionId<FAbilityId>(AbilityName)});

		FBattleMoveDefinition Move;
		Move.Id = MakeDefinitionId<FMoveId>(MoveName);
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Physical;
		Move.Power = 40;
		Move.Accuracy = 100;
		Move.BasePP = 20;
		Move.TargetClass = Scenario.MoveTargetClass;
		FBattleMoveEffectDescriptor Damage;
		Damage.Kind = EBattleMoveEffectKind::Damage;
		Damage.Target =
			Scenario.MoveTargetClass == EBattleTargetClass::FixedSpreadSet
			|| Scenario.MoveTargetClass == EBattleTargetClass::FixedOpponentSpreadSet
				? EBattleEffectTarget::AllResolvedTargets
				: EBattleEffectTarget::ResolvedTarget;
		Move.Effects.Add(Damage);
		if (Scenario.bStatusMove)
		{
			Move.Category = EBattleMoveCategory::Status;
			Move.Power = 0;
			Move.bAlwaysHits = Scenario.MoveTargetClass == EBattleTargetClass::Self;
			Move.Accuracy = Move.bAlwaysHits ? 0 : 100;
			FBattleMoveEffectDescriptor Stage;
			Stage.Kind = EBattleMoveEffectKind::ModifyStatStage;
			Stage.Target = Scenario.MoveTargetClass == EBattleTargetClass::Self
				? EBattleEffectTarget::User : Damage.Target;
			Stage.Stat = EBattleStat::SpecialAttack;
			Stage.MagnitudeNumerator = 2;
			Move.Effects = {Stage};
		}
		Input.Moves.Add(Move);

		Input.Items.Add(
			{
				FBattleBagItemRules::GetHyperPotionId(),
				EBattleItemKind::Battle
			});

		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics));
		return Catalog;
	}

	FBattlePartyEntrySetup MakePresentationPartyEntry(
		const uint64 TrainerValue,
		const uint64 BattlerValue,
		const int32 PartyIndex,
		const int32 CurrentHP)
	{
		FBattlePartyEntrySetup Entry;
		Entry.TrainerId = MakeNumericId<FTrainerId>(TrainerValue);
		Entry.BattlerId = MakeNumericId<FBattlerId>(BattlerValue);
		Entry.SourcePokemonId = MakeNumericId<FSourcePokemonId>(8200 + BattlerValue);
		Entry.PartySlotId = MakePartySlotId(PartyIndex);
		Entry.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(SpeciesName);
		Entry.Level = 50;
		Entry.Stats = {200, 100, 100, 100, 100, 100};
		Entry.CurrentHP = CurrentHP;
		Entry.AbilityId = MakeDefinitionId<FAbilityId>(AbilityName);
		Entry.Moves.Add(
			{
				0,
				MakeDefinitionId<FMoveId>(MoveName),
				10,
				20
			});
		return Entry;
	}

	FBattleSetup MakePresentationSetup(const FPresentationScenario& Scenario)
	{
		FBattleSetupInput Input;
		Input.BattleId = MakeNumericId<FBattleId>(8100);
		Input.SettingsReference =
			{MakeDefinitionId<FDefinitionId>(TEXT("Settings.UI.Presentation")), 1};
		Input.CatalogReference =
			{MakeDefinitionId<FDefinitionId>(TEXT("Catalog.UI.Presentation")), 1};
		Input.EncounterKind = EBattleEncounterKind::Trainer;
		Input.Format = EBattleFormat::Single;
		Input.CaptureCapacity = {3, 100};
		Input.Policies.bBagAllowed = true;
		Input.Policies.bRunAllowed = false;
		Input.Policies.bCaptureAllowed = false;
		Input.Policies.WildFleeMode = EBattleWildFleeMode::Disabled;

		FBattleTrainerSetup Player;
		Player.TrainerId = MakeNumericId<FTrainerId>(PlayerTrainerValue);
		Player.Side = EBattleSide::Player;
		Player.Role = EBattleTrainerRole::Player;
		Player.Controller = EBattleDecisionController::Human;
		Player.SelectorProfileId =
			MakeDefinitionId<FDefinitionId>(TEXT("Selector.UI.Player"));
		if (Scenario.bHasUsableItem)
		{
			Player.Bag.Add({FBattleBagItemRules::GetHyperPotionId(), 1});
		}
		Input.Trainers.Add(Player);

		FBattleTrainerSetup Opponent;
		Opponent.TrainerId = MakeNumericId<FTrainerId>(OpponentTrainerValue);
		Opponent.Side = EBattleSide::Opponent;
		Opponent.Role = EBattleTrainerRole::Opponent;
		Opponent.Controller = EBattleDecisionController::EnemyAI;
		Opponent.SelectorProfileId =
			MakeDefinitionId<FDefinitionId>(TEXT("Selector.UI.Opponent"));
		Input.Trainers.Add(Opponent);

		Input.PartyEntries.Add(MakePresentationPartyEntry(
			PlayerTrainerValue,
			PlayerBattlerValue,
			0,
			100));
		if (Scenario.bHasReserve)
		{
			Input.PartyEntries.Add(MakePresentationPartyEntry(
				PlayerTrainerValue,
				PlayerReserveBattlerValue,
				1,
				200));
		}
		Input.PartyEntries.Add(MakePresentationPartyEntry(
			OpponentTrainerValue,
			OpponentBattlerValue,
			0,
			200));

		const FActiveSlotId PlayerSlot = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		const FActiveSlotId OpponentSlot = MakeActiveSlotId(
			EBattleSide::Opponent,
			EBattlePosition::Left);
		Input.StartingActive.Add(
			{
				PlayerSlot,
				MakeNumericId<FTrainerId>(PlayerTrainerValue),
				MakeNumericId<FBattlerId>(PlayerBattlerValue)
			});
		Input.StartingActive.Add(
			{
				OpponentSlot,
				MakeNumericId<FTrainerId>(OpponentTrainerValue),
				MakeNumericId<FBattlerId>(OpponentBattlerValue)
			});
		Input.ObedienceInputs.Add(
			{
				MakeNumericId<FBattlerId>(PlayerBattlerValue),
				true,
				100,
				8
			});

		FBattleSetup Setup;
		EBattleSetupValidationError Error = EBattleSetupValidationError::None;
		check(FBattleSetup::TryCreate(Input, Setup, Error));
		return Setup;
	}

	TUniquePtr<FBattleEngine> MakePresentationEngine(
		const FPresentationScenario& Scenario)
	{
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		check(FBattleEngine::TryCreate(
			MakePresentationSetup(Scenario),
			MakePresentationCatalog(Scenario),
			MakeUnique<FSeededBattleRandom>(8100),
			Engine,
			Rejection));
		return Engine;
	}

	FBattleSnapshot MakeSelectingObserverSnapshot(
		const FPresentationScenario& Scenario)
	{
		TUniquePtr<FBattleEngine> Engine = MakePresentationEngine(Scenario);
		FBattleRejection Rejection;
		check(Engine->TryBeginActionDecisionSequence(Rejection));
		return Engine->GetSnapshotForObserver(
			MakeNumericId<FTrainerId>(PlayerTrainerValue));
	}

	FActiveSlotId GetPlayerSlot()
	{
		return MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left);
	}

	template <typename ElementType>
	void CopyView(
		const TConstArrayView<ElementType> Source,
		TArray<ElementType>& Destination)
	{
		Destination.Reset(Source.Num());
		Destination.Append(Source.GetData(), Source.Num());
	}

	FBattleDecisionRequestSpec CopyRequestSpec(
		const FBattleDecisionRequest& Request)
	{
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = Request.GetStateVersion();
		Spec.RequestKind = Request.GetRequestKind();
		Spec.DecisionOwnerTrainerId = Request.GetDecisionOwnerTrainerId();
		Spec.ActingBattlerId = Request.GetActingBattlerId();
		Spec.ActingSlotId = Request.GetActingSlotId();
		CopyView(Request.GetLegalActionKinds(), Spec.LegalActionKinds);
		CopyView(Request.GetLegalMoveIds(), Spec.LegalMoveIds);
		CopyView(
			Request.GetAutomaticallyTargetedMoveIds(),
			Spec.AutomaticallyTargetedMoveIds);
		CopyView(Request.GetLegalSwitchPartySlots(), Spec.LegalSwitchPartySlots);
		CopyView(Request.GetLegalItemIds(), Spec.LegalItemIds);
		CopyView(Request.GetLegalActiveTargets(), Spec.LegalActiveTargets);
		CopyView(Request.GetLegalPartyTargets(), Spec.LegalPartyTargets);
		CopyView(Request.GetLegalMoveTargets(), Spec.LegalMoveTargets);
		CopyView(Request.GetLegalItemPartyTargets(), Spec.LegalItemPartyTargets);
		CopyView(Request.GetLegalItemActiveTargets(), Spec.LegalItemActiveTargets);
		CopyView(Request.GetUnavailableOptions(), Spec.UnavailableOptions);
		return Spec;
	}

	FBattleDecisionRequest MakeRequest(
		const FBattleDecisionRequestSpec& Spec)
	{
		FBattleDecisionRequest Request;
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(Spec, Request, Rejection));
		return Request;
	}

	FBattleDecisionRequest MakeUnavailableMoveRequest(
		const FBattleDecisionRequest& Request)
	{
		FBattleDecisionRequestSpec Spec = CopyRequestSpec(Request);
		Spec.LegalActionKinds.Remove(EBattleActionKind::Fight);
		Spec.LegalMoveIds.Reset();
		Spec.AutomaticallyTargetedMoveIds.Reset();
		Spec.LegalMoveTargets.Reset();
		FBattleUnavailableDecisionOption Unavailable;
		Unavailable.Kind = EBattleDecisionOptionKind::Move;
		Unavailable.Reason = EBattleOptionUnavailableReason::NoPP;
		Unavailable.MoveId = MakeDefinitionId<FMoveId>(MoveName);
		Spec.UnavailableOptions.Add(Unavailable);
		return MakeRequest(Spec);
	}
}

class FBattlePresentationAdapterTestFixture
{
public:
	static bool TryMapUnavailableReason(
		const EBattleActionKind ActionKind,
		const EBattleOptionUnavailableReason Reason,
		FText& OutText)
	{
		return FBattlePresentationAdapter::TryMapUnavailableReason(
			ActionKind,
			Reason,
			OutText);
	}

	static void ReplacePendingRequest(
		FBattleSnapshot& Snapshot,
		const FBattleDecisionRequest& Request)
	{
		Snapshot.PendingDecisionRequests = {Request};
		Snapshot.PendingDecision = Request;
	}

	static void RemoveActingBattler(
		FBattleSnapshot& Snapshot,
		const FBattlerId BattlerId)
	{
		Snapshot.ObservedBattlers.RemoveAll(
			[BattlerId](const FBattleObservedBattler& Battler)
			{
				return Battler.BattlerId == BattlerId;
			});
	}

	static void DisableActingSlot(
		FBattleSnapshot& Snapshot,
		const FActiveSlotId SlotId)
	{
		if (FBattleObservedActiveSlot* Slot =
			Snapshot.ObservedActiveSlots.FindByPredicate(
				[SlotId](const FBattleObservedActiveSlot& Candidate)
				{
					return Candidate.ActiveSlotId == SlotId;
				}))
		{
			Slot->bAvailable = false;
		}
	}

	static void SetAssignedMoveSlotIndex(
		FBattleSnapshot& Snapshot,
		const FBattlerId BattlerId,
		const uint8 SlotIndex)
	{
		if (FBattleObservedBattler* Battler =
			Snapshot.ObservedBattlers.FindByPredicate(
				[BattlerId](const FBattleObservedBattler& Candidate)
				{
					return Candidate.BattlerId == BattlerId;
				});
			Battler && !Battler->Moves.IsEmpty())
		{
			Battler->Moves[0].SlotIndex = SlotIndex;
		}
	}

	static void SetAssignedMovePP(
		FBattleSnapshot& Snapshot,
		const FBattlerId BattlerId,
		const int32 CurrentPP,
		const int32 MaxPP)
	{
		if (FBattleObservedBattler* Battler =
			Snapshot.ObservedBattlers.FindByPredicate(
				[BattlerId](const FBattleObservedBattler& Candidate)
				{
					return Candidate.BattlerId == BattlerId;
				});
			Battler && !Battler->Moves.IsEmpty())
		{
			Battler->Moves[0].CurrentPP = CurrentPP;
			Battler->Moves[0].MaxPP = MaxPP;
		}
	}

	static void ApplyObservedStatStage(
		FBattleSnapshot& Snapshot,
		const FBattlerId BattlerId,
		const EBattleStat Stat,
		const int32 Delta)
	{
		if (FBattleObservedBattler* Battler =
			Snapshot.ObservedBattlers.FindByPredicate(
				[BattlerId](const FBattleObservedBattler& Candidate)
				{
					return Candidate.BattlerId == BattlerId;
				}))
		{
			const FBattleStatStageChangeResult Result =
				Battler->StatStages.ApplyChange(Stat, Delta);
			check(Result.Outcome == EBattleStatStageChangeOutcome::Applied);
		}
	}

	static void ClearEffectiveness(FBattleSnapshot& Snapshot)
	{
		Snapshot.MoveEffectivenessKnowledge.Reset();
	}

	static void SetObservedBagItemCount(
		FBattleSnapshot& Snapshot,
		const FItemId ItemId,
		const int32 Count)
	{
		for (FBattleObservedTrainer& Trainer : Snapshot.ObservedTrainers)
		{
			if (FBattleBagItemCount* Item = Trainer.Bag.FindByPredicate(
				[ItemId](const FBattleBagItemCount& Candidate)
				{
					return Candidate.ItemId == ItemId;
				}))
			{
				Item->Count = Count;
				return;
			}
		}
	}

};

namespace BattlePresentationAdapterTests
{
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleBagProjectionTest,
		"PokemonSolarus.Battle.Step3.Presentation.ObserverSafeBagProjection",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleBagProjectionTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		const FBattleSnapshot Snapshot =
			MakeSelectingObserverSnapshot(FPresentationScenario());
		const TConstArrayView<FBattleDecisionRequest> Requests =
			Snapshot.GetPendingDecisionRequests();
		if (!TestEqual(TEXT("One local request is projected"), Requests.Num(), 1))
		{
			return false;
		}

		const FPresentationDisplayNameResolver DisplayNames;
		const FPresentationItemDisplayResolver ItemDisplays;
		FBattleBagProjection Projection;
		FString Error;
		TestTrue(TEXT("The observer-safe Bag projection builds"),
			FBattlePresentationAdapter::TryBuildBagProjection(
				Snapshot,
				Requests[0],
				DisplayNames,
				ItemDisplays,
				{},
				Projection,
				Error));
		TestTrue(TEXT("Successful projection has no diagnostic"), Error.IsEmpty());
		TestEqual(TEXT("Exactly one carried item is shown"), Projection.Items.Num(), 1);
		if (Projection.Items.Num() == 1)
		{
			TestEqual(TEXT("The count is projected from observed inventory"),
				Projection.Items[0].Count, 1);
			TestEqual(TEXT("The exact approved description is resolved"),
				Projection.Items[0].Description.ToString(),
				FString(TEXT("Restores a Pokémon's HP by 120 points")));
		}
		TestEqual(TEXT("The two visible local party entries are target cards"),
			Projection.PartyTargets.Num(), 2);
		if (Projection.PartyTargets.Num() == 2)
		{
			TestEqual(TEXT("Targets remain in party-slot order"),
				Projection.PartyTargets[0].PartySlotIndex, 0);
			TestEqual(TEXT("The active target name is display-resolved"),
				Projection.PartyTargets[0].PokemonName.ToString(),
				FString(TEXT("Presentation Pokemon")));
			TestEqual(TEXT("The active target keeps its species sprite identity"),
				Projection.PartyTargets[0].PokemonSpriteId,
				FName(SpeciesName));
		}
		const TArray<FBattlerId> BattleDisplayOrder = {
			MakeNumericId<FBattlerId>(PlayerReserveBattlerValue),
			MakeNumericId<FBattlerId>(PlayerBattlerValue)};
		FBattleBagProjection ReorderedProjection;
		TestTrue(TEXT("The Bag accepts the Pokemon menu battle display order"),
			FBattlePresentationAdapter::TryBuildBagProjection(
				Snapshot, Requests[0], DisplayNames, ItemDisplays,
				BattleDisplayOrder, ReorderedProjection, Error));
		if (ReorderedProjection.PartyTargets.Num() == 2)
		{
			TestEqual(TEXT("The first Bag card follows the supplied display order"),
				ReorderedProjection.PartyTargets[0].NativeBattlerId,
				MakeNumericId<FBattlerId>(PlayerReserveBattlerValue));
			TestEqual(TEXT("Display order does not rewrite party identity"),
				ReorderedProjection.PartyTargets[0].PartySlotIndex, 1);
		}

		FBattleSnapshot ConsumedSnapshot = Snapshot;
		FBattlePresentationAdapterTestFixture::SetObservedBagItemCount(
			ConsumedSnapshot,
			FBattleBagItemRules::GetHyperPotionId(),
			0);
		FBattleBagProjection EmptyProjection;
		TestTrue(TEXT("A consumed zero-count item is omitted from the next Bag projection"),
			FBattlePresentationAdapter::TryBuildBagProjection(
				ConsumedSnapshot,
				Requests[0],
				DisplayNames,
				ItemDisplays,
				{},
				EmptyProjection,
				Error));
		TestTrue(TEXT("A zero-count omission has no diagnostic"), Error.IsEmpty());
		TestTrue(TEXT("The consumed Bag projects as an empty item list"),
			EmptyProjection.Items.IsEmpty());

		FBattleDecisionRequestSpec StaleSpec = CopyRequestSpec(Requests[0]);
		++StaleSpec.StateVersion;
		FBattleBagProjection StaleProjection;
		TestFalse(TEXT("A stale exact request is rejected"),
			FBattlePresentationAdapter::TryBuildBagProjection(
				Snapshot,
				MakeRequest(StaleSpec),
				DisplayNames,
				ItemDisplays,
				{},
				StaleProjection,
				Error));
		TestFalse(TEXT("A rejected projection exposes no partial data"),
			StaleProjection.IsValid());
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattlePresentationUnavailableReasonMatrixTest,
		"PokemonSolarus.UI.Battle.Presentation.Adapter.UnavailableReasonMatrix",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattlePresentationUnavailableReasonMatrixTest::RunTest(
		const FString& Parameters)
	{
		struct FSupportedMapping
		{
			EBattleActionKind ActionKind;
			EBattleOptionUnavailableReason Reason;
			const TCHAR* ExpectedText;
		};
		const FSupportedMapping SupportedMappings[] = {
			{EBattleActionKind::Fight, EBattleOptionUnavailableReason::NoPP,
				TEXT("No moves can be used.")},
			{EBattleActionKind::Fight, EBattleOptionUnavailableReason::NoLegalTarget,
				TEXT("There is no target for a move.")},
			{EBattleActionKind::Bag, EBattleOptionUnavailableReason::NoItemRemaining,
				TEXT("There are no usable items.")},
			{EBattleActionKind::Bag, EBattleOptionUnavailableReason::BagRestricted,
				TEXT("The Bag cannot be used right now.")},
			{EBattleActionKind::Bag, EBattleOptionUnavailableReason::CaptureRestricted,
				TEXT("Pok\u00e9 Balls cannot be used in this battle.")},
			{EBattleActionKind::Bag, EBattleOptionUnavailableReason::NoLegalTarget,
				TEXT("No item can be used right now.")},
			{EBattleActionKind::Switch, EBattleOptionUnavailableReason::Trapped,
				TEXT("This Pok\u00e9mon cannot switch out.")},
			{EBattleActionKind::Switch, EBattleOptionUnavailableReason::SwitchRestricted,
				TEXT("Pok\u00e9mon cannot be switched right now.")},
			{EBattleActionKind::Switch, EBattleOptionUnavailableReason::NoLegalTarget,
				TEXT("You have no Pokemon left!")},
			{EBattleActionKind::Run, EBattleOptionUnavailableReason::RunRestricted,
				TEXT("You cannot run from this battle.")},
			{EBattleActionKind::Bag, EBattleOptionUnavailableReason::RampageLocked,
				TEXT("The Bag cannot be used during a rampage.")},
			{EBattleActionKind::Switch, EBattleOptionUnavailableReason::RampageLocked,
				TEXT("This Pokémon cannot switch out during a rampage.")},
			{EBattleActionKind::Run, EBattleOptionUnavailableReason::RampageLocked,
				TEXT("You cannot run during a rampage.")},
		};

		for (const FSupportedMapping& Mapping : SupportedMappings)
		{
			FText MappedText = FText::FromString(TEXT("Sentinel"));
			const FString Context = FString::Printf(
				TEXT("Action %d reason %d"),
				static_cast<int32>(Mapping.ActionKind),
				static_cast<int32>(Mapping.Reason));
			TestTrue(
				*FString::Printf(TEXT("%s is a supported mapping"), *Context),
				FBattlePresentationAdapterTestFixture::TryMapUnavailableReason(
					Mapping.ActionKind,
					Mapping.Reason,
					MappedText));
			TestEqual(
				*FString::Printf(TEXT("%s maps to its exact localized text"), *Context),
				MappedText.ToString(),
				FString(Mapping.ExpectedText));
		}

		struct FUnsupportedMapping
		{
			EBattleActionKind ActionKind;
			EBattleOptionUnavailableReason Reason;
		};
		const FUnsupportedMapping UnsupportedMappings[] = {
			{EBattleActionKind::Fight, EBattleOptionUnavailableReason::BagRestricted},
			{EBattleActionKind::Bag, EBattleOptionUnavailableReason::Trapped},
			{EBattleActionKind::Switch, EBattleOptionUnavailableReason::NoPP},
			{EBattleActionKind::Run, EBattleOptionUnavailableReason::NoLegalTarget},
			{EBattleActionKind::WildFlee, EBattleOptionUnavailableReason::RunRestricted},
		};

		for (const FUnsupportedMapping& Mapping : UnsupportedMappings)
		{
			FText MappedText = FText::FromString(TEXT("Sentinel"));
			const FString Context = FString::Printf(
				TEXT("Action %d reason %d"),
				static_cast<int32>(Mapping.ActionKind),
				static_cast<int32>(Mapping.Reason));
			TestFalse(
				*FString::Printf(TEXT("%s is rejected without a generic fallback"), *Context),
				FBattlePresentationAdapterTestFixture::TryMapUnavailableReason(
					Mapping.ActionKind,
					Mapping.Reason,
					MappedText));
			TestTrue(
				*FString::Printf(TEXT("%s clears the output text"), *Context),
				MappedText.IsEmpty());
		}
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattlePresentationObserverMappingTest,
		"PokemonSolarus.UI.Battle.Presentation.Adapter.ObserverSafeMapping",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattlePresentationObserverMappingTest::RunTest(const FString& Parameters)
	{
		const FBattleSnapshot Snapshot = MakeSelectingObserverSnapshot(FPresentationScenario());
		FBattleCommandDisplayState DisplayState;
		FString Error;
		TestTrue(
			TEXT("The observer-filtered action request converts"),
			FBattlePresentationAdapter::TryBuildCommandDisplayState(
				Snapshot,
				GetPlayerSlot(),
				DisplayState,
				Error));
		TestTrue(TEXT("Successful conversion clears the error"), Error.IsEmpty());
		TestEqual(
			TEXT("The localized command prompt is supplied"),
			DisplayState.NormalPrompt.ToString(),
			FString(TEXT("Choose a command.")));
		TestTrue(TEXT("Fight is available"), DisplayState.Fight.bAvailable);
		TestTrue(TEXT("Bag is available"), DisplayState.Bag.bAvailable);
		TestTrue(TEXT("Switch maps to the Pokemon command"), DisplayState.Pokemon.bAvailable);
		TestFalse(TEXT("Run is unavailable in a Trainer battle"), DisplayState.Run.bAvailable);
		TestEqual(
			TEXT("Run uses its typed localized reason"),
			DisplayState.Run.UnavailableReason.ToString(),
			FString(TEXT("You cannot run from this battle.")));
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattlePresentationFullHUDMappingTest,
		"PokemonSolarus.UI.Battle.Presentation.Adapter.FullHUDStateAndNameResolution",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattlePresentationFullHUDMappingTest::RunTest(const FString& Parameters)
	{
		FBattleSnapshot Snapshot = MakeSelectingObserverSnapshot(FPresentationScenario());
		FBattlePresentationAdapterTestFixture::ApplyObservedStatStage(
			Snapshot,
			MakeNumericId<FBattlerId>(PlayerBattlerValue),
			EBattleStat::Defense,
			-1);
		FBattlePresentationAdapterTestFixture::ApplyObservedStatStage(
			Snapshot,
			MakeNumericId<FBattlerId>(OpponentBattlerValue),
			EBattleStat::Attack,
			2);
		const FPresentationDisplayNameResolver Resolver;
		FBattleHUDDisplayState DisplayState;
		FString Error;
		TestTrue(
			TEXT("The observer projection builds one complete HUD state"),
			FBattlePresentationAdapter::TryBuildHUDDisplayState(
				Snapshot,
				GetPlayerSlot(),
				Resolver,
				DisplayState,
				Error));
		TestTrue(TEXT("A successful full-state build clears its diagnostic"), Error.IsEmpty());
		TestTrue(TEXT("The complete HUD state validates atomically"), DisplayState.IsValid());
		TestEqual(TEXT("The player level is observer-authoritative"), DisplayState.Player.Level, 50);
		TestEqual(TEXT("The opponent level is observer-authoritative"), DisplayState.Opponent.Level, 50);
		TestEqual(
			TEXT("The player name comes from the required resolver"),
			DisplayState.Player.PokemonName.ToString(),
			FString(TEXT("Presentation Pokemon")));
		TestEqual(TEXT("The player current HP is observer-authoritative"),
			DisplayState.Player.CurrentHP, 100);
		TestEqual(TEXT("The player maximum HP is observer-authoritative"),
			DisplayState.Player.MaxHP, 200);
		TestEqual(
			TEXT("The opponent name comes from the required resolver"),
			DisplayState.Opponent.PokemonName.ToString(),
			FString(TEXT("Presentation Pokemon")));
		TestEqual(TEXT("The opponent current HP is observer-authoritative"),
			DisplayState.Opponent.CurrentHP, 200);
		TestEqual(TEXT("The opponent maximum HP is observer-authoritative"),
			DisplayState.Opponent.MaxHP, 200);
		TestEqual(TEXT("The player's Defense drop is observer-authoritative"),
			DisplayState.PlayerStatStages.Defense, -1);
		TestEqual(TEXT("The opponent's Attack boosts are observer-authoritative"),
			DisplayState.OpponentStatStages.Attack, 2);
		TestTrue(TEXT("The complete state retains Fight availability"),
			DisplayState.Command.Fight.bAvailable);
		TestFalse(TEXT("The complete state retains the Trainer Run restriction"),
			DisplayState.Command.Run.bAvailable);

		DisplayState.Player.PokemonName = FText::FromString(TEXT("Sentinel"));
		DisplayState.Player.CurrentHP = 1;
		const FPresentationDisplayNameResolver MissingResolver(false);
		TestFalse(
			TEXT("An unresolved required species name rejects the entire HUD state"),
			FBattlePresentationAdapter::TryBuildHUDDisplayState(
				Snapshot,
				GetPlayerSlot(),
				MissingResolver,
				DisplayState,
				Error));
		TestFalse(TEXT("A failed full-state build leaves no valid partial state"),
			DisplayState.IsValid());
		TestTrue(TEXT("A failed full-state build clears the prior player name"),
			DisplayState.Player.PokemonName.IsEmpty());
		TestEqual(TEXT("A failed full-state build clears prior HP"),
			DisplayState.Player.CurrentHP, 0);
		TestFalse(TEXT("A resolver failure supplies an explicit diagnostic"), Error.IsEmpty());
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattlePresentationUnavailableMappingTest,
		"PokemonSolarus.UI.Battle.Presentation.Adapter.UnavailableReasons",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattlePresentationUnavailableMappingTest::RunTest(const FString& Parameters)
	{
		FPresentationScenario Scenario;
		Scenario.bHasReserve = false;
		Scenario.bHasUsableItem = false;
		const FBattleSnapshot Snapshot = MakeSelectingObserverSnapshot(Scenario);
		FBattleCommandDisplayState DisplayState;
		FString Error;
		TestTrue(
			TEXT("A complete mix of legal and unavailable commands converts"),
			FBattlePresentationAdapter::TryBuildCommandDisplayState(
				Snapshot,
				GetPlayerSlot(),
				DisplayState,
				Error));
		TestTrue(TEXT("Fight remains available through the core request"), DisplayState.Fight.bAvailable);
		TestFalse(TEXT("An empty Bag is unavailable"), DisplayState.Bag.bAvailable);
		TestEqual(
			TEXT("The Bag reason comes from NoItemRemaining"),
			DisplayState.Bag.UnavailableReason.ToString(),
			FString(TEXT("There are no usable items.")));
		TestFalse(TEXT("No reserve makes Pokemon unavailable"), DisplayState.Pokemon.bAvailable);
		TestEqual(
			TEXT("The switch reason comes from NoLegalTarget"),
			DisplayState.Pokemon.UnavailableReason.ToString(),
			FString(TEXT("You have no Pokemon left!")));
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattlePresentationValidationTest,
		"PokemonSolarus.UI.Battle.Presentation.Adapter.ObserverAndPhaseGuards",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattlePresentationValidationTest::RunTest(const FString& Parameters)
	{
		TUniquePtr<FBattleEngine> Engine = MakePresentationEngine(FPresentationScenario());
		const FBattleSnapshot SetupSnapshot = Engine->GetSnapshotForObserver(
			MakeNumericId<FTrainerId>(PlayerTrainerValue));
		FBattleCommandDisplayState DisplayState;
		DisplayState.NormalPrompt = FText::FromString(TEXT("Sentinel"));
		DisplayState.Fight.bAvailable = true;
		FString Error;
		TestFalse(
			TEXT("A non-selecting observer snapshot is rejected"),
			FBattlePresentationAdapter::TryBuildCommandDisplayState(
				SetupSnapshot,
				GetPlayerSlot(),
				DisplayState,
				Error));
		TestEqual(
			TEXT("The phase rejection is explicit"),
			Error,
			FString(TEXT("Battle snapshot is not awaiting an action selection.")));
		TestTrue(
			TEXT("Failed conversion clears a prior prompt"),
			DisplayState.NormalPrompt.IsEmpty());
		TestFalse(
			TEXT("Failed conversion clears prior availability"),
			DisplayState.Fight.bAvailable);

		FBattleRejection Rejection;
		check(Engine->TryBeginActionDecisionSequence(Rejection));
		const FBattleSnapshot AuthoritySnapshot = Engine->GetSnapshot();
		TestFalse(
			TEXT("A core-authority snapshot is never accepted by presentation"),
			FBattlePresentationAdapter::TryBuildCommandDisplayState(
				AuthoritySnapshot,
				GetPlayerSlot(),
				DisplayState,
				Error));
		TestEqual(
			TEXT("The observer-safety rejection is explicit"),
			Error,
			FString(TEXT("Battle snapshot is not observer-filtered.")));

		const FBattleSnapshot ObserverSnapshot = Engine->GetSnapshotForObserver(
			MakeNumericId<FTrainerId>(PlayerTrainerValue));
		TestFalse(
			TEXT("A different active slot cannot select another request"),
			FBattlePresentationAdapter::TryBuildCommandDisplayState(
				ObserverSnapshot,
				MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Right),
				DisplayState,
				Error));
		TestEqual(
			TEXT("The missing-request rejection is explicit"),
			Error,
			FString(TEXT("No pending decision request matches the acting active slot.")));
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleMoveProjectionCompositionTest,
		"PokemonSolarus.Battle.Step1.Presentation.Adapter.CompleteProjection",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	bool FBattleMoveProjectionCompositionTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		const FBattleSnapshot Snapshot =
			MakeSelectingObserverSnapshot(FPresentationScenario());
		const TConstArrayView<FBattleDecisionRequest> Requests =
			Snapshot.GetPendingDecisionRequests();
		if (!TestEqual(TEXT("One exact player request is available"), Requests.Num(), 1))
		{
			return false;
		}

		const FPresentationMoveDisplayResolver Resolver;
		FBattleMoveSelectorProjection Projection;
		FBattleSelectionError Error;
		if (!TestTrue(TEXT("The complete observer request composes four slots"),
			FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
				Snapshot,
				Requests[0],
				Resolver,
				Projection,
				Error)))
		{
			AddError(Error.Diagnostic);
			return false;
		}
		TestFalse(TEXT("Successful composition exposes no typed error"), Error.IsSet());
		TestEqual(TEXT("The selector projection always has four positions"),
			Projection.Slots.Num(), 4);
		if (Projection.Slots.Num() == 4)
		{
			const FBattleMoveSelectorSlotState& Move = Projection.Slots[0];
			TestEqual(TEXT("The assigned move remains first"),
				Move.Kind, EBattleMoveSelectorSlotKind::Ordinary);
			TestEqual(TEXT("The assigned authored slot remains zero"),
				Move.EquippedSlotIndex, 0);
			TestEqual(TEXT("The displayed current PP is observer-authoritative"),
				Move.PP.CurrentPP, 10);
			TestEqual(TEXT("The displayed maximum PP matches the resolver"),
				Move.PP.MaxPP, 20);
			TestTrue(TEXT("The legal move owns one exact prevalidated decision"),
				Move.bLegal && Move.BoundDecision.IsValid());
			TestEqual(TEXT("Private effectiveness remains typed Unknown"),
				Move.Effectiveness,
				EBattleMoveDisplayEffectiveness::Unknown);
			for (int32 Index = 1; Index < Projection.Slots.Num(); ++Index)
			{
				TestEqual(TEXT("Every unassigned position remains a real blank"),
					Projection.Slots[Index].Kind,
					EBattleMoveSelectorSlotKind::Blank);
			}
		}
		TestTrue(TEXT("The projection retains the exact immutable request"),
			AreBattleDecisionRequestsExactlyEqual(Projection.Request, Requests[0]));
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleAutomaticMoveProjectionCompositionTest,
		"PokemonSolarus.Battle.Step1.Presentation.Adapter.AutomaticTargets",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	bool FBattleAutomaticMoveProjectionCompositionTest::RunTest(
		const FString& Parameters)
	{
		(void)Parameters;
		const EBattleTargetClass AutomaticTargetClasses[] = {
			EBattleTargetClass::FixedOpponentSpreadSet,
			EBattleTargetClass::FixedSpreadSet,
		};

		for (const EBattleTargetClass TargetClass : AutomaticTargetClasses)
		{
			FPresentationScenario Scenario;
			Scenario.MoveTargetClass = TargetClass;
			const FBattleSnapshot Snapshot = MakeSelectingObserverSnapshot(Scenario);
			const TConstArrayView<FBattleDecisionRequest> Requests =
				Snapshot.GetPendingDecisionRequests();
			if (!TestEqual(TEXT("One automatic-target request is available"),
				Requests.Num(), 1))
			{
				return false;
			}

			const FMoveId MoveId = MakeDefinitionId<FMoveId>(MoveName);
			TestTrue(TEXT("The request marks the move as automatically targeted"),
				Requests[0].GetAutomaticallyTargetedMoveIds().Contains(MoveId));
			TestTrue(TEXT("The request retains automatic target candidates"),
				Requests[0].GetLegalMoveTargets().ContainsByPredicate(
					[MoveId](const FBattleMoveTargetOption& Option)
					{
						return Option.MoveId == MoveId;
					}));

			const FPresentationMoveDisplayResolver Resolver;
			FBattleMoveSelectorProjection Projection;
			FBattleSelectionError Error;
			if (!TestTrue(TEXT("Automatic-target move projection succeeds"),
				FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
					Snapshot,
					Requests[0],
					Resolver,
					Projection,
					Error)))
			{
				AddError(Error.Diagnostic);
				return false;
			}

			if (!TestEqual(TEXT("Automatic projection keeps four positions"),
				Projection.Slots.Num(), 4))
			{
				return false;
			}
			const FBattleMoveSelectorSlotState& Move = Projection.Slots[0];
			TestTrue(TEXT("Automatic move owns a prevalidated decision"),
				Move.bLegal && Move.BoundDecision.IsValid());
			TestFalse(TEXT("Automatic decision carries no explicit target"),
				Move.BoundDecision.GetActiveTargetId().IsValid());
			FBattleRejection Rejection;
			TestTrue(TEXT("The immutable request allows the automatic decision"),
				Requests[0].Allows(Move.BoundDecision, Rejection));
		}
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleStatusMoveProjectionTest,
		"PokemonSolarus.Battle.Step1.Presentation.Adapter.StatusMoves",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	bool FBattleStatusMoveProjectionTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		for (const EBattleTargetClass TargetClass : {EBattleTargetClass::Self,
			EBattleTargetClass::SelectedOpponent, EBattleTargetClass::FixedOpponentSpreadSet})
		{
			FPresentationScenario Scenario;
			Scenario.bStatusMove = true;
			Scenario.MoveTargetClass = TargetClass;
			const FBattleSnapshot Snapshot = MakeSelectingObserverSnapshot(Scenario);
			const TConstArrayView<FBattleDecisionRequest> Requests = Snapshot.GetPendingDecisionRequests();
			if (!TestEqual(TEXT("A real status-move request exists"), Requests.Num(), 1)) return false;
			FPresentationMoveDisplayResolver Resolver;
			Resolver.Facts.Category = EBattleMoveCategory::Status;
			Resolver.Facts.Power = 0;
			Resolver.Facts.bAlwaysHits = TargetClass == EBattleTargetClass::Self;
			Resolver.Facts.Accuracy = Resolver.Facts.bAlwaysHits ? 0 : 100;
			FBattleMoveSelectorProjection Projection;
			FBattleSelectionError Error;
			if (!TestTrue(TEXT("A status move composes from real observer facts"),
				FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
					Snapshot, Requests[0], Resolver, Projection, Error)))
			{
				AddError(Error.Diagnostic);
				return false;
			}
			if (!TestEqual(TEXT("Status projection retains all four positions"), Projection.Slots.Num(), 4)) return false;
			const FBattleMoveSelectorSlotState& Slot = Projection.Slots[0];
			TestEqual(TEXT("Status category is preserved"), Slot.Category, EBattleMoveDisplayCategory::Status);
			TestEqual(TEXT("Status power is zero"), Slot.Power, 0);
			TestEqual(TEXT("Status effectiveness comes from the engine"), Slot.Effectiveness,
				EBattleMoveDisplayEffectiveness::NotApplicable);
			FBattleRejection Rejection;
			TestTrue(TEXT("The bound status decision is legal in the exact request"),
				Slot.bLegal && Requests[0].Allows(Slot.BoundDecision, Rejection));
			TestEqual(TEXT("Status moves preserve their observer PP"), Slot.PP.CurrentPP, 10);
			Resolver.Facts.Power = 40;
			TestFalse(TEXT("A status move with damage power fails closed"),
				FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
					Snapshot, Requests[0], Resolver, Projection, Error));
			TestTrue(TEXT("A contradictory status move emits no partial projection"), Projection.Slots.IsEmpty());
		}
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleMoveProjectionMismatchMatrixTest,
		"PokemonSolarus.Battle.Step1.Presentation.Adapter.MismatchMatrixFailsClosed",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	bool FBattleMoveProjectionMismatchMatrixTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		const FBattleSnapshot BaseSnapshot =
			MakeSelectingObserverSnapshot(FPresentationScenario());
		const TConstArrayView<FBattleDecisionRequest> Requests =
			BaseSnapshot.GetPendingDecisionRequests();
		if (!TestEqual(TEXT("One exact player request is available"), Requests.Num(), 1))
		{
			return false;
		}
		const FBattleDecisionRequest BaseRequest = Requests[0];

		auto ExpectFailure = [this](
			const TCHAR* Label,
			const FBattleSnapshot& Snapshot,
			const FBattleDecisionRequest& Request,
			const IBattleMoveDisplayResolver& Resolver)
		{
			FBattleMoveSelectorProjection Projection;
			Projection.Slots.AddDefaulted();
			Projection.Slots[0].PresentationPosition = 99;
			FBattleSelectionError Error;
			const bool bBuilt =
				FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
					Snapshot,
					Request,
					Resolver,
					Projection,
					Error);
			TestFalse(Label, bBuilt);
			TestTrue(
				*FString::Printf(TEXT("%s returns one typed error"), Label),
				Error.IsSet());
			TestEqual(
				*FString::Printf(TEXT("%s exposes no partial slots"), Label),
				Projection.Slots.Num(),
				0);
		};

		{
			FPresentationMoveDisplayResolver Resolver;
			Resolver.CatalogReference = {
				MakeDefinitionId<FDefinitionId>(TEXT("Catalog.UI.Mismatch")), 1};
			ExpectFailure(TEXT("Catalog identity mismatch"),
				BaseSnapshot, BaseRequest, Resolver);
		}
		{
			FBattleDecisionRequestSpec Spec = CopyRequestSpec(BaseRequest);
			++Spec.StateVersion;
			const FPresentationMoveDisplayResolver Resolver;
			ExpectFailure(TEXT("Exact request identity mismatch"),
				BaseSnapshot, MakeRequest(Spec), Resolver);
		}
		{
			FBattleSnapshot Snapshot = BaseSnapshot;
			FBattlePresentationAdapterTestFixture::RemoveActingBattler(
				Snapshot, BaseRequest.GetActingBattlerId());
			const FPresentationMoveDisplayResolver Resolver;
			ExpectFailure(TEXT("Acting battler mismatch"),
				Snapshot, BaseRequest, Resolver);
		}
		{
			FBattleSnapshot Snapshot = BaseSnapshot;
			FBattlePresentationAdapterTestFixture::DisableActingSlot(
				Snapshot, BaseRequest.GetActingSlotId());
			const FPresentationMoveDisplayResolver Resolver;
			ExpectFailure(TEXT("Acting slot mismatch"),
				Snapshot, BaseRequest, Resolver);
		}
		{
			FBattleSnapshot Snapshot = BaseSnapshot;
			FBattlePresentationAdapterTestFixture::SetAssignedMoveSlotIndex(
				Snapshot, BaseRequest.GetActingBattlerId(), 1);
			const FPresentationMoveDisplayResolver Resolver;
			ExpectFailure(TEXT("Authored move-slot mismatch"),
				Snapshot, BaseRequest, Resolver);
		}
		{
			FPresentationMoveDisplayResolver Resolver;
			Resolver.Facts.MoveId =
				MakeDefinitionId<FMoveId>(TEXT("Move.UI.Mismatch"));
			ExpectFailure(TEXT("Resolver Move ID mismatch"),
				BaseSnapshot, BaseRequest, Resolver);
		}
		{
			FBattleSnapshot Snapshot = BaseSnapshot;
			FBattlePresentationAdapterTestFixture::SetAssignedMovePP(
				Snapshot, BaseRequest.GetActingBattlerId(), 21, 20);
			const FPresentationMoveDisplayResolver Resolver;
			ExpectFailure(TEXT("Observed PP bounds mismatch"),
				Snapshot, BaseRequest, Resolver);
		}
		{
			FBattleSnapshot Snapshot = BaseSnapshot;
			const FBattleDecisionRequest UnavailableRequest =
				MakeUnavailableMoveRequest(BaseRequest);
			FBattlePresentationAdapterTestFixture::ReplacePendingRequest(
				Snapshot, UnavailableRequest);
			const FPresentationMoveDisplayResolver Resolver;
			ExpectFailure(TEXT("Unavailable reason and PP mismatch"),
				Snapshot, UnavailableRequest, Resolver);
		}
		{
			FBattleSnapshot Snapshot = BaseSnapshot;
			FBattlePresentationAdapterTestFixture::ClearEffectiveness(Snapshot);
			const FPresentationMoveDisplayResolver Resolver;
			ExpectFailure(TEXT("Effectiveness record mismatch"),
				Snapshot, BaseRequest, Resolver);
		}
		{
			FPresentationMoveDisplayResolver Resolver;
			Resolver.bResolveOrdinary = false;
			ExpectFailure(TEXT("Missing resolver record"),
				BaseSnapshot, BaseRequest, Resolver);
		}
		{
			FPresentationMoveDisplayResolver Resolver;
			Resolver.Facts.Text.ShortDescription = FText::GetEmpty();
			ExpectFailure(TEXT("Incomplete resolver text"),
				BaseSnapshot, BaseRequest, Resolver);
		}
		{
			FPresentationMoveDisplayResolver Resolver;
			Resolver.Facts.bAlwaysHits = true;
			Resolver.Facts.Accuracy = 100;
			ExpectFailure(TEXT("Contradictory accuracy typing"),
				BaseSnapshot, BaseRequest, Resolver);
		}
		return true;
	}

	/** Copies Request with the assigned move made unavailable for Reason. */
	bool TryMakeLockedMoveRequest(
		const FBattleDecisionRequest& Request,
		const EBattleOptionUnavailableReason Reason,
		FBattleDecisionRequest& OutRequest)
	{
		FBattleDecisionRequestSpec Spec = CopyRequestSpec(Request);
		Spec.LegalActionKinds.Remove(EBattleActionKind::Fight);
		Spec.LegalMoveIds.Reset();
		Spec.AutomaticallyTargetedMoveIds.Reset();
		Spec.LegalMoveTargets.Reset();
		FBattleUnavailableDecisionOption Unavailable;
		Unavailable.Kind = EBattleDecisionOptionKind::Move;
		Unavailable.Reason = Reason;
		Unavailable.MoveId = MakeDefinitionId<FMoveId>(MoveName);
		Spec.UnavailableOptions.Add(Unavailable);
		FBattleRejection Rejection;
		return FBattleDecisionRequest::TryCreate(Spec, OutRequest, Rejection);
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleMoveProjectionLockReasonsTest,
		"PokemonSolarus.Battle.Step1.Presentation.Adapter.MoveLockReasons",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	bool FBattleMoveProjectionLockReasonsTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		const FBattleSnapshot BaseSnapshot =
			MakeSelectingObserverSnapshot(FPresentationScenario());
		if (!TestEqual(TEXT("One base request is available"),
			BaseSnapshot.GetPendingDecisionRequests().Num(), 1))
		{
			return false;
		}
		const FBattleDecisionRequest BaseRequest =
			BaseSnapshot.GetPendingDecisionRequests()[0];

		struct FLockReason
		{
			EBattleOptionUnavailableReason Reason;
			EBattleMoveDisplayUnavailableReason Display;
		};
		const FLockReason Reasons[] = {
			{EBattleOptionUnavailableReason::Taunted, EBattleMoveDisplayUnavailableReason::Taunted},
			{EBattleOptionUnavailableReason::Encored, EBattleMoveDisplayUnavailableReason::Encored},
			{EBattleOptionUnavailableReason::Disabled, EBattleMoveDisplayUnavailableReason::Disabled},
			{EBattleOptionUnavailableReason::ChoiceLocked, EBattleMoveDisplayUnavailableReason::ChoiceLocked},
			{EBattleOptionUnavailableReason::RampageLocked, EBattleMoveDisplayUnavailableReason::RampageLocked},
			{EBattleOptionUnavailableReason::GravityBlocked, EBattleMoveDisplayUnavailableReason::GravityBlocked},
		};
		for (const FLockReason& Lock : Reasons)
		{
			const FString Context = FString::Printf(TEXT("Reason %d"), static_cast<int32>(Lock.Reason));
			FBattleDecisionRequest Request;
			if (!TestTrue(*FString::Printf(TEXT("%s request is valid"), *Context),
				TryMakeLockedMoveRequest(BaseRequest, Lock.Reason, Request)))
			{
				continue;
			}
			FBattleSnapshot Snapshot = BaseSnapshot;
			FBattlePresentationAdapterTestFixture::ReplacePendingRequest(Snapshot, Request);
			const FPresentationMoveDisplayResolver Resolver;
			FBattleMoveSelectorProjection Projection;
			FBattleSelectionError Error;
			if (!TestTrue(*FString::Printf(TEXT("%s composes the selector"), *Context),
				FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
					Snapshot, Request, Resolver, Projection, Error)))
			{
				AddError(Error.Diagnostic);
				continue;
			}
			const FBattleMoveSelectorSlotState& Move = Projection.Slots[0];
			TestFalse(*FString::Printf(TEXT("%s greys out the move"), *Context), Move.bLegal);
			TestEqual(*FString::Printf(TEXT("%s keeps its typed reason"), *Context),
				Move.UnavailableReason, Lock.Display);
			TestFalse(*FString::Printf(TEXT("%s has reason text"), *Context),
				Move.UnavailableReasonText.IsEmpty());
		}

		// A rampage keeps its locked move legal even after its first use spent the last PP.
		FBattleDecisionRequestSpec LockedSpec = CopyRequestSpec(BaseRequest);
		LockedSpec.LegalActionKinds.Remove(EBattleActionKind::Run);
		FBattleUnavailableDecisionOption RunLocked;
		RunLocked.Kind = EBattleDecisionOptionKind::Action;
		RunLocked.Reason = EBattleOptionUnavailableReason::RampageLocked;
		RunLocked.ActionKind = EBattleActionKind::Run;
		LockedSpec.UnavailableOptions.RemoveAll(
			[](const FBattleUnavailableDecisionOption& Option)
			{
				return Option.Kind == EBattleDecisionOptionKind::Action
					&& Option.ActionKind == EBattleActionKind::Run;
			});
		LockedSpec.UnavailableOptions.Add(RunLocked);
		FBattleDecisionRequest LockedRequest;
		FBattleRejection Rejection;
		if (!TestTrue(TEXT("The rampage-locked request is valid"),
			FBattleDecisionRequest::TryCreate(LockedSpec, LockedRequest, Rejection)))
		{
			return false;
		}
		for (const bool bLocked : {false, true})
		{
			FBattleSnapshot Snapshot = BaseSnapshot;
			FBattlePresentationAdapterTestFixture::ReplacePendingRequest(
				Snapshot, bLocked ? LockedRequest : BaseRequest);
			FBattlePresentationAdapterTestFixture::SetAssignedMovePP(
				Snapshot, BaseRequest.GetActingBattlerId(), 0, 20);
			const FPresentationMoveDisplayResolver Resolver;
			FBattleMoveSelectorProjection Projection;
			FBattleSelectionError Error;
			const bool bBuilt = FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
				Snapshot, bLocked ? LockedRequest : BaseRequest, Resolver, Projection, Error);
			TestEqual(bLocked
					? TEXT("A rampage-locked move stays legal at 0 PP")
					: TEXT("An ordinary legal move at 0 PP is still rejected"),
				bBuilt, bLocked);
		}
		return true;
	}

}

#endif
