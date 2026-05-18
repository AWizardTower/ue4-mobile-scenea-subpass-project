// Copyright Epic Games, Inc. All Rights Reserved.

#include "outline.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "LuokePipelineLibrary.h"
#include "LuokeStressCloneActor.h"
#include "Modules/ModuleManager.h"

namespace
{
void SetIntCVar(const TCHAR* Name, int32 Value)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		CVar->Set(Value, ECVF_SetByConsole);
	}
}

void SetFloatCVar(const TCHAR* Name, float Value)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		CVar->Set(Value, ECVF_SetByConsole);
	}
}

int32 GetIntCVar(const TCHAR* Name)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		return CVar->GetInt();
	}

	return 0;
}

UWorld* FindLuokeCommandWorld()
{
	if (!GEngine)
	{
		return nullptr;
	}

	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		UWorld* World = WorldContext.World();
		if (World && (World->WorldType == EWorldType::PIE || World->WorldType == EWorldType::Game))
		{
			return World;
		}
	}

	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		UWorld* World = WorldContext.World();
		if (World && World->WorldType == EWorldType::Editor)
		{
			return World;
		}
	}

	return nullptr;
}

UWorld* FindLuokeRuntimeWorld()
{
	if (!GEngine)
	{
		return nullptr;
	}

	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		UWorld* World = WorldContext.World();
		if (World && (World->WorldType == EWorldType::PIE || World->WorldType == EWorldType::Game))
		{
			return World;
		}
	}

	return nullptr;
}

bool IsLuokeStressActor(const AActor* Actor)
{
	return Actor && Actor->ActorHasTag(TEXT("LuokeStressGenerated"));
}

bool HasLuokeCloneablePrimitive(const AActor* Actor)
{
	if (!Actor)
	{
		return false;
	}

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);

	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (const UStaticMeshComponent* StaticMeshComponent = Cast<UStaticMeshComponent>(PrimitiveComponent))
		{
			if (StaticMeshComponent->GetStaticMesh())
			{
				return true;
			}
		}
		else if (const USkeletalMeshComponent* SkeletalMeshComponent = Cast<USkeletalMeshComponent>(PrimitiveComponent))
		{
			if (SkeletalMeshComponent->SkeletalMesh)
			{
				return true;
			}
		}
	}

	return false;
}

AActor* FindLuokeStressTemplateActor(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* Actor = *ActorIt;
		if (Actor
			&& Actor->ActorHasTag(TEXT("Character"))
			&& !IsLuokeStressActor(Actor)
			&& HasLuokeCloneablePrimitive(Actor))
		{
			return Actor;
		}
	}

	return nullptr;
}

int32 ClearLuokeStressClones(UWorld* World)
{
	if (!World)
	{
		return 0;
	}

	TArray<AActor*> ActorsToDestroy;
	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* Actor = *ActorIt;
		if (IsLuokeStressActor(Actor))
		{
			ActorsToDestroy.Add(Actor);
		}
	}

	for (AActor* Actor : ActorsToDestroy)
	{
		World->DestroyActor(Actor);
	}

	return ActorsToDestroy.Num();
}

int32 CountLuokeStressActors(UWorld* World)
{
	if (!World)
	{
		return 0;
	}

	int32 ActorCount = 0;
	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		if (IsLuokeStressActor(*ActorIt))
		{
			++ActorCount;
		}
	}

	return ActorCount;
}

int32 CountLuokeStressPrimitives(UWorld* World)
{
	if (!World)
	{
		return 0;
	}

	int32 PrimitiveCount = 0;
	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* Actor = *ActorIt;
		if (!IsLuokeStressActor(Actor))
		{
			continue;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		PrimitiveCount += PrimitiveComponents.Num();
	}

	return PrimitiveCount;
}

int32 ParseIntArg(const TArray<FString>& Args, int32 Index, int32 DefaultValue)
{
	return Args.IsValidIndex(Index) ? FCString::Atoi(*Args[Index]) : DefaultValue;
}

