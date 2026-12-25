#if WITH_DEV_AUTOMATION_TESTS

#include "AssetCompilingManager.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "ShaderCompiler.h"
#include "Slate/WidgetRenderer.h"
#include "UI/BattleInfoWidget.h"
#include "UI/BattlePokemonHealthPanel.h"

namespace BattleInfoRedesignTestsPrivate
{
	class FCaptureOnNextFrame final : public IAutomationLatentCommand
	{
	public:
		explicit FCaptureOnNextFrame(TFunction<void()> InCapture) : Capture(MoveTemp(InCapture)) {}
		virtual bool Update() override
		{
			if (!bYielded)
			{
				bYielded = true;
				return false;
			}
			Capture();
			return true;
		}
	private:
		TFunction<void()> Capture;
		bool bYielded = false;
	};

	/** Renders one Battle Info state off screen, saves it, and checks the HP fill pixels. */
	void RenderAndCheckHP(
		FAutomationTestBase& Test,
		UClass* Class,
		const FString& Folder,
		const FBattleInfoDisplayState& RenderState,
		const FString& ImageName,
		const float ExpectedPercent)
	{
		// Independent captures must not reuse Slate's same-frame cached child paint.
		UBattleInfoWidget* Preview = NewObject<UBattleInfoWidget>(GetTransientPackage(), Class);
		Preview->Initialize();
		const auto PreviewSlate = Preview->TakeWidget();
		if (!Test.TestTrue(TEXT("Rendered preview applies the selected state"), Preview->ApplyDisplayState(RenderState)))
		{
			return;
		}
		for (const FName Name : {FName(TEXT("Image_SelectedPokemon")),
			FName(TEXT("Image_TypeBadge1")), FName(TEXT("Image_TypeBadge2"))})
		{
			const UImage* Image = CastChecked<UImage>(Preview->GetWidgetFromName(Name));
			if (UTexture2D* Texture = Cast<UTexture2D>(Image->GetBrush().GetResourceObject()))
			{
				Texture->SetForceMipLevelsToBeResident(30.0f);
				Texture->WaitForStreaming();
			}
		}
		FWidgetRenderer Renderer(false);
		UTextureRenderTarget2D* Target = Renderer.DrawWidget(PreviewSlate, FVector2D(1920, 1080));
		if (!Test.TestNotNull(TEXT("Non-PIE render target exists"), Target)) { return; }
		FlushRenderingCommands();
		// Slate requests material shader resources lazily on the first paint.
		if (GShaderCompilingManager)
		{
			GShaderCompilingManager->FinishAllCompilation();
		}
		Renderer.DrawWidget(Target, PreviewSlate, FVector2D(1920, 1080), 0.0f);
		FlushRenderingCommands();
		FImage Pixels;
		if (!Test.TestTrue(TEXT("Non-PIE widget preview renders"), FImageUtils::GetRenderTargetImage(Target, Pixels)))
		{
			return;
		}
		// This renderer outputs linear RGB; PNG export must encode it exactly once.
		Pixels.GammaSpace = EGammaSpace::Linear;
		FImage PngPixels;
		Pixels.CopyTo(PngPixels, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
		Test.TestTrue(TEXT("Preview image is saved"), FImageUtils::SaveImageByExtension(*(Folder / ImageName), PngPixels));
		const UUserWidget* PreviewHealth = CastChecked<UUserWidget>(
			Preview->GetWidgetFromName(TEXT("HealthPanel_SelectedPokemon")));
		const FGeometry Geometry = PreviewHealth->GetWidgetFromName(TEXT("ProgressBar_HP"))->GetCachedGeometry();
		const FVector2D Left = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * FVector2D(0.0f, 0.5f));
		const FVector2D Right = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * FVector2D(1.0f, 0.5f));
		const int32 Y = FMath::RoundToInt(Left.Y);
		const int32 FirstX = FMath::CeilToInt(Left.X);
		const int32 EndX = FMath::FloorToInt(Right.X);
		if (!Test.TestTrue(TEXT("HP geometry lies inside the preview"),
			FirstX >= 0 && EndX < Pixels.SizeX && EndX > FirstX && Y >= 0 && Y < Pixels.SizeY))
		{
			return;
		}
		int32 FillPixels = 0;
		bool bUnexpectedFill = false;
		bool bMissingFill = false;
		const float ExpectedEnd = FMath::Lerp(Left.X, Right.X, ExpectedPercent);
		for (int32 X = FirstX; X < EndX; ++X)
		{
			const FLinearColor Pixel = Pixels.GetOnePixelLinear(X, Y);
			const bool bGreen = Pixel.G > Pixel.R + 0.1f && Pixel.G > Pixel.B + 0.1f;
			FillPixels += bGreen ? 1 : 0;
			// Allow antialiasing at the rounded start/end and the masked boundary.
			bUnexpectedFill |= bGreen && X > ExpectedEnd + 2.0f;
			bMissingFill |= !bGreen && X > Left.X + 2.0f && X < ExpectedEnd - 2.0f;
		}
		Test.AddInfo(FString::Printf(TEXT("%s: %d green pixels across %.2f pixels; expected HP %.6f"),
			*ImageName, FillPixels, Right.X - Left.X, ExpectedPercent));
		Test.TestFalse(TEXT("Fill visibly covers the expected HP fraction"), bMissingFill);
		Test.TestFalse(TEXT("Fill does not extend into missing HP"), bUnexpectedFill);
		Test.TestTrue(TEXT("Rendered fill length matches current HP"),
			FMath::Abs(FillPixels - (Right.X - Left.X) * ExpectedPercent) <= 3.0f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleInfoRedesignTest,
	"PokemonSolarus.UI.Battle.Info.ReferenceRedesign",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleInfoRedesignTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	UClass* Class = LoadClass<UBattleInfoWidget>(nullptr,
		TEXT("/Game/UI/Battle/WBP_BattleInfo.WBP_BattleInfo_C"));
	if (!TestNotNull(TEXT("Authored Battle Info loads"), Class)) { return false; }
	UBattleInfoWidget* Info = NewObject<UBattleInfoWidget>(GetTransientPackage(), Class);
	Info->Initialize();
	const auto Slate = Info->TakeWidget();
	if (!TestTrue(TEXT("Real authored children satisfy the bindings"), Info->IsStructurallyReady()))
	{
		return false;
	}
	UBattlePokemonHealthPanel* Health = Cast<UBattlePokemonHealthPanel>(
		Info->GetWidgetFromName(TEXT("HealthPanel_SelectedPokemon")));
	UImage* Sprite = Cast<UImage>(Info->GetWidgetFromName(TEXT("Image_SelectedPokemon")));
	UImage* Type1 = Cast<UImage>(Info->GetWidgetFromName(TEXT("Image_TypeBadge1")));
	UImage* Type2 = Cast<UImage>(Info->GetWidgetFromName(TEXT("Image_TypeBadge2")));
	UProgressBar* HP = Cast<UProgressBar>(Health->GetWidgetFromName(TEXT("ProgressBar_HP")));
	UTextBlock* ExactHP = Cast<UTextBlock>(Health->GetWidgetFromName(TEXT("Text_HPValue")));
	FBattleInfoDisplayState State;
	State.Pokemon.PokemonName = FText::FromString(TEXT("Charizard"));
	State.Pokemon.SpeciesFormId = TEXT("Species.Charizard");
	State.Pokemon.Level = 50;
	State.Pokemon.CurrentHP = 37;
	State.Pokemon.MaxHP = 153;
	State.bShowPokemonExactHP = true;
	State.StatStages.Attack = -3;
	State.StatStages.SpecialAttack = 6;
	TestTrue(TEXT("Damaged ally projection applies"), Info->ApplyDisplayState(State));
	TestEqual(TEXT("HP text is current, not the template value"), ExactHP->GetText().ToString(), FString(TEXT("37/153")));
	TestTrue(TEXT("HP bar reflects current fraction"), FMath::IsNearlyEqual(HP->GetPercent(), 37.0f / 153.0f));
	TestTrue(TEXT("Ally exact HP is visible"), ExactHP->IsVisible());
	TestNotNull(TEXT("Selected species sprite resolves"), Sprite->GetBrush().GetResourceObject());
	TestTrue(TEXT("Fire uses supplied type badge"), Type1->GetBrush().GetResourceObject()
		&& Type1->GetBrush().GetResourceObject()->GetPathName().Contains(TEXT("TypeBadge/T_TypeBadge_fire")));
	TestTrue(TEXT("Flying uses supplied second badge"), Type2->GetBrush().GetResourceObject()
		&& Type2->GetBrush().GetResourceObject()->GetPathName().Contains(TEXT("TypeBadge/T_TypeBadge_flying")));
	FBattleInfoDisplayState Burned = State;
	Burned.Pokemon.bCurrentTypesKnown = true;
	Burned.Pokemon.CurrentPrimaryType = TEXT("Flying");
	TestTrue(TEXT("A changed typing applies"), Info->ApplyDisplayState(Burned));
	TestTrue(TEXT("The current type replaces the species type"), Type1->GetBrush().GetResourceObject()
		&& Type1->GetBrush().GetResourceObject()->GetPathName().Contains(TEXT("T_TypeBadge_flying")));
	TestFalse(TEXT("A lost type leaves its badge empty"), Type2->IsVisible());
	TestTrue(TEXT("The species typing applies again"), Info->ApplyDisplayState(State));
	for (const FName Name : {FName(TEXT("Border_StatusBacking")), FName(TEXT("Border_StatusBacking_Opponent"))})
	{
		TestFalse(TEXT("Neither backing is visible on ally page"), Health->GetWidgetFromName(Name)->IsVisible());
	}
	const FName Rows[] = {TEXT("Stat_Attack"), TEXT("Stat_Defense"), TEXT("Stat_SpAttack"),
		TEXT("Stat_SpDefense"), TEXT("Stat_Speed"), TEXT("Stat_Accuracy"), TEXT("Stat_Evasiveness")};
	for (int32 RowIndex = 0; RowIndex < UE_ARRAY_COUNT(Rows); ++RowIndex)
	{
		UHorizontalBox* Row = Cast<UHorizontalBox>(Info->GetWidgetFromName(Rows[RowIndex]));
		TestEqual(TEXT("Each row contains label and six fixed positions"), Row->GetChildrenCount(), 7);
		for (int32 Index = 0; Index < 6; ++Index)
		{
			UUserWidget* Indicator = CastChecked<UUserWidget>(Row->GetChildAt(Index + 1));
			UWidgetSwitcher* Switch = CastChecked<UWidgetSwitcher>(Indicator->GetWidgetFromName(TEXT("Switch_Indicator")));
			const int32 Expected = RowIndex == 0 && Index < 3 ? 2 : RowIndex == 2 ? 1 : 0;
			TestEqual(TEXT("Signed stage replaces exactly one dot per stage"), Switch->GetActiveWidgetIndex(), Expected);
			TestEqual(TEXT("Neutral dots are white"), CastChecked<UTextBlock>(Switch->GetChildAt(0))->GetColorAndOpacity().GetSpecifiedColor(), FLinearColor::White);
		}
	}
	for (const int32 CurrentHP : {0, 77, 153})
	{
		State.Pokemon.CurrentHP = CurrentHP;
		TestTrue(TEXT("Ally HP boundary state applies"), Info->ApplyDisplayState(State));
		TestTrue(TEXT("Ally HP bar follows the boundary value"),
			FMath::IsNearlyEqual(HP->GetPercent(), CurrentHP / 153.0f));
	}
	UObject* AllySprite = Sprite->GetBrush().GetResourceObject();
	State.Pokemon.PokemonName = FText::FromString(TEXT("Pikachu"));
	State.Pokemon.SpeciesFormId = TEXT("Species.Pikachu");
	State.Pokemon.CurrentHP = 0;
	State.bShowPokemonExactHP = false;
	State.StatStages = FBattleInfoStatStagesDisplayState();
	TestTrue(TEXT("Opponent page replaces the ally projection"), Info->ApplyDisplayState(State));
	TestFalse(TEXT("Opponent exact HP remains hidden"), ExactHP->IsVisible());
	TestEqual(TEXT("Zero HP bar is empty"), HP->GetPercent(), 0.0f);
	TestTrue(TEXT("Page switch changes the sprite"), Sprite->GetBrush().GetResourceObject()
		&& Sprite->GetBrush().GetResourceObject() != AllySprite);
	TestFalse(TEXT("Single-type page clears the previous second badge"), Type2->IsVisible());
	TestNull(TEXT("Single-type page clears stale second texture"), Type2->GetBrush().GetResourceObject());
	for (const FName Name : {FName(TEXT("Border_StatusBacking")), FName(TEXT("Border_StatusBacking_Opponent"))})
	{
		TestFalse(TEXT("Neither backing is visible on opponent page"), Health->GetWidgetFromName(Name)->IsVisible());
	}
	for (const FName Name : Rows)
	{
		UHorizontalBox* Row = CastChecked<UHorizontalBox>(Info->GetWidgetFromName(Name));
		for (int32 Index = 1; Index <= 6; ++Index)
		{
			UUserWidget* Indicator = CastChecked<UUserWidget>(Row->GetChildAt(Index));
			TestEqual(TEXT("New zero-stage page restores every dot"), CastChecked<UWidgetSwitcher>(
				Indicator->GetWidgetFromName(TEXT("Switch_Indicator")))->GetActiveWidgetIndex(), 0);
		}
	}
	State.Pokemon.CurrentHP = 77;
	TestTrue(TEXT("Damaged opponent HP applies"), Info->ApplyDisplayState(State));
	TestFalse(TEXT("Damaged opponent still hides exact HP"), ExactHP->IsVisible());
	State.Pokemon.CurrentHP = 154;
	TestFalse(TEXT("Invalid HP is rejected without a partial update"), Info->ApplyDisplayState(State));
	TestEqual(TEXT("Invalid input leaves the bar unchanged"), HP->GetPercent(), 77.0f / 153.0f);
	return true;
}

// Reads rendered pixels, so it needs a renderer: Invoke-Validation.ps1 -Rendered.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleInfoRedesignRenderedTest,
	"PokemonSolarus.UI.Battle.Info.ReferenceRedesignRendered",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
		| EAutomationTestFlags::NonNullRHI)

bool FBattleInfoRedesignRenderedTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	UClass* Class = LoadClass<UBattleInfoWidget>(nullptr,
		TEXT("/Game/UI/Battle/WBP_BattleInfo.WBP_BattleInfo_C"));
	if (!TestNotNull(TEXT("Authored Battle Info loads"), Class)) { return false; }
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("Automation/Step8BattleInfoRedesign");
	IFileManager::Get().MakeDirectory(*Folder, true);
	FAssetCompilingManager::Get().FinishAllCompilation();
	if (GShaderCompilingManager)
	{
		GShaderCompilingManager->FinishAllCompilation();
	}
	const auto CheckRenderedHP = [this, Class, Folder](
		const FBattleInfoDisplayState& State, const FString& ImageName)
	{
		FAutomationTestFramework::Get().EnqueueLatentCommand(
			MakeShared<BattleInfoRedesignTestsPrivate::FCaptureOnNextFrame>(
				[this, Class, Folder, State, ImageName]()
				{
					BattleInfoRedesignTestsPrivate::RenderAndCheckHP(
						*this, Class, Folder, State, ImageName,
						static_cast<float>(State.Pokemon.CurrentHP) / State.Pokemon.MaxHP);
				}));
	};
	FBattleInfoDisplayState State;
	State.Pokemon.PokemonName = FText::FromString(TEXT("Charizard"));
	State.Pokemon.SpeciesFormId = TEXT("Species.Charizard");
	State.Pokemon.Level = 50;
	State.Pokemon.CurrentHP = 37;
	State.Pokemon.MaxHP = 153;
	State.bShowPokemonExactHP = true;
	State.StatStages.Attack = -3;
	State.StatStages.SpecialAttack = 6;
	CheckRenderedHP(State, TEXT("ally.png"));
	for (const int32 CurrentHP : {0, 77, 153})
	{
		State.Pokemon.CurrentHP = CurrentHP;
		CheckRenderedHP(State, FString::Printf(TEXT("ally-hp-%d.png"), CurrentHP));
	}
	State.Pokemon.PokemonName = FText::FromString(TEXT("Pikachu"));
	State.Pokemon.SpeciesFormId = TEXT("Species.Pikachu");
	State.Pokemon.CurrentHP = 0;
	State.bShowPokemonExactHP = false;
	State.StatStages = FBattleInfoStatStagesDisplayState();
	CheckRenderedHP(State, TEXT("opponent-empty.png"));
	State.Pokemon.CurrentHP = 77;
	CheckRenderedHP(State, TEXT("opponent-damaged.png"));
	return true;
}

#endif
