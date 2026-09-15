#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattlePokemonTransitionCoordinator.h"

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

class FBattlePokemonTransitionCoordinatorTestFixture
{
public:
	static void ReportReadable(FBattlePokemonTransitionCoordinator& Coordinator)
	{
		Coordinator.HandleLineReadable(Coordinator.ActiveHUDLineSerial);
	}

	static void RequestSkip(FBattlePokemonTransitionCoordinator& Coordinator)
	{
		Coordinator.HandleSkipRequested(Coordinator.ActiveHUDLineSerial);
	}

	static void RequestStaleSkip(FBattlePokemonTransitionCoordinator& Coordinator)
	{
		Coordinator.HandleSkipRequested(Coordinator.ActiveHUDLineSerial + 1);
	}

	static EBattlePokemonTransitionPhase GetPhase(
		const FBattlePokemonTransitionCoordinator& Coordinator)
	{
		return Coordinator.Phase;
	}

	static int32 GetCurrentLegIndex(
		const FBattlePokemonTransitionCoordinator& Coordinator)
	{
		return Coordinator.CurrentLegIndex;
	}

	static bool IsReadable(const FBattlePokemonTransitionCoordinator& Coordinator)
	{
		return Coordinator.bActiveLineReadable;
	}

	static float GetReadableFallback(
		const FBattlePokemonTransitionCoordinator& Coordinator)
	{
		return Coordinator.GetReadableFallbackSeconds();
	}

	static float GetCheckpointHold(
		const FBattlePokemonTransitionCoordinator& Coordinator)
	{
		return Coordinator.GetCheckpointHoldSeconds();
	}
};

namespace BattlePokemonTransitionCoordinatorTests
{
	FSpeciesFormId MakeSpecies(const TCHAR* Name)
	{
		FSpeciesFormId Result;
		check(FSpeciesFormId::TryCreate(FName(Name), Result));
		return Result;
	}

	FBattlePokemonTransitionTimingPolicy MakeTiming()
	{
		FBattlePokemonTransitionTimingPolicy Timing;
		Timing.MessageReadableFallbackSeconds = 1.0f;
		Timing.NormalCheckpointHoldSeconds = 1.0f;
		Timing.NormalPhaseTimeoutSeconds = 4.0f;
		Timing.AnimationsOffReadableHoldSeconds = 0.2f;
		Timing.AnimationsOffCheckpointHoldSeconds = 0.1f;
		return Timing;
	}

	FBattlePokemonTransitionRequest MakeVoluntaryRequest()
	{
		FBattlePokemonTransitionRequest Request;
		FBattlePokemonTransitionLeg& Leg = Request.Legs.AddDefaulted_GetRef();
		Leg.Side = EBattleSide::Player;
		Leg.IncomingSpeciesFormId = MakeSpecies(TEXT("Species.Blastoise"));
		Leg.RecallText = FText::FromString(TEXT("Come back, Charizard!"));
		Leg.SendOutText = FText::FromString(TEXT("Go! Blastoise!"));
		Leg.bIncludeRecall = true;
		return Request;
	}

	FBattlePokemonTransitionRequest MakeInitialRequest()
	{
		FBattlePokemonTransitionRequest Request;
		Request.bInitialDeployment = true;
		FBattlePokemonTransitionLeg& Opponent = Request.Legs.AddDefaulted_GetRef();
		Opponent.Side = EBattleSide::Opponent;
		Opponent.IncomingSpeciesFormId = MakeSpecies(TEXT("Species.Venusaur"));
		Opponent.SendOutText = FText::FromString(TEXT("Opponent sent out Venusaur!"));
		FBattlePokemonTransitionLeg& Player = Request.Legs.AddDefaulted_GetRef();
		Player.Side = EBattleSide::Player;
		Player.IncomingSpeciesFormId = MakeSpecies(TEXT("Species.Charizard"));
		Player.SendOutText = FText::FromString(TEXT("Go! Charizard!"));
		return Request;
	}

