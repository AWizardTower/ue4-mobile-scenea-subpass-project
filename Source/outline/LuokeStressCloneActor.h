// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LuokeStressCloneActor.generated.h"

class UPrimitiveComponent;
class USceneComponent;

UCLASS()
class OUTLINE_API ALuokeStressCloneActor : public AActor
{
	GENERATED_BODY()

public:
	ALuokeStressCloneActor();

	int32 InitializeFromTemplate(AActor* TemplateActor);
	int32 GetClonedPrimitiveCount() const;

private:
	UPROPERTY(VisibleAnywhere, Category = "Luoke|Stress")
	USceneComponent* SceneRoot;

	void CopyPrimitiveState(UPrimitiveComponent* SourceComponent, UPrimitiveComponent* TargetComponent) const;
};
