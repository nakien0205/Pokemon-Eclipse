#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class APaperFlipbookActor;
class UPaperFlipbook;
class UPaperFlipbookComponent;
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
	[[nodiscard]] bool TryPrepareInitialSpritesHidden(
		UWorld& World,
		FSpeciesFormId PlayerSpeciesFormId,
		FSpeciesFormId OpponentSpeciesFormId,
		FString& OutError);
	[[nodiscard]] bool TryQueueIncomingSwitch(
		UWorld& World,
		EBattleSide Side,
		FSpeciesFormId IncomingSpeciesFormId,
		FString& OutError);
	[[nodiscard]] bool TryApplyPendingSwitchHidden(
		EBattleSide Side,
		FString& OutError);
	[[nodiscard]] bool TryBeginConfirmedSwitch(
		UWorld& World,
		EBattleSide Side,
		FSpeciesFormId IncomingSpeciesFormId,
		bool bIncludeRecall,
		FString& OutError);
	[[nodiscard]] bool TryRevealPendingSwitch(FString& OutError);
	[[nodiscard]] bool TryRevealPendingSwitch(EBattleSide Side, FString& OutError);
	void HideSide(EBattleSide Side);
	[[nodiscard]] UPaperFlipbookComponent* GetFieldSpriteComponent(EBattleSide Side) const;
	void ClearPendingSwitches();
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
	[[nodiscard]] static bool TryApplyFlipbookHidden(
		APaperFlipbookActor& Actor,
		UPaperFlipbook& Flipbook,
		FString& OutError);
	[[nodiscard]] APaperFlipbookActor* GetActor(EBattleSide Side) const;
	[[nodiscard]] TStrongObjectPtr<UPaperFlipbook>& GetPendingFlipbook(
		EBattleSide Side);
	[[nodiscard]] const TStrongObjectPtr<UPaperFlipbook>& GetPendingFlipbook(
		EBattleSide Side) const;

	TStrongObjectPtr<UBattlePokemonFieldSpriteCatalog> Catalog;
	TWeakObjectPtr<APaperFlipbookActor> PlayerActor;
	TWeakObjectPtr<APaperFlipbookActor> OpponentActor;
	TStrongObjectPtr<UPaperFlipbook> PendingPlayerFlipbook;
	TStrongObjectPtr<UPaperFlipbook> PendingOpponentFlipbook;
};