float ParseFloatArg(const TArray<FString>& Args, int32 Index, float DefaultValue)
{
	return Args.IsValidIndex(Index) ? FCString::Atof(*Args[Index]) : DefaultValue;
}

void SetLuokeScenePostprocessDefaults(int32 SceneEffectMode)
{
	SetIntCVar(TEXT("r.Luoke.SceneEffectMode"), SceneEffectMode);
	SetFloatCVar(TEXT("r.Luoke.FogStart"), 800.0f);
	SetFloatCVar(TEXT("r.Luoke.FogEnd"), 4500.0f);
	SetFloatCVar(TEXT("r.Luoke.FogDensity"), 1.0f);
	SetFloatCVar(TEXT("r.Luoke.FogColorR"), 0.72f);
	SetFloatCVar(TEXT("r.Luoke.FogColorG"), 0.80f);
	SetFloatCVar(TEXT("r.Luoke.FogColorB"), 0.90f);
	SetFloatCVar(TEXT("r.Luoke.TaggedFogWeight"), 0.65f);
	SetFloatCVar(TEXT("r.Luoke.GradeSaturation"), 0.85f);
	SetFloatCVar(TEXT("r.Luoke.GradeContrast"), 1.05f);
	SetFloatCVar(TEXT("r.Luoke.GradeTintR"), 0.90f);
	SetFloatCVar(TEXT("r.Luoke.GradeTintG"), 0.98f);
	SetFloatCVar(TEXT("r.Luoke.GradeTintB"), 1.08f);
	SetFloatCVar(TEXT("r.Luoke.TaggedGradeSaturation"), 1.05f);
	SetFloatCVar(TEXT("r.Luoke.TaggedGradeContrast"), 1.03f);
	SetFloatCVar(TEXT("r.Luoke.TaggedGradeTintR"), 1.06f);
	SetFloatCVar(TEXT("r.Luoke.TaggedGradeTintG"), 0.98f);
	SetFloatCVar(TEXT("r.Luoke.TaggedGradeTintB"), 0.92f);
}

