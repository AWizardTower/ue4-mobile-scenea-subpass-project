// Copyright Epic Games, Inc. All Rights Reserved.

#include "outline.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "LuokePipelineLibrary.h"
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

void RunLuokePreset(ELuokeMobilePipelinePreset Preset)
{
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
	ULuokePipelineLibrary::SetLuokeMaskVisualizeMode(0);
	RunLuokePreset(Preset);
	ULuokePipelineLibrary::SetLuokeMaskVisualizeMode(0);

	UE_LOG(LogTemp, Display, TEXT("Luoke profile preset applied with Film tonemapper: ForceLegacyMobileTonemapper=0 MobileTonemapperFilm=1."));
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
