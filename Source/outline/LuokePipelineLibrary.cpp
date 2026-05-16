// Copyright Epic Games, Inc. All Rights Reserved.

#include "LuokePipelineLibrary.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialRelevance.h"

namespace
{
TAutoConsoleVariable<int32> CVarLuokeForceLegacyMobileTonemapper(
	TEXT("r.Luoke.ForceLegacyMobileTonemapper"),
	0,
	TEXT("Force Luoke classification presets to use the legacy mobile tonemapper path.\n")
	TEXT("0: Do not touch r.Mobile.TonemapperFilm.\n")
	TEXT("1: Set r.Mobile.TonemapperFilm=0 for CustomDepth/SceneColorA/Compare debug modes."),
	ECVF_Default);

void SetLuokeIntCVar(const TCHAR* Name, int32 Value)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		CVar->Set(Value, ECVF_SetByConsole);
	}
}

void SetLuokeFloatCVar(const TCHAR* Name, float Value)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		CVar->Set(Value, ECVF_SetByConsole);
	}
}

int32 GetLuokeIntCVarValue(const TCHAR* Name)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		return CVar->GetInt();
	}

	return 0;
}

float GetLuokeFloatCVarValue(const TCHAR* Name)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		return CVar->GetFloat();
	}

	return 0.0f;
}

const TCHAR* GetLuokePresetName(ELuokeMobilePipelinePreset Preset)
{
	switch (Preset)
	{
	case ELuokeMobilePipelinePreset::CustomDepthBaseline:
		return TEXT("CustomDepthBaseline");
	case ELuokeMobilePipelinePreset::SceneColorAlphaOptimized:
		return TEXT("SceneColorAlphaOptimized");
	case ELuokeMobilePipelinePreset::CompareDebug:
		return TEXT("CompareDebug");
	case ELuokeMobilePipelinePreset::RGB10A2NoEncode:
		return TEXT("RGB10A2NoEncode");
	case ELuokeMobilePipelinePreset::RGB10A2ScaleEncode:
		return TEXT("RGB10A2ScaleEncode");
	case ELuokeMobilePipelinePreset::RGB10A2SqrtEncode:
		return TEXT("RGB10A2SqrtEncode");
	case ELuokeMobilePipelinePreset::StockUE:
	default:
		return TEXT("StockUE");
	}
}

int32 GetLuokeMaskVisualizeModeFromDebugView(int32 DebugView)
{
	if (DebugView >= 7 && DebugView <= 9)
	{
		return 2;
	}

	if (DebugView >= 4 && DebugView <= 6)
	{
		return 1;
	}

	return 0;
}

int32 ToPipelineMode(ELuokeMobilePipelinePreset Preset)
{
	switch (Preset)
	{
	case ELuokeMobilePipelinePreset::CustomDepthBaseline:
		return 1;
	case ELuokeMobilePipelinePreset::SceneColorAlphaOptimized:
		return 2;
	case ELuokeMobilePipelinePreset::CompareDebug:
		return 3;
	case ELuokeMobilePipelinePreset::RGB10A2NoEncode:
		return 4;
	case ELuokeMobilePipelinePreset::RGB10A2ScaleEncode:
		return 5;
	case ELuokeMobilePipelinePreset::RGB10A2SqrtEncode:
		return 6;
	case ELuokeMobilePipelinePreset::StockUE:
	default:
		return 0;
	}
}

int32 ToDebugView(ELuokeMobilePipelinePreset Preset, int32 VisualizeMode)
{
	int32 BaseDebugView = 0;

	switch (Preset)
	{
	case ELuokeMobilePipelinePreset::CustomDepthBaseline:
		BaseDebugView = 2;
		break;
	case ELuokeMobilePipelinePreset::SceneColorAlphaOptimized:
		BaseDebugView = 1;
		break;
	case ELuokeMobilePipelinePreset::CompareDebug:
		BaseDebugView = 3;
		break;
	case ELuokeMobilePipelinePreset::RGB10A2NoEncode:
	case ELuokeMobilePipelinePreset::RGB10A2ScaleEncode:
	case ELuokeMobilePipelinePreset::RGB10A2SqrtEncode:
	case ELuokeMobilePipelinePreset::StockUE:
	default:
		return 0;
	}

	return BaseDebugView + FMath::Clamp(VisualizeMode, 0, 2) * 3;
}

