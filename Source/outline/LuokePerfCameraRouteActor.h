// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LuokePerfCameraRouteActor.generated.h"

class UCameraComponent;

UCLASS()
class OUTLINE_API ALuokePerfCameraRouteActor : public AActor
{
	GENERATED_BODY()

public:
	ALuokePerfCameraRouteActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Luoke|Perf Camera")
	UCameraComponent* CameraComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Luoke|Perf Camera")
	bool bAutoActivateRoute;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Luoke|Perf Camera")
	bool bLoopRoute;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Luoke|Perf Camera", meta = (ClampMin = "1.0"))
	float RouteDurationSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Luoke|Perf Camera")
	float FieldOfView;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Luoke|Perf Camera")
	FVector FocusPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Luoke|Perf Camera")
	TArray<FVector> RoutePoints;

private:
	float ElapsedSeconds;

	void EnsureDefaultRoute();
	void UpdateRouteCamera(float TimeSeconds);
};
