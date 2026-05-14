// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LuokePipelineLibrary.generated.h"

UENUM(BlueprintType)
enum class ELuokeMobilePipelinePreset : uint8
{
	StockUE UMETA(DisplayName = "Stock UE"),
	CustomDepthBaseline UMETA(DisplayName = "CustomDepth Baseline"),
	SceneColorAlphaOptimized UMETA(DisplayName = "SceneColor Alpha Optimized"),
	CompareDebug UMETA(DisplayName = "Compare Debug"),
	RGB10A2NoEncode UMETA(DisplayName = "RGB10A2 No Encode"),
	RGB10A2ScaleEncode UMETA(DisplayName = "RGB10A2 Scale Encode"),
	RGB10A2SqrtEncode UMETA(DisplayName = "RGB10A2 Sqrt Encode")
};

UCLASS()
class OUTLINE_API ULuokePipelineLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Luoke|Mobile Pipeline")
	static void ApplyLuokePipelinePreset(ELuokeMobilePipelinePreset Preset);

	UFUNCTION(BlueprintCallable, Category = "Luoke|Mobile Pipeline")
	static void SetLuokeMaskVisualizeMode(int32 VisualizeMode);

	UFUNCTION(BlueprintCallable, Category = "Luoke|Mobile Pipeline")
	static void SetLuokeMaskApplyStage(int32 MaskApplyStage);

	UFUNCTION(BlueprintCallable, Category = "Luoke|Mobile Pipeline")
	static void SetActorLuokeSceneClass(AActor* Actor, float SceneClass, bool bRenderCustomDepth, int32 CustomDepthStencilValue);

	UFUNCTION(BlueprintCallable, Category = "Luoke|Mobile Pipeline", meta = (WorldContext = "WorldContextObject"))
	static int32 ApplyLuokeSceneClassByTag(UObject* WorldContextObject, FName ActorTag, float SceneClass, bool bRenderCustomDepth, int32 CustomDepthStencilValue);

	UFUNCTION(BlueprintCallable, Category = "Luoke|Mobile Pipeline", meta = (WorldContext = "WorldContextObject"))
	static int32 ApplyLuokePresetToTaggedActors(UObject* WorldContextObject, ELuokeMobilePipelinePreset Preset, FName CharacterTag, FName EffectTag);

	UFUNCTION(BlueprintCallable, Category = "Luoke|Mobile Pipeline", meta = (WorldContext = "WorldContextObject"))
	static int32 ApplyLuokeEffectsPresetToTaggedActors(UObject* WorldContextObject, ELuokeMobilePipelinePreset Preset, FName CharacterTag, FName EffectTag);

	UFUNCTION(BlueprintCallable, Category = "Luoke|Mobile Pipeline", meta = (WorldContext = "WorldContextObject"))
	static int32 ValidateLuokeEffectActors(UObject* WorldContextObject, FName EffectTag);
};
