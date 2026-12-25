#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleDataTableRuntimeSource.h"
#include "Battle/BattleDebugNextBattleSelection.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleRuntimeDataTableRows.h"
#include "Battle/BattleSnapshot.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Components/ComboBoxString.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "Tests/AutomationCommon.h"
#include "UI/BattleDebugMenuWidget.h"
#include "UI/BattleDebugPokemonSlotWidget.h"
#include "UI/BattleDebugSearchOptionWidget.h"
#include "UI/BattleDebugMenuSettings.h"
#include "UI/BattleDebugReturnTravelOption.h"
#include "UI/BattleGameMode.h"
#include "UI/BattleNextBattleDebugSubsystem.h"
#include "Widgets/SWindow.h"

class FBattleDebugNextBattleGameModeTestFixture
{
public:
	static void SetAppliedSelection(ABattleGameMode& Mode,
		UBattleNextBattleDebugSubsystem& Debug, const uint64 Revision,
		TUniquePtr<IBattleRuntimeSource>&& Source)
	{
		Mode.PendingDebugSelectionOwner = &Debug;
		Mode.PendingDebugSelectionRevision = Revision;
		Mode.BattleRuntimeSource = MoveTemp(Source);
	}

	static bool Initialize(ABattleGameMode& Mode)
	{
		return Mode.InitializeBattleRuntime();
	}

	static void SimulateDeploymentAndPresentedRequestWithoutHUD(ABattleGameMode& Mode)
	{
		Mode.bInitialPokemonDeploymentComplete = true;
		Mode.bHasPresentedRequest = true;
		Mode.TryConsumeReadyDebugSelection();
	}
};

namespace BattleDebugNextBattleTests
{
	const TCHAR* ScenarioPath =
		TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario");

	FBattleDebugPokemonChoice Dugtrio()
	{
		FBattleDebugPokemonChoice Choice;
		Choice.SpeciesFormId = FName(TEXT("Species.Dugtrio"));
		Choice.Level = 1;
		Choice.AbilityId = FName(TEXT("Ability.ArenaTrap"));
		Choice.MoveSlot1 = FName(TEXT("Move.Scratch"));
		Choice.MoveSlot3 = FName(TEXT("Move.Earthquake"));
		return Choice;
	}

	FBattleDebugPokemonChoice Bulbasaur()
	{
		FBattleDebugPokemonChoice Choice;
		Choice.SpeciesFormId = FName(TEXT("Species.Bulbasaur"));
		Choice.Level = 50;
		Choice.AbilityId = FName(TEXT("Ability.Overgrow"));
		Choice.MoveSlot1 = FName(TEXT("Move.Tackle"));
		return Choice;
	}

	FBattleDebugNextBattleSelection OneEach()
	{
		FBattleDebugNextBattleSelection Selection;
		Selection.Player.Members.Add(Dugtrio());
		Selection.Opponent.Members.Add(Bulbasaur());
		return Selection;
	}

