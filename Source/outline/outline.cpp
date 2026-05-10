// Copyright Epic Games, Inc. All Rights Reserved.

#include "outline.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "LuokePipelineLibrary.h"
#include "Modules/ModuleManager.h"

namespace
{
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
}

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, outline, "outline");