void RunLuokePreset(ELuokeMobilePipelinePreset Preset)
{
	SetLuokeScenePostprocessDefaults(0);

	if (UWorld* World = FindLuokeCommandWorld())
	{
		const int32 UpdatedActorCount = ULuokePipelineLibrary::ApplyLuokePresetToTaggedActors(
			World,
			Preset,
			TEXT("Character"),
			TEXT("Effect"));
		UE_LOG(LogTemp, Display, TEXT("Luoke preset applied to %d tagged actors in world %s."), UpdatedActorCount, *World->GetName());
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Luoke preset applied without a world; tagged actors were not updated."));
	ULuokePipelineLibrary::ApplyLuokePipelinePreset(Preset);
}

void SetLuokeMaskVisualizeMode(int32 VisualizeMode)
{
	ULuokePipelineLibrary::SetLuokeMaskVisualizeMode(VisualizeMode);
}

void SetLuokeLegacyMobileTonemapperOverride(int32 bEnabled)
{
	const bool bEnableOverride = bEnabled != 0;
	SetIntCVar(TEXT("r.Luoke.ForceLegacyMobileTonemapper"), bEnableOverride ? 1 : 0);
	SetIntCVar(TEXT("r.Mobile.TonemapperFilm"), bEnableOverride ? 0 : 1);

	UE_LOG(LogTemp, Display, TEXT("Luoke legacy mobile tonemapper override %s. r.Mobile.TonemapperFilm=%d."),
		bEnableOverride ? TEXT("enabled") : TEXT("disabled"),
		bEnableOverride ? 0 : 1);
}

void RunLuokePresetWithMaskVisualizeMode(ELuokeMobilePipelinePreset Preset, int32 VisualizeMode)
{
	RunLuokePreset(Preset);
	SetLuokeMaskVisualizeMode(VisualizeMode);
}

void RunLuokeProfilePreset(ELuokeMobilePipelinePreset Preset)
{
	SetIntCVar(TEXT("r.Luoke.ForceLegacyMobileTonemapper"), 0);
	SetIntCVar(TEXT("r.Mobile.TonemapperFilm"), 1);
	SetIntCVar(TEXT("r.Luoke.MaskApplyStage"), 1);
	SetIntCVar(TEXT("r.Luoke.SubpassChainMode"), 0);
	SetLuokeScenePostprocessDefaults(0);
	ULuokePipelineLibrary::SetLuokeMaskVisualizeMode(0);
	RunLuokePreset(Preset);
	ULuokePipelineLibrary::SetLuokeMaskApplyStage(1);
	SetLuokeScenePostprocessDefaults(0);
	ULuokePipelineLibrary::SetLuokeMaskVisualizeMode(0);

	UE_LOG(LogTemp, Display, TEXT("Luoke profile preset applied with Film tonemapper: ForceLegacyMobileTonemapper=0 MobileTonemapperFilm=1."));
}

void RunLuokeEffectsPreset(ELuokeMobilePipelinePreset Preset)
{
	SetIntCVar(TEXT("r.Luoke.ForceLegacyMobileTonemapper"), 0);
	SetIntCVar(TEXT("r.Mobile.TonemapperFilm"), 1);
	SetIntCVar(TEXT("r.SeparateTranslucency"), 1);
	SetIntCVar(TEXT("r.SeparateTranslucencyScreenPercentage"), 100);
	SetIntCVar(TEXT("r.Luoke.SubpassChainMode"), 0);
	SetLuokeScenePostprocessDefaults(0);

	if (UWorld* World = FindLuokeCommandWorld())
	{
		const int32 UpdatedActorCount = ULuokePipelineLibrary::ApplyLuokeEffectsPresetToTaggedActors(
			World,
			Preset,
			TEXT("Character"),
			TEXT("Effect"));
		SetFloatCVar(TEXT("r.Luoke.SceneDarkenFactor"), 0.0f);
		ULuokePipelineLibrary::SetLuokeMaskVisualizeMode(0);
		UE_LOG(LogTemp, Display, TEXT("Luoke effects preset applied to %d character actor(s) in world %s. Scene darken factor forced to 0 for observation. Effect tag is validated separately and is not written into SceneColor.A."), UpdatedActorCount, *World->GetName());
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Luoke effects preset applied without a world; tagged actors were not updated."));
	ULuokePipelineLibrary::ApplyLuokePipelinePreset(Preset);
	ULuokePipelineLibrary::SetLuokeMaskApplyStage(2);
	SetLuokeScenePostprocessDefaults(0);
	SetFloatCVar(TEXT("r.Luoke.SceneDarkenFactor"), 0.0f);
	ULuokePipelineLibrary::SetLuokeMaskVisualizeMode(0);
}

void RunLuokeSubpassSceneA()
{
	SetIntCVar(TEXT("r.Luoke.ForceLegacyMobileTonemapper"), 0);
	SetIntCVar(TEXT("r.Mobile.TonemapperFilm"), 1);
	SetIntCVar(TEXT("r.SeparateTranslucency"), 1);
	SetIntCVar(TEXT("r.SeparateTranslucencyScreenPercentage"), 100);
	SetIntCVar(TEXT("r.Luoke.SubpassChainMode"), 0);
	SetLuokeScenePostprocessDefaults(0);

	if (UWorld* World = FindLuokeCommandWorld())
	{
		const int32 UpdatedActorCount = ULuokePipelineLibrary::ApplyLuokeEffectsPresetToTaggedActors(
			World,
			ELuokeMobilePipelinePreset::SceneColorAlphaOptimized,
			TEXT("Character"),
			TEXT("Effect"));
		ULuokePipelineLibrary::SetLuokeMaskApplyStage(3);
		SetFloatCVar(TEXT("r.Luoke.SceneDarkenFactor"), 0.0f);
		SetIntCVar(TEXT("r.Luoke.DebugView"), 1);
		UE_LOG(LogTemp, Display, TEXT("Luoke Vulkan subpass SceneColor.A preset applied to %d character actor(s) in world %s. Stage 3 falls back to the stage 2 full-screen pass on non-Android-Vulkan platforms."), UpdatedActorCount, *World->GetName());
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Luoke Vulkan subpass SceneColor.A preset applied without a world; tagged actors were not updated."));
	ULuokePipelineLibrary::ApplyLuokePipelinePreset(ELuokeMobilePipelinePreset::SceneColorAlphaOptimized);
	ULuokePipelineLibrary::SetLuokeMaskApplyStage(3);
	SetLuokeScenePostprocessDefaults(0);
	SetFloatCVar(TEXT("r.Luoke.SceneDarkenFactor"), 0.0f);
	SetIntCVar(TEXT("r.Luoke.DebugView"), 1);
}

void RunLuokeScenePostprocess(bool bUseSubpass, int32 SceneEffectMode, bool bUseSubpassChain = false)
{
	SetIntCVar(TEXT("r.Luoke.ForceLegacyMobileTonemapper"), 0);
	SetIntCVar(TEXT("r.Mobile.TonemapperFilm"), 1);
	SetIntCVar(TEXT("r.SeparateTranslucency"), 1);
	SetIntCVar(TEXT("r.SeparateTranslucencyScreenPercentage"), 100);
	SetIntCVar(TEXT("r.Luoke.SubpassChainMode"), bUseSubpassChain ? 1 : 0);
	SetLuokeScenePostprocessDefaults(SceneEffectMode);

	if (UWorld* World = FindLuokeCommandWorld())
	{
		const int32 UpdatedActorCount = ULuokePipelineLibrary::ApplyLuokeEffectsPresetToTaggedActors(
			World,
			ELuokeMobilePipelinePreset::SceneColorAlphaOptimized,
			TEXT("Character"),
			TEXT("Effect"));
		ULuokePipelineLibrary::SetLuokeMaskApplyStage(bUseSubpass ? 3 : 2);
		SetFloatCVar(TEXT("r.Luoke.SceneDarkenFactor"), 0.55f);
		SetIntCVar(TEXT("r.Luoke.DebugView"), 1);
		UE_LOG(LogTemp, Display, TEXT("Luoke scene postprocess preset applied to %d character actor(s) in world %s. Stage=%d SceneEffectMode=%d SubpassChainMode=%d."), UpdatedActorCount, *World->GetName(), bUseSubpass ? 3 : 2, SceneEffectMode, bUseSubpassChain ? 1 : 0);
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Luoke scene postprocess preset applied without a world; tagged actors were not updated."));
	ULuokePipelineLibrary::ApplyLuokePipelinePreset(ELuokeMobilePipelinePreset::SceneColorAlphaOptimized);
	ULuokePipelineLibrary::SetLuokeMaskApplyStage(bUseSubpass ? 3 : 2);
	SetFloatCVar(TEXT("r.Luoke.SceneDarkenFactor"), 0.55f);
	SetIntCVar(TEXT("r.Luoke.DebugView"), 1);
}

void RunLuokeSubpassChainSceneA()
{
	RunLuokeSubpassSceneA();
	SetIntCVar(TEXT("r.Luoke.SubpassChainMode"), 1);
	UE_LOG(LogTemp, Display, TEXT("Luoke subpass chain SceneColor.A preset enabled. Non-Android-Vulkan platforms fall back to the stable stage 3 path."));
}

void RunLuokeEffectsPostprocess()
{
	RunLuokeScenePostprocess(false, 1);
}

void RunLuokeSubpassPostprocess()
{
	RunLuokeScenePostprocess(true, 1);
}

void RunLuokeSubpassChainPostprocess()
{
	RunLuokeScenePostprocess(true, 1, true);
}

void RunLuokeSubpassFogDebug()
{
	RunLuokeScenePostprocess(true, 2);
}

void RunLuokeSubpassChainFogDebug()
{
	RunLuokeScenePostprocess(true, 2, true);
}

void RunLuokeEffectsTintFog()
{
	RunLuokeScenePostprocess(false, 3);
}

void RunLuokeSubpassTintFog()
{
	RunLuokeScenePostprocess(true, 3);
}

void RunLuokeSubpassChainTintFog()
{
	RunLuokeScenePostprocess(true, 3, true);
}

void ValidateLuokeEffects()
{
	if (UWorld* World = FindLuokeCommandWorld())
	{
		ULuokePipelineLibrary::ValidateLuokeEffectActors(World, TEXT("Effect"));
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Luoke effect validation skipped: no PIE/Game/Editor world found."));
}

void RunLuokeStressSpawn(const TArray<FString>& Args)
{
	UWorld* World = FindLuokeRuntimeWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("Luoke stress spawn skipped: no PIE/Game/runtime world found. Run PIE, Mobile Preview, or packaged game first to avoid modifying the editor map."));
		return;
	}

	AActor* TemplateActor = FindLuokeStressTemplateActor(World);
	if (!TemplateActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("Luoke stress spawn failed: no non-generated actor with tag 'Character' and StaticMesh/SkeletalMesh components was found."));
		return;
	}

	const int32 RequestedCount = FMath::Max(0, ParseIntArg(Args, 0, 20));
	const int32 CloneCount = FMath::Clamp(RequestedCount, 0, 300);
	const int32 Columns = FMath::Clamp(ParseIntArg(Args, 1, 10), 1, 50);
	const float Spacing = FMath::Clamp(ParseFloatArg(Args, 2, 180.0f), 50.0f, 2000.0f);

	const int32 ClearedCount = ClearLuokeStressClones(World);
	if (CloneCount == 0)
	{
		UE_LOG(LogTemp, Display, TEXT("Luoke stress spawn count is 0. Cleared %d existing generated actor(s)."), ClearedCount);
		return;
	}

	const FVector Origin = TemplateActor->GetActorLocation();
	const FVector Forward = TemplateActor->GetActorForwardVector();
	const FVector Right = TemplateActor->GetActorRightVector();
	const FRotator Rotation = TemplateActor->GetActorRotation();
	const FVector Scale = TemplateActor->GetActorScale3D();

	int32 SpawnedActorCount = 0;
	int32 SpawnedPrimitiveCount = 0;

	for (int32 CloneIndex = 0; CloneIndex < CloneCount; ++CloneIndex)
	{
		const int32 Row = CloneIndex / Columns;
		const int32 Column = CloneIndex % Columns;
		const float CenteredColumn = static_cast<float>(Column) - (static_cast<float>(Columns - 1) * 0.5f);
		const FVector Location = Origin + Forward * (static_cast<float>(Row + 1) * Spacing) + Right * (CenteredColumn * Spacing);

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParameters.Name = MakeUniqueObjectName(World, ALuokeStressCloneActor::StaticClass(), TEXT("LuokeStressClone"));

		ALuokeStressCloneActor* CloneActor = World->SpawnActor<ALuokeStressCloneActor>(
			ALuokeStressCloneActor::StaticClass(),
			FTransform(Rotation, Location, Scale),
			SpawnParameters);

		if (!CloneActor)
		{
			continue;
		}

		const int32 PrimitiveCount = CloneActor->InitializeFromTemplate(TemplateActor);
		if (PrimitiveCount == 0)
		{
			World->DestroyActor(CloneActor);
			continue;
		}

		++SpawnedActorCount;
		SpawnedPrimitiveCount += PrimitiveCount;
	}

	UE_LOG(LogTemp, Display, TEXT("Luoke stress spawned %d/%d clone actor(s), %d primitive component(s), from template %s. Cleared=%d Columns=%d Spacing=%.1f Requested=%d."),
		SpawnedActorCount,
		CloneCount,
		SpawnedPrimitiveCount,
		*TemplateActor->GetName(),
		ClearedCount,
		Columns,
		Spacing,
		RequestedCount);
}

void RunLuokeStressClear()
{
	UWorld* World = FindLuokeRuntimeWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("Luoke stress clear skipped: no PIE/Game/runtime world found."));
		return;
	}

	const int32 ClearedCount = ClearLuokeStressClones(World);
	UE_LOG(LogTemp, Display, TEXT("Luoke stress cleared %d generated actor(s)."), ClearedCount);
}

