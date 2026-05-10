// Copyright Epic Games, Inc. All Rights Reserved.

#include "LuokePerfCameraRouteActor.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

ALuokePerfCameraRouteActor::ALuokePerfCameraRouteActor()
{
	PrimaryActorTick.bCanEverTick = true;

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	SetRootComponent(CameraComponent);

	bAutoActivateRoute = true;
	bLoopRoute = true;
	RouteDurationSeconds = 36.0f;
	FieldOfView = 60.0f;
	FocusPoint = FVector(650.0f, 0.0f, 110.0f);
	ElapsedSeconds = 0.0f;

	CameraComponent->SetFieldOfView(FieldOfView);
}

void ALuokePerfCameraRouteActor::BeginPlay()
{
	Super::BeginPlay();

	EnsureDefaultRoute();
	CameraComponent->SetFieldOfView(FieldOfView);
	UpdateRouteCamera(0.0f);

	if (bAutoActivateRoute)
	{
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
		{
			PlayerController->SetViewTarget(this);
		}
	}
}

void ALuokePerfCameraRouteActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bAutoActivateRoute || RoutePoints.Num() < 2)
	{
		return;
	}

	ElapsedSeconds += DeltaSeconds;
	UpdateRouteCamera(ElapsedSeconds);
}

void ALuokePerfCameraRouteActor::EnsureDefaultRoute()
{
	if (RoutePoints.Num() >= 2)
	{
		return;
	}

	RoutePoints.Reset();
	RoutePoints.Add(FVector(-520.0f, -620.0f, 250.0f));
	RoutePoints.Add(FVector(-120.0f, -780.0f, 230.0f));
	RoutePoints.Add(FVector(420.0f, -720.0f, 225.0f));
	RoutePoints.Add(FVector(980.0f, -360.0f, 235.0f));
	RoutePoints.Add(FVector(980.0f, 360.0f, 235.0f));
	RoutePoints.Add(FVector(420.0f, 720.0f, 225.0f));
	RoutePoints.Add(FVector(-120.0f, 780.0f, 230.0f));
	RoutePoints.Add(FVector(-520.0f, 620.0f, 250.0f));
}

void ALuokePerfCameraRouteActor::UpdateRouteCamera(float TimeSeconds)
{
	if (RoutePoints.Num() < 2)
	{
		return;
	}

	const float SafeDuration = FMath::Max(RouteDurationSeconds, 1.0f);
	const int32 SegmentCount = bLoopRoute ? RoutePoints.Num() : RoutePoints.Num() - 1;
	const float RouteAlpha = bLoopRoute
		? FMath::Fmod(FMath::Max(TimeSeconds, 0.0f), SafeDuration) / SafeDuration
		: FMath::Clamp(TimeSeconds / SafeDuration, 0.0f, 1.0f);
	const float SegmentPosition = RouteAlpha * SegmentCount;
	const int32 SegmentIndex = FMath::Clamp(FMath::FloorToInt(SegmentPosition), 0, SegmentCount - 1);
	const int32 NextIndex = bLoopRoute ? (SegmentIndex + 1) % RoutePoints.Num() : SegmentIndex + 1;
	const float LocalAlpha = FMath::Clamp(SegmentPosition - SegmentIndex, 0.0f, 1.0f);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, LocalAlpha, 2.0f);

	const FVector Location = FMath::Lerp(RoutePoints[SegmentIndex], RoutePoints[NextIndex], SmoothAlpha);
	const FRotator Rotation = (FocusPoint - Location).Rotation();
	SetActorLocationAndRotation(Location, Rotation);
}
