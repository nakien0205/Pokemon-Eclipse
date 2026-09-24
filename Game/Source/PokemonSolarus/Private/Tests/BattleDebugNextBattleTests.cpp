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
#include "UI/BattleDebugMenuSettings.h"
#include "UI/BattleDebugReturnTravelOption.h"
#include "UI/BattleGameMode.h"
#include "UI/BattleNextBattleDebugSubsystem.h"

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
	TestFalse(TEXT("A zero-supported-move species is unavailable"),
		Debug->TryGetEligibleMoves(FName(TEXT("Species.Clefable")), Moves, Error));
	TestTrue(TEXT("Unavailable reason is visible to the widget"), !Error.IsEmpty());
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleDebugNextBattleDesignerAssetTest,
	"PokemonSolarus.Battle.DebugNextBattle.DesignerAsset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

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
	for (const TCHAR* Name : {TEXT("SideBox"), TEXT("MemberBox"), TEXT("SpeciesBox"),
		TEXT("LevelBox"), TEXT("AbilityBox"), TEXT("Move1Box"), TEXT("Move2Box"),
		TEXT("Move3Box"), TEXT("Move4Box"), TEXT("AddButton"),
		TEXT("RemoveButton"), TEXT("ArmButton"), TEXT("StartBattleButton"), TEXT("ClearButton"),
		TEXT("CloseButton"), TEXT("StatusText")})
	{
		TestNotNull(FString::Printf(TEXT("Designer control %s is bound"), Name),
			Preview->GetWidgetFromName(FName(Name)));
	}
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
	for (const TCHAR* Name : {TEXT("SideBox"), TEXT("MemberBox"), TEXT("SpeciesBox"),
		TEXT("AbilityBox"), TEXT("Move1Box"), TEXT("Move2Box"),
		TEXT("Move3Box"), TEXT("Move4Box")})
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
	UTextureRenderTarget2D* Target = Renderer.DrawWidget(Preview->TakeWidget(),
		FVector2D(1280, 800));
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
	return true;
}

#endif
