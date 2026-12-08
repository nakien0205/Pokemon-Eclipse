#include "UI/BattleMoveEffectPresenterActor.h"

#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"

const FName ABattleMoveEffectPresenterActor::PresenterActorTag(
	TEXT("Battle.MoveEffect.Presenter"));

namespace BattleMoveEffectPresenterActorPrivate
{
EBattleMoveEffectAttackerSide ToAttackerSide(const EBattleSide Side)
{
	return Side == EBattleSide::Player
		? EBattleMoveEffectAttackerSide::Player
		: EBattleMoveEffectAttackerSide::Opponent;
}

bool IsCompleteBinding(const FBattleMoveEffectBinding& Binding)
{
	if (Binding.MoveName.IsNone() || Binding.DurationSeconds <= 0.0f
		|| Binding.EffectActors.IsEmpty())
	{
		return false;
	}
	for (const TObjectPtr<AActor>& EffectActor : Binding.EffectActors)
	{
		if (!IsValid(EffectActor))
		{
			return false;
		}
	}
	return true;
}

bool IsPlayableShot(const FBattleMoveEffectShot& Shot, const float DurationSeconds)
{
	return IsValid(Shot.Camera) && Shot.StartSeconds > 0.0f
		&& Shot.StartSeconds < DurationSeconds;
}

bool UsesCamera(const FBattleMoveEffectBinding& Binding)
{
	return IsValid(Binding.EffectCamera)
		|| Binding.FollowUpShots.ContainsByPredicate(
			[&Binding](const FBattleMoveEffectShot& Shot)
			{
				return IsPlayableShot(Shot, Binding.DurationSeconds);
			});
}
}

ABattleMoveEffectPresenterActor::ABattleMoveEffectPresenterActor()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("PresenterRoot"));
	Tags.AddUnique(PresenterActorTag);
}

void ABattleMoveEffectPresenterActor::BeginPlay()
{
	Super::BeginPlay();
	for (const FBattleMoveEffectBinding& Binding : Effects)
	{
		SetBindingActive(Binding, false);
	}
}

void ABattleMoveEffectPresenterActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelEffect();
	Super::EndPlay(EndPlayReason);
}

bool ABattleMoveEffectPresenterActor::HasEffect(
	const FName MoveName,
	const EBattleSide AttackerSide) const
{
	return FindBindingIndex(MoveName, AttackerSide) != INDEX_NONE;
}

bool ABattleMoveEffectPresenterActor::TryBeginEffect(
	const FName MoveName,
	const EBattleSide AttackerSide,
	APlayerController* ViewController,
	FSimpleDelegate OnFinished)
{
	using namespace BattleMoveEffectPresenterActorPrivate;
	UWorld* World = GetWorld();
	const int32 BindingIndex = FindBindingIndex(MoveName, AttackerSide);
	if (!World || IsEffectActive() || BindingIndex == INDEX_NONE)
	{
		return false;
	}

	const FBattleMoveEffectBinding& Binding = Effects[BindingIndex];
	ActiveBindingIndex = BindingIndex;
	FinishedDelegate = MoveTemp(OnFinished);
	SetBindingActive(Binding, true);
	if (IsValid(ViewController) && UsesCamera(Binding))
	{
		EffectViewController = ViewController;
		PreviousViewTarget = ViewController->GetViewTarget();
		if (IsValid(Binding.EffectCamera))
		{
			ViewController->SetViewTargetWithBlend(
				Binding.EffectCamera, Binding.CameraBlendSeconds);
		}
		ScheduleFollowUpShots(Binding);
	}
	World->GetTimerManager().SetTimer(
		FinishTimerHandle,
		FTimerDelegate::CreateUObject(this, &ABattleMoveEffectPresenterActor::FinishEffect),
		Binding.DurationSeconds,
		false);
	return true;
}

void ABattleMoveEffectPresenterActor::CancelEffect()
{
	FinishedDelegate.Unbind();
	StopActiveEffect();
}

void ABattleMoveEffectPresenterActor::FinishEffect()
{
	if (!IsEffectActive())
	{
		return;
	}
	const FSimpleDelegate Finished = MoveTemp(FinishedDelegate);
	FinishedDelegate.Unbind();
	StopActiveEffect();
	Finished.ExecuteIfBound();
}

