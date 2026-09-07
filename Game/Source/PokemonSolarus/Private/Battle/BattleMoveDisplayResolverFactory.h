#pragma once

#include "Battle/BattleDefinitionCatalog.h"
#include "Battle/BattleMoveDisplayResolver.h"
#include "Battle/BattleSelectionError.h"

/** One copied ordinary text row supplied by the cooked composition root. */
struct FBattleMovePresentationSourceRecord
{
	FMoveId MoveId;
	FBattleMovePresentationText Text;
};

/** Builds the bounded immutable Step 1 resolver or returns one typed failure. */
[[nodiscard]] bool TryCreateBattleMoveDisplayResolver(
	const FBattleDefinitionCatalog& Catalog,
	const FBattleSnapshotReference& CatalogReference,
	TConstArrayView<FMoveId> RequiredMoveIds,
	TConstArrayView<FBattleMovePresentationSourceRecord> PresentationRecords,
	const FBattleMovePresentationText& StruggleText,
	TSharedPtr<const IBattleMoveDisplayResolver>& OutResolver,
	FBattleSelectionError& OutError);