void RunLuokeStressInfo()
{
	UWorld* World = FindLuokeRuntimeWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("Luoke stress info skipped: no PIE/Game/runtime world found."));
		return;
	}

	AActor* TemplateActor = FindLuokeStressTemplateActor(World);
	const int32 StressActorCount = CountLuokeStressActors(World);
	const int32 StressPrimitiveCount = CountLuokeStressPrimitives(World);

	UE_LOG(LogTemp, Display, TEXT("Luoke stress info: Template=%s GeneratedActors=%d GeneratedPrimitives=%d MobilePipelineMode=%d MaskApplyStage=%d DebugView=%d."),
		TemplateActor ? *TemplateActor->GetName() : TEXT("<none>"),
		StressActorCount,
		StressPrimitiveCount,
		GetIntCVar(TEXT("r.Luoke.MobilePipelineMode")),
		GetIntCVar(TEXT("r.Luoke.MaskApplyStage")),
		GetIntCVar(TEXT("r.Luoke.DebugView")));
}

static FAutoConsoleCommand CmdLuokeStock(
	TEXT("luoke_stock"),
	TEXT("Switch to stock UE mobile pipeline."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePreset, ELuokeMobilePipelinePreset::StockUE));

static FAutoConsoleCommand CmdLuokeCustomDepth(
	TEXT("luoke_customdepth"),
	TEXT("Switch to Luoke CustomDepth/CustomStencil baseline."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePreset, ELuokeMobilePipelinePreset::CustomDepthBaseline));