bool PresetNeedsCustomDepth(ELuokeMobilePipelinePreset Preset)
{
	return Preset == ELuokeMobilePipelinePreset::CustomDepthBaseline || Preset == ELuokeMobilePipelinePreset::CompareDebug;
}

bool PresetUsesLuokeClassificationDebugPath(ELuokeMobilePipelinePreset Preset)
{
	return Preset == ELuokeMobilePipelinePreset::CustomDepthBaseline
		|| Preset == ELuokeMobilePipelinePreset::SceneColorAlphaOptimized
		|| Preset == ELuokeMobilePipelinePreset::CompareDebug;
}

UWorld* GetLuokeWorld(UObject* WorldContextObject)
{
	return GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
}

int32 ResetLuokeSceneClassWorld(UWorld* World)
{
	if (!World)
	{
		return 0;
	}

	int32 ResetComponentCount = 0;
	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* Actor = *ActorIt;
		if (!Actor)
		{
			continue;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);

		for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
		{
			if (!PrimitiveComponent)
			{
				continue;
			}

			PrimitiveComponent->SetCustomPrimitiveDataFloat(0, 0.0f);
			PrimitiveComponent->SetRenderCustomDepth(false);
			PrimitiveComponent->SetCustomDepthStencilValue(0);
			++ResetComponentCount;
		}
	}

	return ResetComponentCount;
}
}

void ULuokePipelineLibrary::ApplyLuokePipelinePreset(ELuokeMobilePipelinePreset Preset)
{
	const int32 Mode = ToPipelineMode(Preset);
	const int32 VisualizeMode = GetLuokeMaskVisualizeModeFromDebugView(GetLuokeIntCVarValue(TEXT("r.Luoke.DebugView")));
	const bool bUseRGB10A2SceneColor = Mode == 2 || Mode == 3 || Mode == 4 || Mode == 5 || Mode == 6;

	SetLuokeIntCVar(TEXT("r.Luoke.MobilePipelineMode"), Mode);
	SetLuokeFloatCVar(TEXT("r.Luoke.HDRRange"), Mode == 5 || Mode == 6 ? 32.0f : 8.0f);
	SetLuokeFloatCVar(TEXT("r.Luoke.SceneDarkenFactor"), 0.15f);
	SetLuokeIntCVar(TEXT("r.Luoke.SceneClassDataIndex"), 0);
	SetLuokeIntCVar(TEXT("r.Luoke.ForceSceneColorA2"), bUseRGB10A2SceneColor ? 1 : 0);
	SetLuokeIntCVar(TEXT("r.Luoke.MaskApplyStage"), PresetUsesLuokeClassificationDebugPath(Preset) ? 1 : 0);
	SetLuokeIntCVar(TEXT("r.Mobile.ForceDepthResolve"), bUseRGB10A2SceneColor ? 1 : 0);
	SetLuokeIntCVar(TEXT("r.CustomDepth"), PresetNeedsCustomDepth(Preset) ? 3 : 0);

	if (GetLuokeIntCVarValue(TEXT("r.Luoke.ForceLegacyMobileTonemapper")) != 0)
	{
		SetLuokeIntCVar(TEXT("r.Mobile.TonemapperFilm"), PresetUsesLuokeClassificationDebugPath(Preset) ? 0 : 1);
	}

	SetLuokeIntCVar(TEXT("r.Luoke.DebugView"), ToDebugView(Preset, VisualizeMode));

	UE_LOG(LogTemp, Display, TEXT("Luoke preset %s applied: Mode=%d DebugView=%d VisualizeMode=%d MaskApplyStage=%d DarkenFactor=%.2f ForceSceneColorA2=%d CustomDepth=%d ForceLegacyMobileTonemapper=%d MobileTonemapperFilm=%d."),
		GetLuokePresetName(Preset),
		GetLuokeIntCVarValue(TEXT("r.Luoke.MobilePipelineMode")),
		GetLuokeIntCVarValue(TEXT("r.Luoke.DebugView")),
		GetLuokeMaskVisualizeModeFromDebugView(GetLuokeIntCVarValue(TEXT("r.Luoke.DebugView"))),
		GetLuokeIntCVarValue(TEXT("r.Luoke.MaskApplyStage")),
		GetLuokeFloatCVarValue(TEXT("r.Luoke.SceneDarkenFactor")),
		GetLuokeIntCVarValue(TEXT("r.Luoke.ForceSceneColorA2")),
		GetLuokeIntCVarValue(TEXT("r.CustomDepth")),
		GetLuokeIntCVarValue(TEXT("r.Luoke.ForceLegacyMobileTonemapper")),
		GetLuokeIntCVarValue(TEXT("r.Mobile.TonemapperFilm")));
}

