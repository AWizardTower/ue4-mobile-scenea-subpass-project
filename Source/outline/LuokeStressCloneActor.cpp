// Copyright Epic Games, Inc. All Rights Reserved.

#include "LuokeStressCloneActor.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "SceneTypes.h"

ALuokeStressCloneActor::ALuokeStressCloneActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;
}

int32 ALuokeStressCloneActor::InitializeFromTemplate(AActor* TemplateActor)
{
	if (!TemplateActor)
	{
		return 0;
	}

	int32 ClonedPrimitiveCount = 0;

	TArray<UPrimitiveComponent*> SourceComponents;
	TemplateActor->GetComponents<UPrimitiveComponent>(SourceComponents);

	const FTransform TemplateActorTransform = TemplateActor->GetActorTransform();

	for (UPrimitiveComponent* SourcePrimitive : SourceComponents)
	{
		if (!SourcePrimitive || !SourcePrimitive->IsRegistered())
		{
			continue;
		}

		UPrimitiveComponent* TargetPrimitive = nullptr;

		if (UStaticMeshComponent* SourceStaticMesh = Cast<UStaticMeshComponent>(SourcePrimitive))
		{
			if (!SourceStaticMesh->GetStaticMesh())
			{
				continue;
			}

			UStaticMeshComponent* TargetStaticMesh = NewObject<UStaticMeshComponent>(this);
			TargetStaticMesh->SetStaticMesh(SourceStaticMesh->GetStaticMesh());
			TargetPrimitive = TargetStaticMesh;
		}
		else if (USkeletalMeshComponent* SourceSkeletalMesh = Cast<USkeletalMeshComponent>(SourcePrimitive))
		{
			if (!SourceSkeletalMesh->SkeletalMesh)
			{
				continue;
			}

			USkeletalMeshComponent* TargetSkeletalMesh = NewObject<USkeletalMeshComponent>(this);
			TargetSkeletalMesh->SetSkeletalMesh(SourceSkeletalMesh->SkeletalMesh);
			TargetSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			TargetSkeletalMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
			TargetSkeletalMesh->SetComponentTickEnabled(false);
			TargetPrimitive = TargetSkeletalMesh;
		}

		if (!TargetPrimitive)
		{
			continue;
		}

		TargetPrimitive->CreationMethod = EComponentCreationMethod::Instance;
		TargetPrimitive->SetMobility(SourcePrimitive->Mobility);
		TargetPrimitive->SetupAttachment(RootComponent);
		TargetPrimitive->SetRelativeTransform(SourcePrimitive->GetComponentTransform().GetRelativeTransform(TemplateActorTransform));

		CopyPrimitiveState(SourcePrimitive, TargetPrimitive);

		AddInstanceComponent(TargetPrimitive);
		TargetPrimitive->RegisterComponent();
		++ClonedPrimitiveCount;
	}

	Tags.AddUnique(TEXT("Character"));
	Tags.AddUnique(TEXT("LuokeStressGenerated"));

	return ClonedPrimitiveCount;
}

int32 ALuokeStressCloneActor::GetClonedPrimitiveCount() const
{
	TArray<UPrimitiveComponent*> PrimitiveComponents;
	GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	return PrimitiveComponents.Num();
}

void ALuokeStressCloneActor::CopyPrimitiveState(UPrimitiveComponent* SourceComponent, UPrimitiveComponent* TargetComponent) const
{
	check(SourceComponent);
	check(TargetComponent);

	TargetComponent->SetVisibility(SourceComponent->IsVisible(), true);
	TargetComponent->SetHiddenInGame(SourceComponent->bHiddenInGame, true);
	TargetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TargetComponent->SetGenerateOverlapEvents(false);
	TargetComponent->SetCastShadow(SourceComponent->CastShadow);
	TargetComponent->bCastDynamicShadow = SourceComponent->bCastDynamicShadow;
	TargetComponent->bCastStaticShadow = SourceComponent->bCastStaticShadow;
	TargetComponent->bRenderInMainPass = SourceComponent->bRenderInMainPass;
	TargetComponent->bRenderInDepthPass = SourceComponent->bRenderInDepthPass;
	TargetComponent->SetRenderCustomDepth(SourceComponent->bRenderCustomDepth);
	TargetComponent->SetCustomDepthStencilValue(SourceComponent->CustomDepthStencilValue);

	const int32 MaterialCount = SourceComponent->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		TargetComponent->SetMaterial(MaterialIndex, SourceComponent->GetMaterial(MaterialIndex));
	}

	const FCustomPrimitiveData& SourceCustomPrimitiveData = SourceComponent->GetCustomPrimitiveData();
	for (int32 DataIndex = 0; DataIndex < SourceCustomPrimitiveData.Data.Num(); ++DataIndex)
	{
		TargetComponent->SetCustomPrimitiveDataFloat(DataIndex, SourceCustomPrimitiveData.Data[DataIndex]);
	}
}