static FAutoConsoleCommand CmdLuokeSceneA(
	TEXT("luoke_scenea"),
	TEXT("Switch to Luoke RGB10A2 SceneColor.A optimized path."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePreset, ELuokeMobilePipelinePreset::SceneColorAlphaOptimized));

static FAutoConsoleCommand CmdLuokeCompare(
	TEXT("luoke_compare"),
	TEXT("Switch to Luoke compare/debug path."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePreset, ELuokeMobilePipelinePreset::CompareDebug));

static FAutoConsoleCommand CmdLuokeRGB10A2NoEncode(
	TEXT("luoke_rgb10a2_noencode"),
	TEXT("Switch to Luoke RGB10A2 no-encode problem repro path."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePreset, ELuokeMobilePipelinePreset::RGB10A2NoEncode));

static FAutoConsoleCommand CmdLuokeRGB10A2ScaleEncode(
	TEXT("luoke_rgb10a2_scale"),
	TEXT("Switch to Luoke RGB10A2 scale-encode path from the video."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePreset, ELuokeMobilePipelinePreset::RGB10A2ScaleEncode));

static FAutoConsoleCommand CmdLuokeRGB10A2SqrtEncode(
	TEXT("luoke_rgb10a2_sqrt"),
	TEXT("Switch to Luoke RGB10A2 sqrt-encode path from the video."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePreset, ELuokeMobilePipelinePreset::RGB10A2SqrtEncode));