void ULuokePipelineLibrary::SetLuokeMaskVisualizeMode(int32 VisualizeMode)
{
	const int32 CurrentDebugView = GetLuokeIntCVarValue(TEXT("r.Luoke.DebugView"));
	const int32 BaseDebugView = CurrentDebugView >= 1 ? ((CurrentDebugView - 1) % 3) + 1 : 0;
	const int32 ClampedVisualizeMode = FMath::Clamp(VisualizeMode, 0, 2);

	if (BaseDebugView > 0)
	{
		SetLuokeIntCVar(TEXT("r.Luoke.DebugView"), BaseDebugView + ClampedVisualizeMode * 3);
	}
	else if (ClampedVisualizeMode > 0)
	{
		SetLuokeIntCVar(TEXT("r.Luoke.DebugView"), 1 + ClampedVisualizeMode * 3);
	}

	UE_LOG(LogTemp, Display, TEXT("Luoke mask visualize mode set to %d (0=darken, 1=false-color classes, 2=full-screen magenta branch probe)."),
		GetLuokeMaskVisualizeModeFromDebugView(GetLuokeIntCVarValue(TEXT("r.Luoke.DebugView"))));
}

void ULuokePipelineLibrary::SetLuokeMaskApplyStage(int32 MaskApplyStage)
{
	const int32 ClampedStage = FMath::Clamp(MaskApplyStage, 0, 3);
	SetLuokeIntCVar(TEXT("r.Luoke.MaskApplyStage"), ClampedStage);
	UE_LOG(LogTemp, Display, TEXT("Luoke mask apply stage set to %d (0=off, 1=tonemap profile, 2=full-screen after translucency, 3=vulkan subpass prototype)."), ClampedStage);
}

void ULuokePipelineLibrary::SetActorLuokeSceneClass(AActor* Actor, float SceneClass, bool bRenderCustomDepth, int32 CustomDepthStencilValue)
{
	if (!Actor)
	{
		return;
	}

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);

	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent)
		{
			continue;
		}

		PrimitiveComponent->SetCustomPrimitiveDataFloat(0, SceneClass);
		PrimitiveComponent->SetRenderCustomDepth(bRenderCustomDepth);
		PrimitiveComponent->SetCustomDepthStencilValue(CustomDepthStencilValue);
	}

	UE_LOG(LogTemp, Display, TEXT("Luoke scene class %.1f applied to actor %s (%d primitive components, CustomDepth=%s, Stencil=%d)."),
		SceneClass,
		*Actor->GetName(),
		PrimitiveComponents.Num(),
		bRenderCustomDepth ? TEXT("true") : TEXT("false"),
		CustomDepthStencilValue);
}

int32 ULuokePipelineLibrary::ApplyLuokeSceneClassByTag(UObject* WorldContextObject, FName ActorTag, float SceneClass, bool bRenderCustomDepth, int32 CustomDepthStencilValue)
{
	UWorld* World = GetLuokeWorld(WorldContextObject);
	if (!World || ActorTag.IsNone())
	{
		return 0;
	}

	int32 UpdatedActorCount = 0;
	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* Actor = *ActorIt;
		if (Actor && Actor->ActorHasTag(ActorTag))
		{
			SetActorLuokeSceneClass(Actor, SceneClass, bRenderCustomDepth, CustomDepthStencilValue);
			++UpdatedActorCount;
		}
	}

	return UpdatedActorCount;
}