	bool CreateWorld(FTestWorldWrapper& WorldWrapper, FAutomationTestBase& Test)
	{
		if (!WorldWrapper.CreateTestWorld(EWorldType::Game))
		{
			WorldWrapper.ForwardErrorMessages(&Test);
			return false;
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionCompositionTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Coordinator.CompositionAndCompletion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionCompositionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionCoordinatorTests;
	FTestWorldWrapper World;
	if (!CreateWorld(World, *this)) return false;
	FBattlePokemonTransitionCoordinator Coordinator(
		*World.GetTestWorld(), nullptr, nullptr, MakeTiming());
	int32 CompletionCount = 0;
	FString Error;
	TestTrue(TEXT("The voluntary transition starts"), Coordinator.Start(
		MakeVoluntaryRequest(), [&CompletionCount]() { ++CompletionCount; }, Error));
	TestEqual(TEXT("Recall text is first"),
		FBattlePokemonTransitionCoordinatorTestFixture::GetPhase(Coordinator),
		EBattlePokemonTransitionPhase::RecallText);
	FBattlePokemonTransitionCoordinatorTestFixture::ReportReadable(Coordinator);
	FBattlePokemonTransitionCoordinatorTestFixture::RequestSkip(Coordinator);
	TestEqual(TEXT("Send-Out text follows Recall Capture"),
		FBattlePokemonTransitionCoordinatorTestFixture::GetPhase(Coordinator),
		EBattlePokemonTransitionPhase::SendOutText);
	FBattlePokemonTransitionCoordinatorTestFixture::ReportReadable(Coordinator);
	FBattlePokemonTransitionCoordinatorTestFixture::RequestSkip(Coordinator);
	TestFalse(TEXT("The transition clears before completion returns"), Coordinator.IsActive());
	TestEqual(TEXT("Completion is exact once"), CompletionCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionReadabilityTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Coordinator.TextReadabilityAndSkip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionReadabilityTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionCoordinatorTests;
	FTestWorldWrapper World;
	if (!CreateWorld(World, *this)) return false;
	FBattlePokemonTransitionCoordinator Coordinator(
		*World.GetTestWorld(), nullptr, nullptr, MakeTiming());
	int32 CompletionCount = 0;
	FString Error;
	TestTrue(TEXT("The transition starts"), Coordinator.Start(
		MakeVoluntaryRequest(), [&CompletionCount]() { ++CompletionCount; }, Error));
	FBattlePokemonTransitionCoordinatorTestFixture::RequestSkip(Coordinator);
	TestEqual(TEXT("C/X before readability does nothing"),
		FBattlePokemonTransitionCoordinatorTestFixture::GetPhase(Coordinator),
		EBattlePokemonTransitionPhase::RecallText);
	FBattlePokemonTransitionCoordinatorTestFixture::RequestStaleSkip(Coordinator);
	TestFalse(TEXT("A stale callback cannot mark or skip the line"),
		FBattlePokemonTransitionCoordinatorTestFixture::IsReadable(Coordinator));
	FBattlePokemonTransitionCoordinatorTestFixture::ReportReadable(Coordinator);
	TestTrue(TEXT("The exact active line becomes readable"),
		FBattlePokemonTransitionCoordinatorTestFixture::IsReadable(Coordinator));
	FBattlePokemonTransitionCoordinatorTestFixture::RequestSkip(Coordinator);
	TestEqual(TEXT("The readable line advances one safe checkpoint"),
		FBattlePokemonTransitionCoordinatorTestFixture::GetPhase(Coordinator),
		EBattlePokemonTransitionPhase::SendOutText);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionSkipCheckpointTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Coordinator.SkipCheckpoints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionSkipCheckpointTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionCoordinatorTests;
	FTestWorldWrapper World;
	if (!CreateWorld(World, *this)) return false;
	FBattlePokemonTransitionCoordinator Coordinator(
		*World.GetTestWorld(), nullptr, nullptr, MakeTiming());
	int32 CompletionCount = 0;
	FString Error;
	TestTrue(TEXT("Initial deployment starts"), Coordinator.Start(
		MakeInitialRequest(), [&CompletionCount]() { ++CompletionCount; }, Error));
	TestEqual(TEXT("Opponent is first"),
		FBattlePokemonTransitionCoordinatorTestFixture::GetCurrentLegIndex(Coordinator), 0);
	FBattlePokemonTransitionCoordinatorTestFixture::ReportReadable(Coordinator);
	FBattlePokemonTransitionCoordinatorTestFixture::RequestSkip(Coordinator);
	TestEqual(TEXT("One skip reaches only the opponent reveal checkpoint"),
		FBattlePokemonTransitionCoordinatorTestFixture::GetCurrentLegIndex(Coordinator), 1);
	FBattlePokemonTransitionCoordinatorTestFixture::ReportReadable(Coordinator);
	FBattlePokemonTransitionCoordinatorTestFixture::RequestSkip(Coordinator);
	TestEqual(TEXT("Player reveal completes the initial sequence"), CompletionCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionMissingContentTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Coordinator.MissingContentAndTeardown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionMissingContentTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionCoordinatorTests;
	FTestWorldWrapper World;
	if (!CreateWorld(World, *this)) return false;
	int32 CompletionCount = 0;
	FString Error;
	FBattlePokemonTransitionCoordinator Coordinator(
		*World.GetTestWorld(), nullptr, nullptr, MakeTiming());
	TestTrue(TEXT("Missing optional HUD and presenter use the bounded path"),
		Coordinator.Start(MakeVoluntaryRequest(),
			[&CompletionCount]() { ++CompletionCount; }, Error));
	TestFalse(TEXT("A duplicate start is rejected"), Coordinator.Start(
		MakeVoluntaryRequest(), []() {}, Error));
	Coordinator.Teardown();
	TestFalse(TEXT("Teardown clears the sequence"), Coordinator.IsActive());
	TestEqual(TEXT("Teardown does not resume GameMode"), CompletionCount, 0);

	FBattlePokemonTransitionCoordinator CompletionCoordinator(
		*World.GetTestWorld(), nullptr, nullptr, MakeTiming());
	TestTrue(TEXT("A second bounded sequence starts"), CompletionCoordinator.Start(
		MakeVoluntaryRequest(), [&CompletionCount]() { ++CompletionCount; }, Error));
	CompletionCoordinator.CompleteImmediately();
	CompletionCoordinator.CompleteImmediately();
	TestEqual(TEXT("Timeout or teardown races cannot double-complete"), CompletionCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonTransitionAnimationsOffTest,
	"PokemonSolarus.UI.Battle.PokemonTransition.Coordinator.AnimationsOff",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonTransitionAnimationsOffTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonTransitionCoordinatorTests;
	FTestWorldWrapper World;
	if (!CreateWorld(World, *this)) return false;
	const FBattlePokemonTransitionTimingPolicy Timing = MakeTiming();
	FBattlePokemonTransitionCoordinator Coordinator(
		*World.GetTestWorld(), nullptr, nullptr, Timing);
	FBattlePokemonTransitionRequest Request = MakeVoluntaryRequest();
	Request.bAnimationsEnabled = false;
	int32 CompletionCount = 0;
	FString Error;
	TestTrue(TEXT("Animations-Off keeps the transition contract"), Coordinator.Start(
		Request, [&CompletionCount]() { ++CompletionCount; }, Error));
	TestEqual(TEXT("Animations-Off uses the readable hold"),
		FBattlePokemonTransitionCoordinatorTestFixture::GetReadableFallback(Coordinator),
		Timing.AnimationsOffReadableHoldSeconds);
	TestEqual(TEXT("Animations-Off uses the checkpoint hold"),
		FBattlePokemonTransitionCoordinatorTestFixture::GetCheckpointHold(Coordinator),
		Timing.AnimationsOffCheckpointHoldSeconds);
	Coordinator.CompleteImmediately();
	TestEqual(TEXT("The abbreviated path still completes once"), CompletionCount, 1);
	return true;
}

#endif
