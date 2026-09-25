#include "BattlePokemonIconResolver.h"

#include "Engine/Texture2D.h"
#include "Misc/PackageName.h"

namespace BattlePokemonIconResolver
{
	namespace
	{
		FString MakeIconAssetName(const FName SpeciesFormId)
		{
			FString DefinitionName = SpeciesFormId.ToString();
			DefinitionName.RemoveFromStart(TEXT("Species."));
			FString Result;
			for (int32 Index = 0; Index < DefinitionName.Len(); ++Index)
			{
				const TCHAR Character = DefinitionName[Index];
				const bool bStartsNewWord = FChar::IsUpper(Character) && Index > 0
					&& (FChar::IsLower(DefinitionName[Index - 1])
						|| (Index + 1 < DefinitionName.Len()
							&& FChar::IsLower(DefinitionName[Index + 1])));
				if (bStartsNewWord)
				{
					Result.AppendChar(TEXT('-'));
				}
				Result.AppendChar(FChar::ToLower(Character));
			}
			return Result;
		}
	}

	UTexture2D* ResolvePokemonIcon(const FName SpeciesFormId)
	{
		if (SpeciesFormId.IsNone())
		{
			return nullptr;
		}
		const FString AssetName = MakeIconAssetName(SpeciesFormId);
		const FString AssetPath = FString::Printf(
			TEXT("/Game/Art/PokemonIcon/%s.%s"), *AssetName, *AssetName);
		if (!FPackageName::DoesPackageExist(FString::Printf(
			TEXT("/Game/Art/PokemonIcon/%s"), *AssetName)))
		{
			return nullptr;
		}
		return LoadObject<UTexture2D>(nullptr, *AssetPath);
	}
}