int32 ABattleMoveEffectPresenterActor::FindBindingIndex(
	const FName MoveName,
	const EBattleSide AttackerSide) const
{
	using namespace BattleMoveEffectPresenterActorPrivate;
	if (MoveName.IsNone())
	{
		return INDEX_NONE;
	}
	const EBattleMoveEffectAttackerSide Side = ToAttackerSide(AttackerSide);
	return Effects.IndexOfByPredicate(
		[MoveName, Side](const FBattleMoveEffectBinding& Binding)
		{
			return Binding.MoveName == MoveName && Binding.AttackerSide == Side
				&& IsCompleteBinding(Binding);
		});
}

void ABattleMoveEffectPresenterActor::SetBindingActive(
	const FBattleMoveEffectBinding& Binding,
	const bool bActive) const
{
	const UWorld* World = GetWorld();
	const float StartSeconds = World ? World->GetTimeSeconds() : 0.0f;
	for (const TObjectPtr<AActor>& EffectActor : Binding.EffectActors)
	{
		if (!IsValid(EffectActor))
		{
			continue;
		}
		// Runtime-only gate: the actor stays visible in the level editor.
		EffectActor->SetActorHiddenInGame(!bActive);
		TInlineComponentArray<UFXSystemComponent*> EffectComponents(EffectActor);
		for (UFXSystemComponent* EffectComponent : EffectComponents)
		{
			if (!bActive)
			{
				EffectComponent->DeactivateImmediate();
				continue;
			}
			if (!StartTimeParameterName.IsNone())
			{
				EffectComponent->SetFloatParameter(StartTimeParameterName, StartSeconds);
			}
			if (!DurationParameterName.IsNone())
			{
				EffectComponent->SetFloatParameter(
					DurationParameterName, Binding.DurationSeconds);
			}
			EffectComponent->Activate(true);
		}
	}
}

void ABattleMoveEffectPresenterActor::ScheduleFollowUpShots(
	const FBattleMoveEffectBinding& Binding)
{
	using namespace BattleMoveEffectPresenterActorPrivate;
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (int32 ShotIndex = 0; ShotIndex < Binding.FollowUpShots.Num(); ++ShotIndex)
	{
		const FBattleMoveEffectShot& Shot = Binding.FollowUpShots[ShotIndex];
		if (!IsPlayableShot(Shot, Binding.DurationSeconds))
		{
			continue;
		}
		World->GetTimerManager().SetTimer(
			ShotTimerHandles.AddDefaulted_GetRef(),
			FTimerDelegate::CreateUObject(
				this, &ABattleMoveEffectPresenterActor::ShowFollowUpShot, ShotIndex),
			Shot.StartSeconds,
			false);
	}
}

void ABattleMoveEffectPresenterActor::ShowFollowUpShot(const int32 ShotIndex)
{
	APlayerController* ViewController = EffectViewController.Get();
	if (!ViewController || !Effects.IsValidIndex(ActiveBindingIndex))
	{
		return;
	}
	const TArray<FBattleMoveEffectShot>& Shots = Effects[ActiveBindingIndex].FollowUpShots;
	if (Shots.IsValidIndex(ShotIndex) && IsValid(Shots[ShotIndex].Camera))
	{
		ViewController->SetViewTargetWithBlend(
			Shots[ShotIndex].Camera, Shots[ShotIndex].BlendSeconds);
	}
}

void ABattleMoveEffectPresenterActor::StopActiveEffect()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FinishTimerHandle);
		for (FTimerHandle& ShotTimerHandle : ShotTimerHandles)
		{
			World->GetTimerManager().ClearTimer(ShotTimerHandle);
		}
	}
	ShotTimerHandles.Reset();
	if (Effects.IsValidIndex(ActiveBindingIndex))
	{
		SetBindingActive(Effects[ActiveBindingIndex], false);
	}
	ActiveBindingIndex = INDEX_NONE;
	APlayerController* ViewController = EffectViewController.Get();
	AActor* ViewTarget = PreviousViewTarget.Get();
	if (ViewController && ViewTarget)
	{
		ViewController->SetViewTarget(ViewTarget);
	}
	EffectViewController.Reset();
	PreviousViewTarget.Reset();
}
