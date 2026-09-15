#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class APaperFlipbookActor;
class UPaperFlipbook;
class UWorld;
class UBattlePokemonFieldSpriteCatalog;

/** Owns the two map-authored field sprite actors and their presentation-only state. */
class FBattlePokemonFieldPresentation
{
public:
	FBattlePokemonFieldPresentation();
	~FBattlePokemonFieldPresentation();

	void SetCatalog(UBattlePokemonFieldSpriteCatalog* InCatalog);

	[[nodiscard]] bool TryApplyInitialSprites(
		UWorld& World,
		FSpeciesFormId PlayerSpeciesFormId,
		FSpeciesFormId OpponentSpeciesFormId,
		FString& OutError);
	[[nodiscard]] bool TryBeginConfirmedSwitch(
		UWorld& World,
		EBattleSide Side,
		FSpeciesFormId IncomingSpeciesFormId,
		bool bIncludeRecall,
		FString& OutError);
	[[nodiscard]] bool TryRevealPendingSwitch(FString& OutError);
	void Reset();

	static const FName PlayerActorTag;
	static const FName OpponentActorTag;

private:
	[[nodiscard]] bool TryBindActors(UWorld& World, FString& OutError);
	[[nodiscard]] bool TryLoadFlipbook(
		FSpeciesFormId SpeciesFormId,
		EBattleSide Side,
		UPaperFlipbook*& OutFlipbook,
		FString& OutError) const;
	[[nodiscard]] static bool TryApplyFlipbook(
		APaperFlipbookActor& Actor,
		UPaperFlipbook& Flipbook,
		FString& OutError);
	[[nodiscard]] APaperFlipbookActor* GetActor(EBattleSide Side) const;

	TStrongObjectPtr<UBattlePokemonFieldSpriteCatalog> Catalog;
	TWeakObjectPtr<APaperFlipbookActor> PlayerActor;
	TWeakObjectPtr<APaperFlipbookActor> OpponentActor;
	TWeakObjectPtr<APaperFlipbookActor> PendingActor;
	TStrongObjectPtr<UPaperFlipbook> PendingFlipbook;
};