int32 ULuokePipelineLibrary::ApplyLuokeEffectsPresetToTaggedActors(UObject* WorldContextObject, ELuokeMobilePipelinePreset Preset, FName CharacterTag, FName EffectTag)
{
	ApplyLuokePipelinePreset(Preset);
	SetLuokeMaskApplyStage(2);
	SetLuokeIntCVar(TEXT("r.Mobile.ForceDepthResolve"), 1);

	UWorld* World = GetLuokeWorld(WorldContextObject);
	const int32 ResetComponentCount = ResetLuokeSceneClassWorld(World);
	UE_LOG(LogTemp, Display, TEXT("Luoke effects path reset %d primitive components before applying preset."), ResetComponentCount);

	const bool bRenderCustomDepth = PresetNeedsCustomDepth(Preset);
	const int32 UpdatedActorCount = ApplyLuokeSceneClassByTag(WorldContextObject, CharacterTag, 1.0f, bRenderCustomDepth, 1);

	if (!EffectTag.IsNone())
	{
		UE_LOG(LogTemp, Display, TEXT("Luoke effects path leaves actors tagged '%s' out of SceneColor.A/CustomDepth masks. Protect selected translucent effects with Mobile Separate Translucency instead."),
			*EffectTag.ToString());
	}

	return UpdatedActorCount;
}

int32 ULuokePipelineLibrary::ValidateLuokeEffectActors(UObject* WorldContextObject, FName EffectTag)
{
	UWorld* World = GetLuokeWorld(WorldContextObject);
	if (!World || EffectTag.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("Luoke validate effects skipped: missing world or effect tag."));
		return 0;
	}

	int32 EffectActorCount = 0;
	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* Actor = *ActorIt;
		if (!Actor || !Actor->ActorHasTag(EffectTag))
		{
			continue;
		}

		++EffectActorCount;

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);

		for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
		{
			if (!PrimitiveComponent)
			{
				continue;
			}

			const int32 MaterialCount = PrimitiveComponent->GetNumMaterials();
			for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
			{
				UMaterialInterface* Material = PrimitiveComponent->GetMaterial(MaterialIndex);
				const bool bMobileSeparateTranslucency = Material && Material->GetRelevance_Concurrent(ERHIFeatureLevel::ES3_1).bSeparateTranslucency;

				UE_LOG(LogTemp, Display, TEXT("Luoke effect validation: Actor=%s Component=%s Material[%d]=%s MobileSeparateTranslucency=%s."),
					*Actor->GetName(),
					*PrimitiveComponent->GetName(),
					MaterialIndex,
					Material ? *Material->GetName() : TEXT("<none>"),
					bMobileSeparateTranslucency ? TEXT("true") : TEXT("false"));
			}
		}
	}

	UE_LOG(LogTemp, Display, TEXT("Luoke effect validation finished: %d actor(s) with tag '%s'."), EffectActorCount, *EffectTag.ToString());
	return EffectActorCount;
}

int32 ULuokePipelineLibrary::ApplyLuokePresetToTaggedActors(UObject* WorldContextObject, ELuokeMobilePipelinePreset Preset, FName CharacterTag, FName EffectTag)
{
	ApplyLuokePipelinePreset(Preset);

	UWorld* World = GetLuokeWorld(WorldContextObject);
	const int32 ResetComponentCount = ResetLuokeSceneClassWorld(World);
	UE_LOG(LogTemp, Display, TEXT("Luoke reset %d primitive components before applying preset."), ResetComponentCount);

	const bool bRenderCustomDepth = PresetNeedsCustomDepth(Preset);
	int32 UpdatedActorCount = 0;

	UpdatedActorCount += ApplyLuokeSceneClassByTag(WorldContextObject, CharacterTag, 1.0f, bRenderCustomDepth, 1);

	if (!EffectTag.IsNone())
	{
		UpdatedActorCount += ApplyLuokeSceneClassByTag(WorldContextObject, EffectTag, 2.0f, bRenderCustomDepth, 2);
		UE_LOG(LogTemp, Display, TEXT("Luoke note: actors tagged '%s' are treated as preserved effects. Remove this tag from walls/occluders if they should be darkened."),
			*EffectTag.ToString());
	}

	return UpdatedActorCount;
}