	bool TryGetAuthoredScenario(FBattleRuntimeScenarioTableRow& OutScenario)
	{
		UDataTable* Table = LoadObject<UDataTable>(nullptr, ScenarioPath);
		if (!Table || Table->GetRowStruct() != FBattleRuntimeScenarioTableRow::StaticStruct())
		{
			return false;
		}
		const FBattleRuntimeScenarioTableRow* Row =
			Table->FindRow<FBattleRuntimeScenarioTableRow>(
				FName(TEXT("InitialBattle")), TEXT("Debug next battle test"), false);
		if (!Row)
		{
			return false;
		}
		OutScenario = *Row;
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDebugNextBattleSelectionConversionTest,
	"PokemonSolarus.Battle.DebugNextBattle.SelectionConversion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDebugNextBattleSelectionConversionTest::RunTest(const FString&)
{
	using namespace BattleDebugNextBattleTests;
	FBattleRuntimeScenarioTableRow Scenario;
	if (!TestTrue(TEXT("The authored Battle scenario loads"),
		TryGetAuthoredScenario(Scenario)))
	{
		return false;
	}
	const int32 AuthoredTrainerCount = Scenario.Trainers.Num();
	const FString AuthoredBattleId = Scenario.BattleId;
	FBattleDebugNextBattleSelection Selection = OneEach();
	FString Error;
	if (!TestTrue(TEXT("One-member teams convert"),
		BattleDebugNextBattleSelection::TryApplyToScenario(Selection, Scenario, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Exactly two party entries"), Scenario.PartyEntries.Num(), 2);
	TestEqual(TEXT("One active assignment per side"), Scenario.StartingActive.Num(), 2);
	TestEqual(TEXT("One player obedience input"), Scenario.ObedienceInputs.Num(), 1);
	TestEqual(TEXT("Authored trainer rows are retained"), Scenario.Trainers.Num(), AuthoredTrainerCount);
	TestEqual(TEXT("Authored Battle identity is retained"), Scenario.BattleId, AuthoredBattleId);
	if (Scenario.PartyEntries.Num() != 2 || Scenario.StartingActive.Num() != 2)
	{
		return false;
	}
	const FBattleRuntimePartyEntryTableEntry& Player = Scenario.PartyEntries[0];
	TestEqual(TEXT("Player identity is deterministic"), Player.BattlerId, FString(TEXT("1101")));
	TestEqual(TEXT("Player source identity is deterministic"), Player.SourcePokemonId, FString(TEXT("11001")));
	TestEqual(TEXT("Player species"), Player.SpeciesFormId, FName(TEXT("Species.Dugtrio")));
	TestEqual(TEXT("Level one is legal"), Player.Level, 1);
	TestEqual(TEXT("Hardy nature"), Player.NatureId, FName(TEXT("Nature.Hardy")));
	TestEqual(TEXT("Zero HP IV"), Player.IndividualValues.HP, 0);
	TestEqual(TEXT("Zero Attack EV"), Player.EffortValues.Attack, 0);
	TestFalse(TEXT("Not an egg"), Player.bEgg);
	TestTrue(TEXT("No held item"), Player.OriginalHeldItemId.IsNone()
		&& Player.CurrentHeldItemId.IsNone());
	TestEqual(TEXT("Blank slots are omitted"), Player.Moves.Num(), 2);
	if (Player.Moves.Num() != 2) return false;
	TestEqual(TEXT("First chosen move keeps slot zero"), Player.Moves[0].SlotIndex, 0);
	TestEqual(TEXT("Third chosen move keeps slot two"), Player.Moves[1].SlotIndex, 2);
	TestEqual(TEXT("No PP Ups"), Player.Moves[1].PPUps, 0);
	TestEqual(TEXT("Player active is first member"),
		Scenario.StartingActive[0].BattlerId, Player.BattlerId);
	TestEqual(TEXT("Opponent active is first member"),
		Scenario.StartingActive[1].BattlerId, Scenario.PartyEntries[1].BattlerId);

	FBattleRuntimeScenarioTableRow SixEach;
	if (!TryGetAuthoredScenario(SixEach)) return false;
	for (int32 Index = 1; Index < 6; ++Index)
	{
		Selection.Player.Members.Add(Dugtrio());
		Selection.Opponent.Members.Add(Bulbasaur());
	}
	if (!TestTrue(TEXT("Six-member teams convert"),
		BattleDebugNextBattleSelection::TryApplyToScenario(Selection, SixEach, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Twelve party entries"), SixEach.PartyEntries.Num(), 12);
	TestEqual(TEXT("Six player obedience inputs"), SixEach.ObedienceInputs.Num(), 6);
	TSet<FString> Ids;
	for (const FBattleRuntimePartyEntryTableEntry& Entry : SixEach.PartyEntries)
	{
		Ids.Add(Entry.BattlerId);
	}
	TestEqual(TEXT("Every battler identity is distinct"), Ids.Num(), 12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDebugNextBattleCatalogAndRevisionTest,
	"PokemonSolarus.Battle.DebugNextBattle.CatalogAndRevision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDebugNextBattleCatalogAndRevisionTest::RunTest(const FString&)
{
	using namespace BattleDebugNextBattleTests;
	UGameInstance* Instance = NewObject<UGameInstance>();
	if (!TestNotNull(TEXT("A non-PIE GameInstance is constructed"), Instance)) return false;
	Instance->Init();
	UBattleNextBattleDebugSubsystem* Debug =
		Instance->GetSubsystem<UBattleNextBattleDebugSubsystem>();
	if (!TestNotNull(TEXT("The debug configuration subsystem exists"), Debug))
	{
		Instance->Shutdown();
		return false;
	}
	TArray<FName> Moves;
	FString Error;
	TestTrue(TEXT("Dugtrio has supported USUM moves"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Dugtrio")), Moves, Error));
	TestTrue(TEXT("Earthquake is available independent of selected level"),
		Moves.Contains(FName(TEXT("Move.Earthquake"))));
	TestTrue(TEXT("Psyduck has the newly executable USUM Hydro Pump"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Psyduck")), Moves, Error));
	TestTrue(TEXT("Hydro Pump is available with authored presentation"),
		Moves.Contains(FName(TEXT("Move.HydroPump")))
		&& Debug->GetMoveLabel(FName(TEXT("Move.HydroPump"))) == TEXT("Hydro Pump"));
	const FString AllySwitchReason = TEXT(
		"Ally Switch is unavailable in Single Battle: it needs another active ally to switch places with.");
	for (const FName SpeciesId : {FName(TEXT("Species.Kadabra")), FName(TEXT("Species.Alakazam"))})
	{
		TestTrue(TEXT("Kadabra and Alakazam have presented learned moves"),
			Debug->TryGetEligibleMoves(SpeciesId, Moves, Error));
		TestTrue(TEXT("Kinesis is available with its authored label"),
			Moves.Contains(FName(TEXT("Move.Kinesis")))
			&& Debug->GetMoveLabel(FName(TEXT("Move.Kinesis"))) == TEXT("Kinesis"));
		TestFalse(TEXT("Ally Switch is never offered"),
			Moves.Contains(FName(TEXT("Move.AllySwitch"))));
		FString Summary;
		TestTrue(TEXT("Explicit Single Battle reason is available"),
			Debug->TryGetSpeciesExclusionSummary(SpeciesId, Summary, Error));
		TestEqual(TEXT("Explicit reason is exact"), Summary, AllySwitchReason);
	}
	TestTrue(TEXT("Clefable now has presented Minimize"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Clefable")), Moves, Error)
		&& Moves.Contains(FName(TEXT("Move.Minimize"))));
	TestTrue(TEXT("Ditto now has presented Transform"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Ditto")), Moves, Error)
		&& Moves == TArray<FName>{FName(TEXT("Move.Transform"))});
	TestTrue(TEXT("Ditto offers its hidden Ability"),
		Debug->TryGetRegularAbilities(FName(TEXT("Species.Ditto")), Moves, Error)
		&& Moves.Contains(FName(TEXT("Ability.Imposter"))));
	TestTrue(TEXT("Abra now has presented Teleport"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Abra")), Moves, Error)
		&& Moves == TArray<FName>{FName(TEXT("Move.Teleport"))});
	TestFalse(TEXT("A species without a learnset has no moves"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.NoSuchSpecies")), Moves, Error));
	TestTrue(TEXT("Unavailable reason is visible to the widget"), !Error.IsEmpty());
	TestTrue(TEXT("Squirtle has the approved Rapid Spin presentation"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Squirtle")), Moves, Error)
		&& Moves.Contains(FName(TEXT("Move.RapidSpin")))
		&& Debug->GetMoveLabel(FName(TEXT("Move.RapidSpin"))) == TEXT("Rapid Spin"));
	TestTrue(TEXT("Growlithe has the approved Roar presentation"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Growlithe")), Moves, Error)
		&& Moves.Contains(FName(TEXT("Move.Roar")))
		&& Debug->GetMoveLabel(FName(TEXT("Move.Roar"))) == TEXT("Roar"));
	TestFalse(TEXT("Helping Hand stays unavailable in Singles"),
		Moves.Contains(FName(TEXT("Move.HelpingHand"))));
	TestTrue(TEXT("Clefairy has eligible Singles moves"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Clefairy")), Moves, Error));
	TestFalse(TEXT("Follow Me stays unavailable in Singles"),
		Moves.Contains(FName(TEXT("Move.FollowMe"))));
	FBattleDebugNextBattleSelection Selection = OneEach();
	if (!TestTrue(TEXT("A valid next Battle can be armed"), Debug->TryArm(Selection, Error)))
	{
		AddError(Error);
		Instance->Shutdown();
		return false;
	}
	FBattleDebugNextBattleSelection Snapshot;
	uint64 Revision = 0;
	TestTrue(TEXT("Armed selection can be peeked"), Debug->Peek(Snapshot, Revision));
	Selection.Player.Members[0].MoveSlot3 = FName(TEXT("Move.Flamethrower"));
	TestFalse(TEXT("A non-USUM move is rejected"), Debug->TryArm(Selection, Error));
	uint64 PreservedRevision = 0;
	TestTrue(TEXT("Failed Arm preserves the valid selection"),
		Debug->Peek(Snapshot, PreservedRevision));
	TestEqual(TEXT("Failed Arm leaves revision unchanged"), PreservedRevision, Revision);
	TestEqual(TEXT("Failed Arm leaves the supported move"),
		Snapshot.Player.Members[0].MoveSlot3, FName(TEXT("Move.Earthquake")));
	Selection = OneEach();
	Selection.Player.Members[0].MoveSlot3 = FName(TEXT("Move.AllySwitch"));
	TestFalse(TEXT("Ally Switch cannot be armed directly"), Debug->TryArm(Selection, Error));
	TestEqual(TEXT("Direct rejection shows the explicit reason"), Error, AllySwitchReason);
	TestTrue(TEXT("Rejected exclusion preserves armed choice"), Debug->Peek(Snapshot, PreservedRevision));
	TestEqual(TEXT("Rejected exclusion preserves revision"), PreservedRevision, Revision);
	TestEqual(TEXT("Rejected exclusion preserves equipped move"),
		Snapshot.Player.Members[0].MoveSlot3, FName(TEXT("Move.Earthquake")));
	UDataTable* SavedExclusions = Debug->SingleBattleMoveExclusionsTable;
	Debug->SingleBattleMoveExclusionsTable = nullptr;
	TestFalse(TEXT("Missing exclusion table fails closed"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Dugtrio")), Moves, Error));
	Debug->SingleBattleMoveExclusionsTable = Debug->MovesTable;
	TestFalse(TEXT("Wrong exclusion row type fails closed"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Dugtrio")), Moves, Error));
	Debug->SingleBattleMoveExclusionsTable = SavedExclusions;
	Debug->ReportFailedStartupIfRevision(Revision, TEXT("test startup failure"));
	TestTrue(TEXT("A failed startup explains that the same setup remains armed"),
		Debug->GetLastStartupError().Contains(TEXT("test startup failure")));
	Debug->ReportFailedStartupIfRevision(Revision + 1, TEXT("wrong revision"));
	TestFalse(TEXT("A different revision cannot overwrite the startup error"),
		Debug->GetLastStartupError().Contains(TEXT("wrong revision")));
	TestFalse(TEXT("Wrong revision cannot consume"), Debug->ConsumeIfRevision(Revision + 1));
	TestTrue(TEXT("Applied revision consumes exactly once"), Debug->ConsumeIfRevision(Revision));
	TestTrue(TEXT("A consumed setup clears its stale startup error"),
		Debug->GetLastStartupError().IsEmpty());
	TestFalse(TEXT("Consumed revision cannot consume twice"), Debug->ConsumeIfRevision(Revision));
	TestFalse(TEXT("Consumed setup is no longer armed"), Debug->HasArmedSelection());
	Selection = OneEach();
	Selection.Player.Members[0].MoveSlot3 = Selection.Player.Members[0].MoveSlot1;
	TestFalse(TEXT("Duplicate moves cannot be armed"), Debug->TryArm(Selection, Error));
	Selection = OneEach();
	Selection.Player.Members[0].AbilityId = FName(TEXT("Ability.Levitate"));
	TestFalse(TEXT("An unrelated ability cannot be armed"), Debug->TryArm(Selection, Error));
	Selection = OneEach();
	Selection.Player.Members[0].Level = 101;
	TestFalse(TEXT("A level above 100 cannot be armed"), Debug->TryArm(Selection, Error));
	Selection = OneEach();
	Selection.Player.Members[0].MoveSlot1 = NAME_None;
	Selection.Player.Members[0].MoveSlot3 = NAME_None;
	TestFalse(TEXT("A zero-move member cannot be armed"), Debug->TryArm(Selection, Error));
	Instance->Shutdown();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDebugNextBattleRuntimeSourceTest,
	"PokemonSolarus.Battle.DebugNextBattle.RuntimeSource",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDebugNextBattleRuntimeSourceTest::RunTest(const FString&)
{
	using namespace BattleDebugNextBattleTests;
	const TSoftObjectPtr<UDataTable> ScenarioTable{FSoftObjectPath(ScenarioPath)};
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError Error;
	FBattleDataTableRuntimeSource Override(ScenarioTable, OneEach());
	if (!TestTrue(TEXT("A valid debug setup builds the authoritative engine"),
		Override.TryCreateInitialBattle(Bundle, Error)))
	{
		AddError(Error.Diagnostic);
		return false;
	}
	const FBattleSnapshot Snapshot = Bundle.Engine->GetSnapshot();
	TestEqual(TEXT("Only the selected Pokemon are present"), Snapshot.GetPartyEntries().Num(), 2);
	FBattlerId DugtrioId;
	if (!FBattlerId::TryCreate(1101, DugtrioId)) return false;
	const FBattlePartyEntrySetup* DugtrioEntry = Snapshot.FindBattler(DugtrioId);
	if (TestNotNull(TEXT("The first player Pokemon is available"), DugtrioEntry))
	{
		TestEqual(TEXT("Level-one Dugtrio HP is calculated from fixed zero IV/EV"),
			DugtrioEntry->Stats.MaxHP, 11);
		TestEqual(TEXT("Level-one Dugtrio Attack is calculated"),
			DugtrioEntry->Stats.Attack, 7);
		TestEqual(TEXT("The member has two supported moves"), DugtrioEntry->Moves.Num(), 2);
	}
	FBattleDebugNextBattleSelection FullTeams = OneEach();
	for (int32 Index = 1; Index < 6; ++Index)
	{
		FullTeams.Player.Members.Add(Dugtrio());
		FullTeams.Opponent.Members.Add(Bulbasaur());
	}
	FBattleDataTableRuntimeSource FullSource(ScenarioTable, FullTeams);
	if (!TestTrue(TEXT("Six-member teams create a complete engine"),
		FullSource.TryCreateInitialBattle(Bundle, Error)))
	{
		AddError(Error.Diagnostic);
		return false;
	}
	const FBattleSnapshot FullSnapshot = Bundle.Engine->GetSnapshot();
	TestEqual(TEXT("The complete engine has twelve party members"),
		FullSnapshot.GetPartyEntries().Num(), 12);
	FBattlerId LastPlayerId;
	if (!FBattlerId::TryCreate(1106, LastPlayerId)) return false;
	const FBattlePartyEntrySetup* LastPlayer = FullSnapshot.FindBattler(LastPlayerId);
	if (TestNotNull(TEXT("The sixth player member is available"), LastPlayer))
	{
		TestEqual(TEXT("The sixth member's fixed level-one HP is calculated"),
			LastPlayer->Stats.MaxHP, 11);
	}
	FBattleDataTableRuntimeSource Baseline(ScenarioTable);
	if (TestTrue(TEXT("The following no-selection battle falls back to authored data"),
		Baseline.TryCreateInitialBattle(Bundle, Error)))
	{
		TestEqual(TEXT("Authored scenario has six party entries"),
			Bundle.Engine->GetSnapshot().GetPartyEntries().Num(), 6);
	}
	FBattleDebugNextBattleSelection Invalid = OneEach();
	Invalid.Player.Members[0].MoveSlot1 = NAME_None;
	Invalid.Player.Members[0].MoveSlot3 = NAME_None;
	FBattleDataTableRuntimeSource BadSource(ScenarioTable, Invalid);
	TestFalse(TEXT("Invalid selection cannot publish a partial bundle"),
		BadSource.TryCreateInitialBattle(Bundle, Error));
	TestFalse(TEXT("Failed startup clears its output bundle"), Bundle.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDebugNextBattleGameModeReadinessTest,
	"PokemonSolarus.Battle.DebugNextBattle.GameModeReadiness",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleDebugNextBattleGameModeReadinessTest::RunTest(const FString&)
{
	using namespace BattleDebugNextBattleTests;
	UGameInstance* Instance = NewObject<UGameInstance>();
	if (!TestNotNull(TEXT("The non-PIE GameInstance exists"), Instance)) return false;
	Instance->Init();
	UBattleNextBattleDebugSubsystem* Debug =
		Instance->GetSubsystem<UBattleNextBattleDebugSubsystem>();
	if (!TestNotNull(TEXT("The armed selection owner exists"), Debug))
	{
		Instance->Shutdown();
		return false;
	}
	FString Error;
	const FBattleDebugNextBattleSelection Selection = OneEach();
	if (!TestTrue(TEXT("The selection arms"), Debug->TryArm(Selection, Error)))
	{
		AddError(Error);
		Instance->Shutdown();
		return false;
	}
	FBattleDebugNextBattleSelection Snapshot;
	uint64 Revision = 0;
	Debug->Peek(Snapshot, Revision);
	FTestWorldWrapper World;
	if (!TestTrue(TEXT("A native Game world exists without PIE"),
		World.CreateTestWorld(EWorldType::Game)))
	{
		Instance->Shutdown();
		return false;
	}
	UWorld* NativeWorld = World.GetTestWorld();
	ABattleGameMode* Mode = NativeWorld
		? NativeWorld->SpawnActor<ABattleGameMode>() : nullptr;
	if (!TestNotNull(TEXT("A real GameMode exists"), Mode))
	{
		Instance->Shutdown();
		return false;
	}
	const TSoftObjectPtr<UDataTable> ScenarioTable{FSoftObjectPath(ScenarioPath)};
	FBattleDebugNextBattleGameModeTestFixture::SetAppliedSelection(
		*Mode, *Debug, Revision,
		MakeUnique<FBattleDataTableRuntimeSource>(ScenarioTable, Selection));
	if (!TestTrue(TEXT("The applied selection starts a real Battle runtime"),
		FBattleDebugNextBattleGameModeTestFixture::Initialize(*Mode)))
	{
		Instance->Shutdown();
		return false;
	}
	FBattleDebugNextBattleGameModeTestFixture::SimulateDeploymentAndPresentedRequestWithoutHUD(*Mode);
	uint64 RetainedRevision = 0;
	TestTrue(TEXT("No HUD/controller retains the applied selection"),
		Debug->Peek(Snapshot, RetainedRevision));
	TestEqual(TEXT("Delayed HUD does not advance the revision"), RetainedRevision, Revision);

	FBattleDebugNextBattleSelection Bad = OneEach();
	Bad.Player.Members[0].MoveSlot1 = NAME_None;
	Bad.Player.Members[0].MoveSlot3 = NAME_None;
	ABattleGameMode* FailedMode = NativeWorld->SpawnActor<ABattleGameMode>();
	if (!TestNotNull(TEXT("A second real GameMode exists"), FailedMode))
	{
		Instance->Shutdown();
		return false;
	}
	FBattleDebugNextBattleGameModeTestFixture::SetAppliedSelection(
		*FailedMode, *Debug, Revision,
		MakeUnique<FBattleDataTableRuntimeSource>(ScenarioTable, Bad));
	AddExpectedError(TEXT("The Battle runtime could not initialize"),
		EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("A failed applied setup cannot start a Battle"),
		FBattleDebugNextBattleGameModeTestFixture::Initialize(*FailedMode));
	TestTrue(TEXT("The failed startup reports a reason for the still-armed setup"),
		!Debug->GetLastStartupError().IsEmpty());
	TestTrue(TEXT("A failed startup retains the pending revision"),
		Debug->Peek(Snapshot, RetainedRevision));
	TestEqual(TEXT("Failure does not advance the revision"), RetainedRevision, Revision);
	Instance->Shutdown();
	return true;
}

// Reads widget layout and pixels, so it needs a renderer: Invoke-Validation.ps1 -Rendered.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDebugNextBattleDesignerAssetTest,
	"PokemonSolarus.Battle.DebugNextBattle.DesignerAsset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
		| EAutomationTestFlags::NonNullRHI)

bool FBattleDebugNextBattleDesignerAssetTest::RunTest(const FString&)
{
	UClass* Class = LoadClass<UBattleDebugMenuWidget>(nullptr,
		TEXT("/Game/UI/Debug/WBP_BattleDebugMenu.WBP_BattleDebugMenu_C"));
	if (!TestNotNull(TEXT("The saved editable WBP loads"), Class)) return false;
	UBattleDebugMenuWidget* Preview = NewObject<UBattleDebugMenuWidget>(GetTransientPackage(), Class);
	if (!TestTrue(TEXT("The saved WBP initializes without PIE"), Preview->Initialize()))
	{
		return false;
	}
	for (const TCHAR* Name : {TEXT("SideBox"), TEXT("StartBattleButton"),
		TEXT("SelfVsSelfButton"),
		TEXT("ClearButton"), TEXT("CloseButton"), TEXT("StatusText")})
	{
		TestNotNull(FString::Printf(TEXT("Designer control %s is bound"), Name),
			Preview->GetWidgetFromName(FName(Name)));
	}
	const UButton* PvE = Cast<UButton>(Preview->GetWidgetFromName(TEXT("StartBattleButton")));
	const UButton* SvS = Cast<UButton>(Preview->GetWidgetFromName(TEXT("SelfVsSelfButton")));
	const UTextBlock* PvELabel = PvE ? Cast<UTextBlock>(PvE->GetContent()) : nullptr;
	const UTextBlock* SvSLabel = SvS ? Cast<UTextBlock>(SvS->GetContent()) : nullptr;
	TestTrue(TEXT("The PvE launch label is authored in Designer"),
		PvELabel && PvELabel->GetText().ToString() == TEXT("PvE"));
	TestTrue(TEXT("The SvS launch label is authored in Designer"),
		SvSLabel && SvSLabel->GetText().ToString() == TEXT("SvS"));
	for (int32 Index = 1; Index <= 6; ++Index)
	{
		const FString Name = FString::Printf(TEXT("Slot%d"), Index);
		UBattleDebugPokemonSlotWidget* Panel = Cast<UBattleDebugPokemonSlotWidget>(
			Preview->GetWidgetFromName(FName(*Name)));
		if (!TestNotNull(FString::Printf(TEXT("%s is an editable slot panel"), *Name), Panel))
		{
			continue;
		}
		for (const TCHAR* Control : {TEXT("SlotTitle"), TEXT("SpeciesSprite"),
			TEXT("EmptySpriteText"), TEXT("SpritePreviewOverlay"),
			TEXT("LevelInput"), TEXT("SpeciesSearch"), TEXT("SpeciesArrow"),
			TEXT("AbilitySearch"), TEXT("AbilityArrow"), TEXT("Move1Search"),
			TEXT("Move1Arrow"), TEXT("Move2Search"), TEXT("Move2Arrow"),
			TEXT("Move3Search"), TEXT("Move3Arrow"), TEXT("Move4Search"),
			TEXT("Move4Arrow"), TEXT("SlotOverlay"), TEXT("SearchPopupSize"),
			TEXT("SearchResults"), TEXT("DeleteButton")})
		{
			TestNotNull(FString::Printf(TEXT("%s has %s"), *Name, Control),
				Panel->GetWidgetFromName(FName(Control)));
		}
		TestTrue(FString::Printf(TEXT("%s level is typed, without a slider"), *Name),
			Cast<UEditableTextBox>(Panel->GetWidgetFromName(TEXT("LevelInput"))) != nullptr);
		TestTrue(FString::Printf(TEXT("%s sprite is an image"), *Name),
			Cast<UImage>(Panel->GetWidgetFromName(TEXT("SpeciesSprite"))) != nullptr);
		for (int32 Field = 1; Field <= 6; ++Field)
		{
			TestNotNull(FString::Printf(TEXT("%s combined search field %d"), *Name, Field),
				Panel->GetWidgetFromName(FName(*FString::Printf(TEXT("CombinedSearch%d"), Field))));
		}
	}
	TSharedRef<SWidget> PreviewSlate = Preview->TakeWidget();
	UComboBoxString* TeamBox = Cast<UComboBoxString>(
		Preview->GetWidgetFromName(TEXT("SideBox")));
	if (TestNotNull(TEXT("The Team dropdown is available"), TeamBox))
	{
		TestEqual(TEXT("The Team dropdown has all three sheets"),
			TeamBox->GetOptionCount(), 3);
		TestEqual(TEXT("The Team dropdown selects Player on open"),
			TeamBox->GetSelectedOption(), FString(TEXT("Player")));
		TestEqual(TEXT("The Team dropdown text has contrast"),
			TeamBox->GetForegroundColor().GetSpecifiedColor(), FLinearColor::Black);
	}
	const UTextBlock* CurrentTeam = Cast<UTextBlock>(
		Preview->GetWidgetFromName(TEXT("CurrentTeamText")));
	TestTrue(TEXT("The Team selector has no second visible label"),
		!CurrentTeam || CurrentTeam->GetVisibility() == ESlateVisibility::Collapsed
		|| CurrentTeam->GetText().IsEmpty());
	if (TeamBox)
	{
		TeamBox->SetSelectedOption(TEXT("Opponent Player"));
		TestEqual(TEXT("Choosing Opponent Player updates the Team selection"),
			TeamBox->GetSelectedOption(), FString(TEXT("Opponent Player")));
		TeamBox->SetSelectedOption(TEXT("Opponent AI"));
		TestEqual(TEXT("Choosing Opponent AI updates the Team selection"),
			TeamBox->GetSelectedOption(), FString(TEXT("Opponent AI")));
		TeamBox->SetSelectedOption(TEXT("Player"));
	}
	UGameInstance* CatalogInstance = NewObject<UGameInstance>();
	CatalogInstance->Init();
	UBattleNextBattleDebugSubsystem* Catalog =
		CatalogInstance->GetSubsystem<UBattleNextBattleDebugSubsystem>();
	TArray<FName> SpeciesIds;
	FString CatalogError;
	if (TestNotNull(TEXT("The non-PIE debug catalog exists"), Catalog)
		&& TestTrue(TEXT("The available species list loads"),
			Catalog->TryGetSpeciesIds(SpeciesIds, CatalogError)))
	{
		UBattleDebugPokemonSlotWidget* FirstSlot = Cast<UBattleDebugPokemonSlotWidget>(
			Preview->GetWidgetFromName(TEXT("Slot1")));
		FirstSlot->InitializeSlot(1, Catalog, SpeciesIds);
		UScrollBox* Results = Cast<UScrollBox>(
			FirstSlot->GetWidgetFromName(TEXT("SearchResults")));
		USizeBox* Popup = Cast<USizeBox>(
			FirstSlot->GetWidgetFromName(TEXT("SearchPopupSize")));
		const UEditableTextBox* EmptySearch = Cast<UEditableTextBox>(
			FirstSlot->GetWidgetFromName(TEXT("SpeciesSearch")));
		TestTrue(TEXT("An empty slot shows the search hint"),
			EmptySearch->GetText().IsEmpty());
		UEditableTextBox* SpeciesSearch = Cast<UEditableTextBox>(
			FirstSlot->GetWidgetFromName(TEXT("SpeciesSearch")));
		TSharedRef<SWindow> SearchWindow = SNew(SWindow)
			.ClientSize(FVector2D(1920.f, 1080.f));
		SearchWindow->SetContent(PreviewSlate);
		FSlateApplication::Get().AddWindow(SearchWindow, true);
		const auto PressSearchKey = [](const FKey Key)
		{
			const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
			const bool bHandled = FSlateApplication::Get().ProcessKeyDownEvent(Event);
			FSlateApplication::Get().ProcessKeyUpEvent(Event);
			return bHandled;
		};
		FSlateApplication::Get().Tick();
		TestTrue(TEXT("The search field has layout geometry before typing"),
			SpeciesSearch->GetCachedGeometry().GetLocalSize().X > 0.f);
		SpeciesSearch->SetKeyboardFocus();
		TestTrue(TEXT("The search field can keep keyboard focus"),
			SpeciesSearch->HasKeyboardFocus());
		SpeciesSearch->SetText(FText::FromString(TEXT("char")));
		SpeciesSearch->OnTextChanged.Broadcast(SpeciesSearch->GetText());
		TestEqual(TEXT("Typing opens the filtered species choices"),
			Popup->GetVisibility(), ESlateVisibility::Visible);
		TestTrue(TEXT("The live results are positioned below the field"),
			Popup->GetRenderTransform().Translation.X > 0.f
			&& Popup->GetRenderTransform().Translation.Y > 0.f);
		TestTrue(TEXT("The open dropdown does not steal typing focus"),
			SpeciesSearch->HasKeyboardFocus());
		bool bShowsCharizard = false;
		bool bShowsChimchar = false;
		UBattleDebugSearchOptionWidget* CharizardRow = nullptr;
		for (int32 Option = 0; Option < Results->GetChildrenCount(); ++Option)
		{
			UBattleDebugSearchOptionWidget* Row =
				Cast<UBattleDebugSearchOptionWidget>(Results->GetChildAt(Option));
			UTextBlock* Label = Row
				? Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("OptionLabel"))) : nullptr;
			if (!Label) continue;
			if (Label->GetText().ToString().StartsWith(TEXT("Charizard")))
			{
				bShowsCharizard = true;
				CharizardRow = Row;
			}
			bShowsChimchar |= Label->GetText().ToString().Contains(TEXT("Chimchar"));
		}
		TestTrue(TEXT("Prefix search includes Charizard"), bShowsCharizard);
		TestFalse(TEXT("Prefix search excludes Chimchar"), bShowsChimchar);
		FWidgetRenderer SearchRenderer(false);
		UTextureRenderTarget2D* SearchTarget = SearchRenderer.DrawWidget(
			PreviewSlate, FVector2D(1920, 1080));
		if (TestNotNull(TEXT("The live search preview renders"), SearchTarget))
		{
			FlushRenderingCommands();
			FImage SearchPixels;
			if (TestTrue(TEXT("The live search pixels can be read"),
				FImageUtils::GetRenderTargetImage(SearchTarget, SearchPixels)))
			{
				SearchPixels.GammaSpace = EGammaSpace::Linear;
				FImage SearchPng;
				SearchPixels.CopyTo(SearchPng, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
				TestTrue(TEXT("The live search preview is saved"),
					FImageUtils::SaveImageByExtension(
						*(FPaths::ProjectSavedDir()
							/ TEXT("Automation/DebugNextBattleLiveSearch.png")), SearchPng));
			}
		}
		if (CharizardRow)
		{
			FSlateApplication::Get().Tick();
			UButton* OptionButton = Cast<UButton>(
				CharizardRow->GetWidgetFromName(TEXT("OptionButton")));
			if (TestNotNull(TEXT("The filtered result has a clickable button"),
				OptionButton))
			{
				const FGeometry& ButtonGeometry = OptionButton->GetCachedGeometry();
				TestTrue(TEXT("The result button has on-screen geometry"),
					ButtonGeometry.GetLocalSize().X > 0.f
					&& ButtonGeometry.GetLocalSize().Y > 0.f);
				const FVector2D ClickAt = ButtonGeometry.LocalToAbsolute(
					ButtonGeometry.GetLocalSize() * 0.5f);
				const FModifierKeysState Modifiers;
				const TSet<FKey> NoButtons;
				FSlateApplication::Get().ProcessMouseMoveEvent(FPointerEvent(
					0, ClickAt, ClickAt, NoButtons, EKeys::Invalid, 0.f, Modifiers));
				TSet<FKey> PressedButtons;
				PressedButtons.Add(EKeys::LeftMouseButton);
				FSlateApplication::Get().ProcessMouseButtonDownEvent(
					SearchWindow->GetNativeWindow(), FPointerEvent(
						0, ClickAt, ClickAt, PressedButtons,
						EKeys::LeftMouseButton, 0.f, Modifiers));
				FSlateApplication::Get().Tick();
				TestEqual(TEXT("The dropdown stays open through result mouse-down"),
					Popup->GetVisibility(), ESlateVisibility::Visible);
				FSlateApplication::Get().ProcessMouseButtonUpEvent(FPointerEvent(
					0, ClickAt, ClickAt, NoButtons,
					EKeys::LeftMouseButton, 0.f, Modifiers));
			}
			TestEqual(TEXT("Selecting a filtered result sets the species"),
				FirstSlot->GetChoice().SpeciesFormId,
				FName(TEXT("Species.Charizard")));
			TestTrue(TEXT("After selection the field accepts another search"),
				SpeciesSearch->HasKeyboardFocus());
			SpeciesSearch->SetText(FText::FromString(TEXT("ch")));
			SpeciesSearch->OnTextChanged.Broadcast(SpeciesSearch->GetText());
			FSlateApplication::Get().Tick();
			const FName SecondFilteredSpecies =
				CastChecked<UBattleDebugSearchOptionWidget>(Results->GetChildAt(1))
					->GetOptionId();
			TestTrue(TEXT("Down selects the first filtered species"),
				PressSearchKey(EKeys::Down));
			TestTrue(TEXT("The keyboard-highlighted row differs from the next row"),
				CastChecked<UButton>(CastChecked<UBattleDebugSearchOptionWidget>(
					Results->GetChildAt(0))->GetWidgetFromName(
					TEXT("OptionButton")))->GetBackgroundColor()
				!= CastChecked<UButton>(CastChecked<UBattleDebugSearchOptionWidget>(
					Results->GetChildAt(1))->GetWidgetFromName(
					TEXT("OptionButton")))->GetBackgroundColor());
			if (UTextureRenderTarget2D* HighlightTarget = SearchRenderer.DrawWidget(
				PreviewSlate, FVector2D(1920, 1080)))
			{
				FlushRenderingCommands();
				FImage HighlightPixels;
				if (FImageUtils::GetRenderTargetImage(HighlightTarget, HighlightPixels))
				{
					HighlightPixels.GammaSpace = EGammaSpace::Linear;
					FImage HighlightPng;
					HighlightPixels.CopyTo(HighlightPng,
						ERawImageFormat::BGRA8, EGammaSpace::sRGB);
					TestTrue(TEXT("The keyboard highlight preview is saved"),
						FImageUtils::SaveImageByExtension(
							*(FPaths::ProjectSavedDir()
								/ TEXT("Automation/DebugNextBattleKeyboardHighlight.png")),
							HighlightPng));
				}
			}
			TestTrue(TEXT("Down moves to the next filtered species"),
				PressSearchKey(EKeys::Down));
			TestTrue(TEXT("Keyboard navigation keeps the text field focused"),
				SpeciesSearch->HasKeyboardFocus());
			TestTrue(TEXT("Enter accepts the highlighted species"),
				PressSearchKey(EKeys::Enter));
			TestEqual(TEXT("Two Down presses chose the second visible species"),
				FirstSlot->GetChoice().SpeciesFormId,
				SecondFilteredSpecies);
			SpeciesSearch->SetText(FText::FromString(TEXT("ch")));
			SpeciesSearch->OnTextChanged.Broadcast(SpeciesSearch->GetText());
			const FName LastFilteredSpecies =
				CastChecked<UBattleDebugSearchOptionWidget>(
					Results->GetChildAt(Results->GetChildrenCount() - 1))->GetOptionId();
			TestTrue(TEXT("Up selects the last filtered species"),
				PressSearchKey(EKeys::Up));
			TestTrue(TEXT("Down wraps from the last result to the first"),
				PressSearchKey(EKeys::Down));
			TestTrue(TEXT("The first result is highlighted after wrapping Down"),
				CastChecked<UButton>(CastChecked<UBattleDebugSearchOptionWidget>(
					Results->GetChildAt(0))->GetWidgetFromName(
					TEXT("OptionButton")))->GetBackgroundColor()
				!= CastChecked<UButton>(CastChecked<UBattleDebugSearchOptionWidget>(
					Results->GetChildAt(Results->GetChildrenCount() - 1))
					->GetWidgetFromName(TEXT("OptionButton")))->GetBackgroundColor());
			TestTrue(TEXT("Up wraps from the first result to the last"),
				PressSearchKey(EKeys::Up));
			TestTrue(TEXT("Enter accepts the Up-highlighted species"),
				PressSearchKey(EKeys::Enter));
			TestEqual(TEXT("Up from no highlight chose the last visible species"),
				FirstSlot->GetChoice().SpeciesFormId,
				LastFilteredSpecies);
			SpeciesSearch->SetText(FText::FromString(TEXT("pika")));
			SpeciesSearch->OnTextChanged.Broadcast(SpeciesSearch->GetText());
			TestTrue(TEXT("Typing again reopens the filtered list"),
				Results->GetChildrenCount() > 0
				&& Popup->GetVisibility() == ESlateVisibility::Visible);
			SpeciesSearch->SetText(FText::FromString(TEXT("zzzz-not-a-species")));
			SpeciesSearch->OnTextChanged.Broadcast(SpeciesSearch->GetText());
			TestEqual(TEXT("No prefix matches closes the empty results list"),
				Popup->GetVisibility(), ESlateVisibility::Collapsed);
		}
		CastChecked<UButton>(FirstSlot->GetWidgetFromName(TEXT("SpeciesArrow")))
			->OnClicked.Broadcast();
		TestEqual(TEXT("The arrow lists every species for scrolling"),
			Results->GetChildrenCount(), SpeciesIds.Num());
		for (int32 Step = 0; Step < 18; ++Step)
		{
			PressSearchKey(EKeys::Down);
		}
		FSlateApplication::Get().Tick();
		TestTrue(TEXT("Keyboard navigation scrolls a long species list"),
			Results->GetScrollOffset() > 0.f);
		FBattleDebugPokemonChoice Dugtrio;
		Dugtrio.SpeciesFormId = FName(TEXT("Species.Dugtrio"));
		FirstSlot->SetChoice(Dugtrio);
		CastChecked<UButton>(FirstSlot->GetWidgetFromName(TEXT("SpeciesArrow")))
			->OnClicked.Broadcast();
		TestEqual(TEXT("Opening a selected species restores the full list"),
			Results->GetChildrenCount(), SpeciesIds.Num());
		TArray<FName> Abilities;
		TArray<FName> Moves;
		Catalog->TryGetRegularAbilities(Dugtrio.SpeciesFormId, Abilities, CatalogError);
		Catalog->TryGetEligibleMoves(Dugtrio.SpeciesFormId, Moves, CatalogError);
		CastChecked<UButton>(FirstSlot->GetWidgetFromName(TEXT("AbilityArrow")))
			->OnClicked.Broadcast();
		TestEqual(TEXT("Ability list contains all regular abilities"),
			Results->GetChildrenCount(), Abilities.Num());
		if (Abilities.Num() > 0 && Results->GetChildrenCount() > 0)
		{
			UBattleDebugSearchOptionWidget* FirstAbility =
				CastChecked<UBattleDebugSearchOptionWidget>(Results->GetChildAt(0));
			UTextBlock* AbilityLabel = CastChecked<UTextBlock>(
				FirstAbility->GetWidgetFromName(TEXT("OptionLabel")));
			UEditableTextBox* AbilitySearch = CastChecked<UEditableTextBox>(
				FirstSlot->GetWidgetFromName(TEXT("AbilitySearch")));
			AbilitySearch->SetText(FText::FromString(AbilityLabel->GetText().ToString().Left(3)));
			AbilitySearch->OnTextChanged.Broadcast(AbilitySearch->GetText());
			TestTrue(TEXT("Typing filters the live ability list"),
				Results->GetChildrenCount() > 0 && Results->GetChildrenCount() <= Abilities.Num()
				&& Popup->GetVisibility() == ESlateVisibility::Visible);
			const FName FirstFilteredAbility =
				CastChecked<UBattleDebugSearchOptionWidget>(Results->GetChildAt(0))
					->GetOptionId();
			TestTrue(TEXT("Down navigates ability choices"), PressSearchKey(EKeys::Down));
			TestTrue(TEXT("Enter selects a filtered ability"), PressSearchKey(EKeys::Enter));
			TestEqual(TEXT("Keyboard selection updates the ability"),
				FirstSlot->GetChoice().AbilityId, FirstFilteredAbility);
		}
		CastChecked<UButton>(FirstSlot->GetWidgetFromName(TEXT("Move1Arrow")))
			->OnClicked.Broadcast();
		TestEqual(TEXT("Move list contains all eligible moves and blank"),
			Results->GetChildrenCount(), Moves.Num() + 1);
		if (Moves.Num() > 0 && Results->GetChildrenCount() > 1)
		{
			UBattleDebugSearchOptionWidget* FirstMove =
				CastChecked<UBattleDebugSearchOptionWidget>(Results->GetChildAt(1));
			UTextBlock* MoveLabel = CastChecked<UTextBlock>(
				FirstMove->GetWidgetFromName(TEXT("OptionLabel")));
			UEditableTextBox* MoveSearch = CastChecked<UEditableTextBox>(
				FirstSlot->GetWidgetFromName(TEXT("Move1Search")));
			MoveSearch->SetText(FText::FromString(MoveLabel->GetText().ToString().Left(3)));
			MoveSearch->OnTextChanged.Broadcast(MoveSearch->GetText());
			TestTrue(TEXT("Typing filters the live move list"),
				Results->GetChildrenCount() > 0 && Results->GetChildrenCount() <= Moves.Num()
				&& Popup->GetVisibility() == ESlateVisibility::Visible);
			const FName FirstFilteredMove =
				CastChecked<UBattleDebugSearchOptionWidget>(Results->GetChildAt(0))
					->GetOptionId();
			TestTrue(TEXT("Down navigates move choices"), PressSearchKey(EKeys::Down));
			TestTrue(TEXT("Enter selects a filtered move"), PressSearchKey(EKeys::Enter));
			TestEqual(TEXT("Keyboard selection updates the move"),
				FirstSlot->GetChoice().MoveSlot1, FirstFilteredMove);
		}
		SearchWindow->RequestDestroyWindow();
		FirstSlot->SetChoice(Dugtrio);
		TestEqual(TEXT("A species without an icon leaves its sprite image hidden"),
			Cast<UImage>(FirstSlot->GetWidgetFromName(TEXT("SpeciesSprite")))
				->GetVisibility(), ESlateVisibility::Collapsed);
		UBattleDebugPokemonSlotWidget* SecondSlot = Cast<UBattleDebugPokemonSlotWidget>(
			Preview->GetWidgetFromName(TEXT("Slot2")));
		FBattleDebugPokemonChoice Pikachu;
		Pikachu.SpeciesFormId = FName(TEXT("Species.Pikachu"));
		SecondSlot->SetChoice(Pikachu);
		TestEqual(TEXT("A species with an icon shows it inside the fixed frame"),
			Cast<UImage>(SecondSlot->GetWidgetFromName(TEXT("SpeciesSprite")))
				->GetVisibility(), ESlateVisibility::HitTestInvisible);
	}
	CatalogInstance->Shutdown();
	const UBattleDebugMenuSettings* Settings = GetDefault<UBattleDebugMenuSettings>();
	TestTrue(TEXT("Start Battle has an editable destination map"),
		Settings && Settings->BattleMap.ToSoftObjectPath().IsValid());
	TestTrue(TEXT("Completed debug Battles have an editable return map"),
		Settings && Settings->ReturnMap.ToSoftObjectPath().IsValid());
	if (Settings)
	{
		TestTrue(TEXT("The default return map exists on disk"),
			FPackageName::DoesPackageExist(
				Settings->ReturnMap.ToSoftObjectPath().GetLongPackageName()));
	}
	TestTrue(TEXT("A debug launch marker is recognized after map travel"),
		UGameplayStatics::HasOption(
			FString::Printf(TEXT("?%s"), BattleDebugReturnTravelOption::Value),
			BattleDebugReturnTravelOption::Key));
	TestFalse(TEXT("An ordinary map launch has no debug return marker"),
		UGameplayStatics::HasOption(TEXT(""), BattleDebugReturnTravelOption::Key));
	const FString DebugOptions = FString::Printf(
		TEXT("?%s"), BattleDebugReturnTravelOption::Value);
	TestTrue(TEXT("A debug Victory offers return"),
		BattleDebugReturnTravelOption::ShouldOfferReturn(
			EBattleOutcome::Victory, DebugOptions));
	TestTrue(TEXT("A debug Defeat offers return"),
		BattleDebugReturnTravelOption::ShouldOfferReturn(
			EBattleOutcome::Defeat, DebugOptions));
	TestFalse(TEXT("A debug Escape does not offer return"),
		BattleDebugReturnTravelOption::ShouldOfferReturn(
			EBattleOutcome::Escape, DebugOptions));
	TestFalse(TEXT("An ordinary Victory does not offer return"),
		BattleDebugReturnTravelOption::ShouldOfferReturn(
			EBattleOutcome::Victory, TEXT("")));
	for (const TCHAR* Name : {TEXT("SideBox")})
	{
		const UComboBoxString* Combo = Cast<UComboBoxString>(
			Preview->GetWidgetFromName(FName(Name)));
		if (!TestNotNull(FString::Printf(TEXT("Dropdown %s exists"), Name), Combo))
		{
			continue;
		}
		TestEqual(FString::Printf(TEXT("Dropdown %s has white popup background"), Name),
			Combo->GetWidgetStyle().ComboButtonStyle.MenuBorderBrush.TintColor.GetSpecifiedColor(),
			FLinearColor::White);
		TestEqual(FString::Printf(TEXT("Dropdown %s has white even rows"), Name),
			Combo->GetItemStyle().EvenRowBackgroundBrush.TintColor.GetSpecifiedColor(),
			FLinearColor::White);
		TestEqual(FString::Printf(TEXT("Dropdown %s has white odd rows"), Name),
			Combo->GetItemStyle().OddRowBackgroundBrush.TintColor.GetSpecifiedColor(),
			FLinearColor::White);
	}
	FWidgetRenderer Renderer(false);
	UTextureRenderTarget2D* Target = Renderer.DrawWidget(PreviewSlate,
		FVector2D(1920, 1080));
	if (!TestNotNull(TEXT("A non-PIE WBP preview renders"), Target)) return false;
	FlushRenderingCommands();
	FImage Pixels;
	if (!TestTrue(TEXT("The preview pixels can be read"),
		FImageUtils::GetRenderTargetImage(Target, Pixels)))
	{
		return false;
	}
	Pixels.GammaSpace = EGammaSpace::Linear;
	FImage PngPixels;
	Pixels.CopyTo(PngPixels, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	const FString Path = FPaths::ProjectSavedDir()
		/ TEXT("Automation/DebugNextBattleWBP.png");
	TestTrue(TEXT("The non-PIE preview is saved"),
		FImageUtils::SaveImageByExtension(*Path, PngPixels));
	if (TeamBox)
	{
		const TCHAR* Options[] = {TEXT("Opponent AI"), TEXT("Opponent Player")};
		const TCHAR* Filenames[] = {
			TEXT("DebugNextBattleWBP-OpponentAI.png"),
			TEXT("DebugNextBattleWBP-OpponentPlayer.png")};
		for (int32 Index = 0; Index < 2; ++Index)
		{
			TeamBox->SetSelectedOption(Options[Index]);
			FSlateApplication::Get().Tick();
			UTextureRenderTarget2D* OpponentTarget = Renderer.DrawWidget(
				PreviewSlate, FVector2D(1920, 1080));
			if (!TestNotNull(TEXT("The opponent sheet preview renders"), OpponentTarget))
			{
				return false;
			}
			FlushRenderingCommands();
			FImage OpponentPixels;
			if (!TestTrue(TEXT("The opponent preview pixels can be read"),
				FImageUtils::GetRenderTargetImage(OpponentTarget, OpponentPixels)))
			{
				return false;
			}
			OpponentPixels.GammaSpace = EGammaSpace::Linear;
			FImage OpponentPng;
			OpponentPixels.CopyTo(OpponentPng, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
			TestTrue(TEXT("The opponent sheet preview is saved"),
				FImageUtils::SaveImageByExtension(
					*(FPaths::ProjectSavedDir() / TEXT("Automation") / Filenames[Index]),
					OpponentPng));
		}
	}
	return true;
}

#endif