static FAutoConsoleCommand CmdLuokeMaskDarken(
	TEXT("luoke_mask_darken"),
	TEXT("Use Luoke mask effect as scene darkening."),
	FConsoleCommandDelegate::CreateStatic(&SetLuokeMaskVisualizeMode, 0));

static FAutoConsoleCommand CmdLuokeMaskColor(
	TEXT("luoke_mask_color"),
	TEXT("Use Luoke mask effect as false-color class visualization."),
	FConsoleCommandDelegate::CreateStatic(&SetLuokeMaskVisualizeMode, 1));

static FAutoConsoleCommand CmdLuokeMaskProbe(
	TEXT("luoke_mask_probe"),
	TEXT("Use Luoke mask effect as full-screen magenta branch probe."),
	FConsoleCommandDelegate::CreateStatic(&SetLuokeMaskVisualizeMode, 2));

static FAutoConsoleCommand CmdLuokeCustomDepthColor(
	TEXT("luoke_customdepth_color"),
	TEXT("Switch to Luoke CustomDepth baseline and show false-color stencil classes."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePresetWithMaskVisualizeMode, ELuokeMobilePipelinePreset::CustomDepthBaseline, 1));

static FAutoConsoleCommand CmdLuokeCustomDepthProbe(
	TEXT("luoke_customdepth_probe"),
	TEXT("Switch to Luoke CustomDepth baseline and show the fullscreen branch probe."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePresetWithMaskVisualizeMode, ELuokeMobilePipelinePreset::CustomDepthBaseline, 2));

