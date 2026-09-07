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

	FBattleDefinitionCatalog MakeUnsupportedEffectCatalog(
		const FMoveId MoveId)
	{
		FBattleDefinitionCatalogInput Input;
		Input.TypeChartEntries = MakeNeutralTypeChart();
		FBattleMoveDefinition Move = MakeMove(MoveId);
		Move.Category = EBattleMoveCategory::Status;
		Move.Power = 0;
		Move.bAlwaysHits = true;
		Move.Accuracy = 0;
		Move.BasePP = 5;
		Move.TargetClass = EBattleTargetClass::Self;
		Move.Effects.Reset();
		FBattleMoveEffectDescriptor Heal;
		Heal.Order = 0;
		Heal.Kind = EBattleMoveEffectKind::Heal;
		Heal.Target = EBattleEffectTarget::User;
		Heal.MagnitudeNumerator = 1;
		Heal.MagnitudeDenominator = 2;
		Heal.Flags = EBattleMoveEffectFlags::MinimumOne;
		Move.Effects.Add(Heal);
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
	const TArray<FBattleMovePresentationSourceRecord> Records = MakeRecords(Required);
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
	TestFalse(TEXT("An unrequested catalog move is not exposed"),
		Resolver->TryResolveOrdinaryMove(GetOpponentMoveId(4), MissingFacts));
	FBattleMovePresentationText ResolvedStruggle;
	TestTrue(TEXT("Separate Struggle text resolves"),
		Resolver->TryResolveStruggle(ResolvedStruggle));
	TestTrue(TEXT("Separate Struggle text remains complete"), ResolvedStruggle.IsValid());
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

	TestFalse(TEXT("A valid nondamaging catalog move is outside Step 1"),
		TryCreateBattleMoveDisplayResolver(
			MakeUnsupportedEffectCatalog(First),
			CatalogReference,
			TArray<FMoveId>{First},
			MakeRecords(TArray<FMoveId>{First}),
			ValidStruggle,
			Resolver,
			Error));
	TestEqual(TEXT("Unsupported effect shape uses the specific code"),
		Error.Code,
		EBattleSelectionErrorCode::UnsupportedMoveEffect);
	TestTrue(TEXT("Unsupported effect failure retains the Move ID"),
		Error.MoveId == First);
	return true;
}
}

#endif // WITH_DEV_AUTOMATION_TESTS
