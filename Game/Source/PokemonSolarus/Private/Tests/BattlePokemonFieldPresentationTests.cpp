#if WITH_DEV_AUTOMATION_TESTS

#include "UI/BattlePokemonFieldPresentation.h"
#include "UI/BattlePokemonFieldSpriteCatalog.h"
#include "UObject/GarbageCollection.h"

#include "Engine/World.h"
#include "Engine/Level.h"
#include "Misc/AutomationTest.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookActor.h"
#include "PaperFlipbookComponent.h"
#include "Tests/AutomationCommon.h"

namespace BattlePokemonFieldPresentationTests
{
	FSpeciesFormId MakeSpeciesFormId(const TCHAR* Name)
	{
		FSpeciesFormId Result;
		check(FSpeciesFormId::TryCreate(FName(Name), Result));
		return Result;
	}

	UPaperFlipbook* MakeFlipbook(UObject* Outer)
	{
		UPaperFlipbook* Flipbook = NewObject<UPaperFlipbook>(Outer);
		FScopedFlipbookMutator Mutator(Flipbook);
		Mutator.FramesPerSecond = 10.0f;
		FPaperFlipbookKeyFrame Frame;
		Frame.FrameRun = 20;
		Mutator.KeyFrames.Add(Frame);
		return Flipbook;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonFieldPresentationTest,
	"PokemonSolarus.UI.Battle.PokemonField.DynamicDefaultSprites",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonFieldPresentationTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattlePokemonFieldPresentationTests;
	const FSpeciesFormId Charizard = MakeSpeciesFormId(TEXT("Species.Charizard"));
	const FSpeciesFormId Venusaur = MakeSpeciesFormId(TEXT("Species.Venusaur"));
	const FSpeciesFormId Blastoise = MakeSpeciesFormId(TEXT("Species.Blastoise"));
	const FSpeciesFormId Gyarados = MakeSpeciesFormId(TEXT("Species.Gyarados"));
	const FSpeciesFormId Ninetales = MakeSpeciesFormId(TEXT("Species.Ninetales"));

	FTestWorldWrapper WorldWrapper;
	if (!TestTrue(TEXT("A Game world is created"),
		WorldWrapper.CreateTestWorld(EWorldType::Game)))
	{
		return false;
	}
	UWorld* World = WorldWrapper.GetTestWorld();
	APaperFlipbookActor* PlayerActor = World->SpawnActor<APaperFlipbookActor>();
	APaperFlipbookActor* OpponentActor = World->SpawnActor<APaperFlipbookActor>();
	if (!TestNotNull(TEXT("The player field actor is created"), PlayerActor)
		|| !TestNotNull(TEXT("The opponent field actor is created"), OpponentActor))
	{
		return false;
	}
	PlayerActor->Tags.Add(FBattlePokemonFieldPresentation::PlayerActorTag);
	OpponentActor->Tags.Add(FBattlePokemonFieldPresentation::OpponentActorTag);

	UBattlePokemonFieldSpriteCatalog* Catalog = NewObject<UBattlePokemonFieldSpriteCatalog>();
	UPaperFlipbook* CharizardBack = MakeFlipbook(Catalog);
	UPaperFlipbook* VenusaurFront = MakeFlipbook(Catalog);
	UPaperFlipbook* BlastoiseBack = MakeFlipbook(Catalog);
	UPaperFlipbook* GyaradosFront = MakeFlipbook(Catalog);
	UPaperFlipbook* NinetalesFront = MakeFlipbook(Catalog);
	Catalog->DefaultSprites.FindOrAdd(Charizard.GetDefinitionId().GetName()).Back = CharizardBack;
	Catalog->DefaultSprites.FindOrAdd(Venusaur.GetDefinitionId().GetName()).Front = VenusaurFront;
	Catalog->DefaultSprites.FindOrAdd(Blastoise.GetDefinitionId().GetName()).Back = BlastoiseBack;
	Catalog->DefaultSprites.FindOrAdd(Gyarados.GetDefinitionId().GetName()).Front = GyaradosFront;
	Catalog->DefaultSprites.FindOrAdd(Ninetales.GetDefinitionId().GetName()).Front = NinetalesFront;
	FBattlePokemonFieldPresentation Presentation;
	Presentation.SetCatalog(Catalog);
	FString Error;
	if (!TestTrue(TEXT("Initial active sprites are applied"),
		Presentation.TryApplyInitialSprites(*World, Charizard, Venusaur, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("The player starts as Charizard"),
		PlayerActor->GetRenderComponent()->GetFlipbook(), CharizardBack);
	TestEqual(TEXT("The opponent starts as Venusaur"),
		OpponentActor->GetRenderComponent()->GetFlipbook(), VenusaurFront);

	PlayerActor->GetRenderComponent()->SetPlaybackPosition(0.75f, false);
	TestTrue(TEXT("An unchanged refresh succeeds"),
		Presentation.TryApplyInitialSprites(*World, Charizard, Venusaur, Error));
	TestEqual(TEXT("An unchanged refresh preserves animation time"),
		PlayerActor->GetRenderComponent()->GetPlaybackPosition(), 0.75f);
	TestFalse(TEXT("Missing species mapping refuses the switch"),
		Presentation.TryBeginConfirmedSwitch(*World, EBattleSide::Player,
			MakeSpeciesFormId(TEXT("Species.Missing")), true, Error));
	TestFalse(TEXT("A rejected presentation keeps the current sprite visible"), PlayerActor->IsHidden());
	TestEqual(TEXT("A rejected presentation keeps the current animation"),
		PlayerActor->GetRenderComponent()->GetFlipbook(), CharizardBack);

	TestTrue(TEXT("A voluntary player switch begins"),
		Presentation.TryBeginConfirmedSwitch(
			*World, EBattleSide::Player, Blastoise, true, Error));
	TestTrue(TEXT("The recalled player sprite hides"), PlayerActor->IsHidden());
	TestEqual(TEXT("The outgoing flipbook remains assigned during recall"),
		PlayerActor->GetRenderComponent()->GetFlipbook(), CharizardBack);
	CollectGarbage(RF_NoFlags);
	TestTrue(TEXT("Queued animation survives garbage collection"), IsValid(BlastoiseBack));
	TestTrue(TEXT("The pending player sprite is revealed at send-out"),
		Presentation.TryRevealPendingSwitch(Error));
	TestFalse(TEXT("The incoming player sprite is visible"), PlayerActor->IsHidden());
	TestEqual(TEXT("The player becomes Blastoise"),
		PlayerActor->GetRenderComponent()->GetFlipbook(), BlastoiseBack);

	TestEqual(TEXT("Send-out starts the new animation from zero"),
		PlayerActor->GetRenderComponent()->GetPlaybackPosition(), 0.0f);
	TestTrue(TEXT("Send-out resumes animation"), PlayerActor->GetRenderComponent()->IsPlaying());

	TestTrue(TEXT("A mandatory opponent replacement applies at send-out"),
		Presentation.TryBeginConfirmedSwitch(
			*World, EBattleSide::Opponent, Gyarados, false, Error));
	TestFalse(TEXT("The mandatory replacement is visible"), OpponentActor->IsHidden());
	TestEqual(TEXT("The opponent becomes Gyarados"),
		OpponentActor->GetRenderComponent()->GetFlipbook(), GyaradosFront);
	TestTrue(TEXT("The next mandatory opponent replacement applies"),
		Presentation.TryBeginConfirmedSwitch(*World, EBattleSide::Opponent, Ninetales, false, Error));
	TestEqual(TEXT("The opponent becomes Ninetales"),
		OpponentActor->GetRenderComponent()->GetFlipbook(), NinetalesFront);
	OpponentActor->GetRenderComponent()->SetPlaybackPosition(0.5f, false);
	TestTrue(TEXT("A same-species entrant restarts its animation"),
		Presentation.TryBeginConfirmedSwitch(*World, EBattleSide::Opponent, Ninetales, false, Error));
	TestEqual(TEXT("Same-species send-out starts at zero"),
		OpponentActor->GetRenderComponent()->GetPlaybackPosition(), 0.0f);

	TestTrue(TEXT("Initial deployment prepares both field actors hidden"),
		Presentation.TryPrepareInitialSpritesHidden(
			*World, Charizard, Venusaur, Error));
	TestTrue(TEXT("The player initial actor is hidden before reveal"),
		PlayerActor->IsHidden());
	TestTrue(TEXT("The opponent initial actor is hidden before reveal"),
		OpponentActor->IsHidden());
	TestTrue(TEXT("Opponent initial deployment reveals first"),
		Presentation.TryRevealPendingSwitch(EBattleSide::Opponent, Error));
	TestFalse(TEXT("The opponent is visible after its reveal"), OpponentActor->IsHidden());
	TestTrue(TEXT("The player remains hidden until its own reveal"), PlayerActor->IsHidden());
	TestTrue(TEXT("Player initial deployment reveals second"),
		Presentation.TryRevealPendingSwitch(EBattleSide::Player, Error));
	TestFalse(TEXT("The player is visible after its reveal"), PlayerActor->IsHidden());

	Presentation.Reset();
	Presentation.SetCatalog(Catalog);
	APaperFlipbookActor* Duplicate = World->SpawnActor<APaperFlipbookActor>();
	Duplicate->Tags.Add(FBattlePokemonFieldPresentation::PlayerActorTag);
	TestFalse(TEXT("Duplicate field tags are rejected"),
		Presentation.TryApplyInitialSprites(*World, Charizard, Venusaur, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonFieldAuthoredContentTest,
	"PokemonSolarus.UI.Battle.PokemonField.AuthoredCatalogAndMap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonFieldAuthoredContentTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const UBattlePokemonFieldSpriteCatalog* Catalog = LoadObject<UBattlePokemonFieldSpriteCatalog>(
		nullptr, TEXT("/Game/Art/Pokemon/DA_BattleFieldSprites.DA_BattleFieldSprites"));
	if (!TestNotNull(TEXT("The authored field sprite catalog loads"), Catalog))
	{
		return false;
	}
	for (const TCHAR* Species : {TEXT("Charizard"), TEXT("Venusaur"), TEXT("Blastoise"),
		TEXT("Gyarados"), TEXT("Ninetales")})
	{
		const FName Key(*FString::Printf(TEXT("Species.%s"), Species));
		const FBattlePokemonFieldSpriteViews* Views = Catalog->DefaultSprites.Find(Key);
		if (!TestNotNull(FString::Printf(TEXT("%s has an authored mapping"), Species), Views))
		{
			return false;
		}
		TestTrue(FString::Printf(TEXT("%s has an animated front view"), Species),
			IsValid(Views->Front) && Views->Front->GetNumFrames() > 1);
		TestTrue(FString::Printf(TEXT("%s has an animated back view"), Species),
			IsValid(Views->Back) && Views->Back->GetNumFrames() > 1);
	}
	const TCHAR* NationalDexPart1[] = {
+		TEXT("Dugtrio"),
		TEXT("Meowth"),
		TEXT("Persian"),
		TEXT("Psyduck"),
		TEXT("Golduck"),
		TEXT("Mankey"),
		TEXT("Primeape"),
		TEXT("Growlithe"),
		TEXT("Arcanine"),
		TEXT("Poliwag"),
		TEXT("Poliwhirl"),
		TEXT("Poliwrath"),
		TEXT("Abra"),
		TEXT("Kadabra"),
		TEXT("Alakazam"),
		TEXT("Machop"),
		TEXT("Machoke"),
		TEXT("Machamp"),
		TEXT("Bellsprout"),
		TEXT("Weepinbell"),
		TEXT("Victreebel"),
		TEXT("Tentacool"),
		TEXT("Tentacruel"),
		TEXT("Geodude"),
		TEXT("Graveler"),
		TEXT("Golem"),
		TEXT("Ponyta"),
		TEXT("Rapidash"),
		TEXT("Slowpoke"),
		TEXT("Slowbro"),
		TEXT("Magnemite"),
		TEXT("Magneton"),
		TEXT("Farfetchd"),
		TEXT("Doduo"),
		TEXT("Dodrio"),
		TEXT("Seel"),
		TEXT("Dewgong"),
		TEXT("Grimer"),
		TEXT("Muk"),
		TEXT("Shellder"),
		TEXT("Cloyster"),
		TEXT("Gastly"),
		TEXT("Haunter"),
		TEXT("Gengar"),
		TEXT("Onix"),
		TEXT("Drowzee"),
		TEXT("Hypno"),
		TEXT("Krabby"),
		TEXT("Kingler"),
		TEXT("Voltorb"),
		TEXT("Electrode"),
		TEXT("Exeggcute"),
		TEXT("Exeggutor"),
		TEXT("Cubone"),
		TEXT("Marowak"),
		TEXT("Hitmonlee"),
		TEXT("Hitmonchan"),
		TEXT("Lickitung"),
		TEXT("Koffing"),
		TEXT("Weezing"),
		TEXT("Rhyhorn"),
		TEXT("Rhydon"),
		TEXT("Chansey"),
		TEXT("Tangela"),
		TEXT("Kangaskhan"),
		TEXT("Horsea"),
		TEXT("Seadra"),
		TEXT("Goldeen"),
		TEXT("Seaking"),
		TEXT("Staryu"),
		TEXT("Starmie"),
		TEXT("MrMime"),
		TEXT("Scyther"),
		TEXT("Jynx"),
		TEXT("Electabuzz"),
		TEXT("Magmar"),
		TEXT("Pinsir"),
		TEXT("Tauros"),
		TEXT("Magikarp"),
		TEXT("Gyarados"),
		TEXT("Lapras"),
		TEXT("Ditto"),
		TEXT("Eevee"),
		TEXT("Vaporeon"),
		TEXT("Jolteon"),
		TEXT("Flareon"),
		TEXT("Porygon"),
		TEXT("Omanyte"),
		TEXT("Omastar"),
		TEXT("Kabuto"),
		TEXT("Kabutops"),
		TEXT("Aerodactyl"),
		TEXT("Snorlax"),
		TEXT("Articuno"),
		TEXT("Zapdos"),
		TEXT("Moltres"),
		TEXT("Dratini"),
		TEXT("Dragonair"),
		TEXT("Dragonite"),
		TEXT("Mewtwo")
	};
	TestEqual(TEXT("National Dex 51-150 has exactly 100 sprite identities"),
		static_cast<int32>(UE_ARRAY_COUNT(NationalDexPart1)), 100);
	for (const TCHAR* Species : NationalDexPart1)
	{
		const FName Key(*FString::Printf(TEXT("Species.%s"), Species));
		const FBattlePokemonFieldSpriteViews* Views = Catalog->DefaultSprites.Find(Key);
		if (!TestNotNull(FString::Printf(TEXT("%s has a field sprite mapping"), Species), Views))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("%s front flipbook has animation frames"), Species),
			IsValid(Views->Front) && Views->Front->GetNumFrames() > 1);
		TestTrue(FString::Printf(TEXT("%s back flipbook has animation frames"), Species),
			IsValid(Views->Back) && Views->Back->GetNumFrames() > 1);
	}
	UWorld* Map = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/FoundationMap.FoundationMap"));
	if (!TestNotNull(TEXT("FoundationMap loads without starting PIE"), Map)
		|| !TestNotNull(TEXT("FoundationMap has a persistent level"), Map->PersistentLevel.Get()))
	{
		return false;
	}
	int32 PlayerCount = 0;
	int32 OpponentCount = 0;
	for (AActor* Actor : Map->PersistentLevel->Actors)
	{
		if (!IsValid(Actor))
		{
			continue;
		}
		const bool bPlayer = Actor->ActorHasTag(FBattlePokemonFieldPresentation::PlayerActorTag);
		const bool bOpponent = Actor->ActorHasTag(FBattlePokemonFieldPresentation::OpponentActorTag);
		PlayerCount += bPlayer ? 1 : 0;
		OpponentCount += bOpponent ? 1 : 0;
		if (bPlayer || bOpponent)
		{
			TestTrue(TEXT("A field tag belongs to a PaperFlipbookActor"), Actor->IsA<APaperFlipbookActor>());
			TestFalse(TEXT("The same actor cannot own both field sides"), bPlayer && bOpponent);
		}
	}
	TestEqual(TEXT("Exactly one player field actor is authored"), PlayerCount, 1);
	TestEqual(TEXT("Exactly one opponent field actor is authored"), OpponentCount, 1);
	return true;
}

#endif