static FAutoConsoleCommand CmdLuokeSceneAColor(
	TEXT("luoke_scenea_color"),
	TEXT("Switch to Luoke SceneColor.A optimized path and show false-color classes."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePresetWithMaskVisualizeMode, ELuokeMobilePipelinePreset::SceneColorAlphaOptimized, 1));

static FAutoConsoleCommand CmdLuokeCompareColor(
	TEXT("luoke_compare_color"),
	TEXT("Switch to Luoke compare path and show false-color matching classes."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokePresetWithMaskVisualizeMode, ELuokeMobilePipelinePreset::CompareDebug, 1));

static FAutoConsoleCommand CmdLuokeProfileCustomDepth(
	TEXT("luoke_profile_customdepth"),
	TEXT("Switch to Luoke CustomDepth baseline for fair Film tonemapper profiling."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeProfilePreset, ELuokeMobilePipelinePreset::CustomDepthBaseline));

static FAutoConsoleCommand CmdLuokeProfileSceneA(
	TEXT("luoke_profile_scenea"),
	TEXT("Switch to Luoke SceneColor.A optimized path for fair Film tonemapper profiling."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeProfilePreset, ELuokeMobilePipelinePreset::SceneColorAlphaOptimized));

static FAutoConsoleCommand CmdLuokeEffectsSceneA(
	TEXT("luoke_effects_scenea"),
	TEXT("Switch to Luoke SceneColor.A path that applies the mask after normal translucency and before mobile separate translucency."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeEffectsPreset, ELuokeMobilePipelinePreset::SceneColorAlphaOptimized));

static FAutoConsoleCommand CmdLuokeEffectsCustomDepth(
	TEXT("luoke_effects_customdepth"),
	TEXT("Switch to Luoke CustomDepth baseline using the after-translucency mask pass."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeEffectsPreset, ELuokeMobilePipelinePreset::CustomDepthBaseline));

static FAutoConsoleCommand CmdLuokeEffectsCompare(
	TEXT("luoke_effects_compare"),
	TEXT("Switch to Luoke compare path using the after-translucency mask pass."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeEffectsPreset, ELuokeMobilePipelinePreset::CompareDebug));

static FAutoConsoleCommand CmdLuokeSubpassSceneA(
	TEXT("luoke_subpass_scenea"),
	TEXT("Switch to Luoke SceneColor.A Android Vulkan subpass prototype; non-native platforms fall back to stage 2."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeSubpassSceneA));

static FAutoConsoleCommand CmdLuokeSubpassChainSceneA(
	TEXT("luoke_subpass_chain_scenea"),
	TEXT("Switch to Luoke SceneColor.A subpass chain prototype with separate translucency composite; non-native platforms fall back to stage 3."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeSubpassChainSceneA));

static FAutoConsoleCommand CmdLuokeEffectsPostprocess(
	TEXT("luoke_effects_postprocess"),
	TEXT("Switch to Luoke stage 2 full-screen simplified scene grading and postprocess fog."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeEffectsPostprocess));

