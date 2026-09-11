#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleMoveDisplayResolver.h"
#include "../Battle/BattleMoveDisplayResolverFactory.h"
#include "BattleOpponentPolicyTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMovePresentationRuntimeTests
{
	using namespace BattleOpponentPolicyTestSupport;

	FBattleSnapshotReference MakeCatalogReference()
	{
		return {
			BattleTest::MakeDefinitionId<FDefinitionId>(TEXT("Catalog.Step1.Presentation")),
			1};
	}

	FBattleMovePresentationText MakeText(const TCHAR* Name, const TCHAR* Description)
	{
		FBattleMovePresentationText Text;
		Text.DisplayName = FText::FromString(Name);
		Text.ShortDescription = FText::FromString(Description);
		return Text;
	}

	TArray<FBattleMovePresentationSourceRecord> MakeRecords(
		const TConstArrayView<FMoveId> MoveIds)
	{
		TArray<FBattleMovePresentationSourceRecord> Records;
		for (const FMoveId MoveId : MoveIds)
		{
			Records.Add({MoveId, MakeText(TEXT("Test Move"), TEXT("Test description."))});
		}
		return Records;
	}

	FBattleDefinitionCatalog MakeSimpleEffectCatalog(
		const FMoveId MoveId, const bool bStatus)
	{
		FBattleDefinitionCatalogInput Input;
		Input.TypeChartEntries = MakeNeutralTypeChart();
		FBattleMoveDefinition Move = MakeMove(MoveId);
		if (bStatus)
		{
			Move.Category = EBattleMoveCategory::Status;
			Move.Power = 0;
			Move.bAlwaysHits = true;
			Move.Accuracy = 0;
			Move.TargetClass = EBattleTargetClass::Self;
			Move.Effects.Reset();
		}
		FBattleMoveEffectDescriptor Stage;
		Stage.Order = bStatus ? 0 : 1;
		Stage.Kind = EBattleMoveEffectKind::ModifyStatStage;
		Stage.Target = bStatus ? EBattleEffectTarget::User : EBattleEffectTarget::ResolvedTarget;
		Stage.Stat = bStatus ? EBattleStat::SpecialAttack : EBattleStat::Defense;
		Stage.MagnitudeNumerator = bStatus ? 2 : -1;
		Stage.ChanceNumerator = bStatus ? 1 : 20;
		Stage.ChanceDenominator = bStatus ? 1 : 100;
		Move.Effects.Add(Stage);
		Input.Moves.Add(Move);
		Input.Abilities.Add({BattleTest::MakeDefinitionId<FAbilityId>(TEXT("Ability.Step1"))});
		Input.SpeciesForms.Add(MakeSpecies(TEXT("Species.Step1.Player")));
		Input.SpeciesForms.Add(MakeSpecies(TEXT("Species.Step1.Opponent")));
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics));
		return Catalog;
	}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleMovePresentationResolverSuccessTest,
	"PokemonSolarus.Battle.Step1.Presentation.ResolverCopiesBoundedFacts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMovePresentationResolverSuccessTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FBattleDefinitionCatalog Catalog = MakeCatalog();
	const FBattleSnapshotReference CatalogReference = MakeCatalogReference();
	const TArray<FMoveId> Required = {
		GetPlayerMoveId(),
		GetOpponentMoveId(0),
		GetOpponentMoveId(1)};
	TArray<FBattleMovePresentationSourceRecord> Records = MakeRecords(Required);
	Records.Append(MakeRecords(TArray<FMoveId>{GetOpponentMoveId(4)}));
	const FBattleMovePresentationText StruggleText =
		MakeText(TEXT("Test Struggle"), TEXT("Test system description."));
	TSharedPtr<const IBattleMoveDisplayResolver> Resolver;
	FBattleSelectionError Error;
	if (!TestTrue(TEXT("Matching catalog and text produce a resolver"),
		TryCreateBattleMoveDisplayResolver(
			Catalog,
			CatalogReference,
			Required,
			Records,
			StruggleText,
			Resolver,
			Error)))
	{
		return false;
	}
	TestTrue(TEXT("The resolver is immutable and present"), Resolver.IsValid());
	TestFalse(TEXT("Successful construction exposes no error"), Error.IsSet());
	const FBattleSnapshotReference ResolvedReference = Resolver->GetCatalogReference();
	TestTrue(TEXT("The exact catalog identity is retained"),
		ResolvedReference.SnapshotId == CatalogReference.SnapshotId
			&& ResolvedReference.SchemaVersion == CatalogReference.SchemaVersion);

	for (const FMoveId MoveId : Required)
	{
		FBattleOrdinaryMoveDisplayFacts Facts;
		TestTrue(TEXT("Every required ordinary move resolves"),
			Resolver->TryResolveOrdinaryMove(MoveId, Facts));
		TestTrue(TEXT("Resolved identity matches the lookup key"), Facts.MoveId == MoveId);
		TestEqual(TEXT("Only the catalog's type is copied"), Facts.Type, EPokemonType::Normal);
		TestEqual(TEXT("Only the catalog's category is copied"), Facts.Category,
			EBattleMoveCategory::Physical);
		TestEqual(TEXT("Power is copied"), Facts.Power, 40);
		TestEqual(TEXT("Base PP is copied"), Facts.BasePP, 20);
		TestEqual(TEXT("Numeric accuracy is copied"), Facts.Accuracy, 100);
		TestFalse(TEXT("The test ordinary move is not AlwaysHits"), Facts.bAlwaysHits);
		TestTrue(TEXT("Copied localized text remains non-empty"), Facts.Text.IsValid());
	}

	FBattleOrdinaryMoveDisplayFacts MissingFacts;
	TestFalse(TEXT("A retained unassigned presentation row is not exposed by the bounded resolver"),
		Resolver->TryResolveOrdinaryMove(GetOpponentMoveId(4), MissingFacts));
	FBattleMovePresentationText ResolvedStruggle;
	TestTrue(TEXT("Separate Struggle text resolves"),
		Resolver->TryResolveStruggle(ResolvedStruggle));
	TestTrue(TEXT("Separate Struggle text remains complete"), ResolvedStruggle.IsValid());
	for (const bool bStatus : {false, true})
	{
		const FMoveId MoveId = GetPlayerMoveId();
		if (!TestTrue(TEXT("Catalog-backed secondary and status effects compose display facts"),
			TryCreateBattleMoveDisplayResolver(MakeSimpleEffectCatalog(MoveId, bStatus),
				CatalogReference, TArray<FMoveId>{MoveId}, MakeRecords(TArray<FMoveId>{MoveId}),
				StruggleText, Resolver, Error))) return false;
		FBattleOrdinaryMoveDisplayFacts Facts;
		TestTrue(TEXT("The simple-effect move resolves without exposing its mechanics"),
			Resolver->TryResolveOrdinaryMove(MoveId, Facts));
		TestEqual(TEXT("The catalog category is retained"), Facts.Category,
			bStatus ? EBattleMoveCategory::Status : EBattleMoveCategory::Physical);
		TestEqual(TEXT("Status power remains zero; damage power is retained"), Facts.Power, bStatus ? 0 : 40);
		TestEqual(TEXT("The simple-effect move keeps its PP"), Facts.BasePP, 20);
		TestEqual(TEXT("Always-hit status accuracy remains typed"), Facts.bAlwaysHits, bStatus);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleMovePresentationResolverFailureTest,
	"PokemonSolarus.Battle.Step1.Presentation.ResolverTypedFailures",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMovePresentationResolverFailureTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FBattleDefinitionCatalog Catalog = MakeCatalog();
	const FBattleSnapshotReference CatalogReference = MakeCatalogReference();
	const FMoveId First = GetOpponentMoveId(0);
	const FMoveId Second = GetOpponentMoveId(1);
	const TArray<FMoveId> Required = {First, Second};
	const FBattleMovePresentationText ValidStruggle =
		MakeText(TEXT("Test Struggle"), TEXT("Test system description."));
	TSharedPtr<const IBattleMoveDisplayResolver> Resolver;
	FBattleSelectionError Error;

	TestFalse(TEXT("A missing required row fails"),
		TryCreateBattleMoveDisplayResolver(
			Catalog,
			CatalogReference,
			Required,
			MakeRecords(TArray<FMoveId>{First}),
			ValidStruggle,
			Resolver,
			Error));
	TestEqual(TEXT("Missing row uses the specific code"), Error.Code,
		EBattleSelectionErrorCode::MissingMovePresentation);
	TestTrue(TEXT("The missing Move ID is retained"), Error.MoveId == Second);
	TestFalse(TEXT("Failure exposes no partial resolver"), Resolver.IsValid());

	TArray<FBattleMovePresentationSourceRecord> EmptyRecords = MakeRecords(Required);
	EmptyRecords[0].Text.ShortDescription = FText::GetEmpty();
	TestFalse(TEXT("Empty localized text fails"),
		TryCreateBattleMoveDisplayResolver(
			Catalog,
			CatalogReference,
			Required,
			EmptyRecords,
			ValidStruggle,
			Resolver,
			Error));
	TestEqual(TEXT("Empty text uses the specific code"), Error.Code,
		EBattleSelectionErrorCode::EmptyMovePresentationText);
	TestTrue(TEXT("The empty-text Move ID is retained"), Error.MoveId == First);

	TestFalse(TEXT("Duplicate assignments fail before presentation joins"),
		TryCreateBattleMoveDisplayResolver(
			Catalog,
			CatalogReference,
			TArray<FMoveId>{First, First},
			MakeRecords(TArray<FMoveId>{First}),
			ValidStruggle,
			Resolver,
			Error));
	TestEqual(TEXT("Duplicate assignment uses the specific code"), Error.Code,
		EBattleSelectionErrorCode::DuplicateAssignedMove);

	FBattleMovePresentationText EmptyStruggle;
	TestFalse(TEXT("Empty separate Struggle text fails"),
		TryCreateBattleMoveDisplayResolver(
			Catalog,
			CatalogReference,
			Required,
			MakeRecords(Required),
			EmptyStruggle,
			Resolver,
			Error));
	TestEqual(TEXT("Empty Struggle text uses the specific code"), Error.Code,
		EBattleSelectionErrorCode::EmptyMovePresentationText);
	TestTrue(TEXT("The system Move ID is retained"),
		Error.MoveId == FBattleBuiltInMoveDefinitions::GetStruggleMoveId());

	return true;
}
}

#endif // WITH_DEV_AUTOMATION_TESTS
