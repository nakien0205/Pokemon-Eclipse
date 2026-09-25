#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDebugNextBattleSelection.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BattleNextBattleDebugSubsystem.generated.h"

class UDataTable;

/** Owns one revisioned, debug-only selection across map travel. */
UCLASS()
class POKEMONSOLARUS_API UBattleNextBattleDebugSubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Battle|Debug")
	bool TryArm(const FBattleDebugNextBattleSelection& Selection, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "Battle|Debug")
	void Clear();

	UFUNCTION(BlueprintPure, Category = "Battle|Debug")
	bool HasArmedSelection() const { return ArmedSelection.IsSet(); }

	bool Peek(FBattleDebugNextBattleSelection& OutSelection, uint64& OutRevision) const;
	bool ConsumeIfRevision(uint64 Revision);
	void ReportFailedStartupIfRevision(uint64 ExpectedRevision, const FString& Error);
	const FString& GetLastStartupError() const { return LastStartupError; }

	bool TryGetSpeciesIds(TArray<FName>& OutIds, FString& OutError) const;
	bool TryGetRegularAbilities(FName SpeciesFormId, TArray<FName>& OutIds, FString& OutError) const;
	bool TryGetEligibleMoves(FName SpeciesFormId, TArray<FName>& OutIds, FString& OutReason) const;
	bool TryGetSpeciesExclusionSummary(FName SpeciesFormId, FString& OutSummary, FString& OutError) const;
	FString GetSpeciesLabel(FName SpeciesFormId) const;
	FString GetMoveLabel(FName MoveId) const;

private:
	friend class FBattleDebugNextBattleCatalogAndRevisionTest;
	bool TryValidateCatalogChoice(const FBattleDebugPokemonChoice& Choice, FString& OutError) const;
	bool TryRequireTables(FString& OutError) const;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> SpeciesTable;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> AbilitiesTable;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> MovesTable;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> DisplayNamesTable;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> MovePresentationsTable;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> LearnsetsTable;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> SingleBattleMoveExclusionsTable;

	TOptional<FBattleDebugNextBattleSelection> ArmedSelection;
	uint64 Revision = 0;
	FString LastStartupError;
};