static FAutoConsoleCommand CmdLuokeSubpassPostprocess(
	TEXT("luoke_subpass_postprocess"),
	TEXT("Switch to Luoke stage 3 Vulkan subpass simplified scene grading and postprocess fog."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeSubpassPostprocess));

static FAutoConsoleCommand CmdLuokeSubpassChainPostprocess(
	TEXT("luoke_subpass_chain_postprocess"),
	TEXT("Switch to Luoke stage 4 subpass chain simplified scene grading and postprocess fog."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeSubpassChainPostprocess));

static FAutoConsoleCommand CmdLuokeSubpassFogDebug(
	TEXT("luoke_subpass_fogdebug"),
	TEXT("Switch to Luoke stage 3 Vulkan subpass fog-factor debug view."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeSubpassFogDebug));

static FAutoConsoleCommand CmdLuokeSubpassChainFogDebug(
	TEXT("luoke_subpass_chain_fogdebug"),
	TEXT("Switch to Luoke stage 4 subpass chain fog-factor debug view."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeSubpassChainFogDebug));

static FAutoConsoleCommand CmdLuokeEffectsTintFog(
	TEXT("luoke_effects_tintfog"),
	TEXT("Switch to Luoke stage 2 full-screen class tint and fog debug view: scene blue, tagged pixels red."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeEffectsTintFog));

static FAutoConsoleCommand CmdLuokeSubpassTintFog(
	TEXT("luoke_subpass_tintfog"),
	TEXT("Switch to Luoke stage 3 Vulkan subpass class tint and fog debug view: scene blue, tagged pixels red."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeSubpassTintFog));

static FAutoConsoleCommand CmdLuokeSubpassChainTintFog(
	TEXT("luoke_subpass_chain_tintfog"),
	TEXT("Switch to Luoke stage 4 subpass chain class tint and fog debug view: scene blue, tagged pixels red."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeSubpassChainTintFog));

static FAutoConsoleCommand CmdLuokeValidateEffects(
	TEXT("luoke_validate_effects"),
	TEXT("Log Effect-tagged actors and whether their materials are routed through Mobile Separate Translucency."),
	FConsoleCommandDelegate::CreateStatic(&ValidateLuokeEffects));

static FAutoConsoleCommand CmdLuokeStressSpawn(
	TEXT("luoke_stress_spawn"),
	TEXT("Spawn runtime-only lightweight render clones from the first Character-tagged actor. Usage: luoke_stress_spawn <Count> [Columns=10] [Spacing=180]."),
	FConsoleCommandWithArgsDelegate::CreateStatic(&RunLuokeStressSpawn));

static FAutoConsoleCommand CmdLuokeStressClear(
	TEXT("luoke_stress_clear"),
	TEXT("Clear all runtime Luoke stress clone actors."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeStressClear));

static FAutoConsoleCommand CmdLuokeStressInfo(
	TEXT("luoke_stress_info"),
	TEXT("Log Luoke stress clone counts and current Luoke profile CVars."),
	FConsoleCommandDelegate::CreateStatic(&RunLuokeStressInfo));

static FAutoConsoleCommand CmdLuokeForceMobileTonemapOn(
	TEXT("luoke_force_mobile_tonemap_on"),
	TEXT("Enable Luoke override that forces classification debug presets to r.Mobile.TonemapperFilm=0."),
	FConsoleCommandDelegate::CreateStatic(&SetLuokeLegacyMobileTonemapperOverride, 1));

static FAutoConsoleCommand CmdLuokeForceMobileTonemapOff(
	TEXT("luoke_force_mobile_tonemap_off"),
	TEXT("Disable Luoke tonemapper override and restore r.Mobile.TonemapperFilm=1."),
	FConsoleCommandDelegate::CreateStatic(&SetLuokeLegacyMobileTonemapperOverride, 0));
}

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, outline, "outline");
