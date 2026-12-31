// © Copyright Hubert Filas


#include "Actors/Threats/Explosive.h"

#include "Actors/Fire.h"
#include "CollisionShape.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"

AExplosive::AExplosive()
{
	PrimaryActorTick.bCanEverTick = false;

	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	SetRootComponent(StaticMesh);
}

void AExplosive::BeginPlay()
{
	Super::BeginPlay();

	GetWorldTimerManager().SetTimer(
		FireCheckTimerHandle,
		this,
		&AExplosive::CheckForFire,
		10.0f,
		true
	);
}

void AExplosive::CheckForFire()
{
	if (bHasExploded)
	{
		return;
	}

	float ExplosionChance = 0.0f;
	float Distance = 0.0f;
	bool bHasFireInRange = false;
	bool bHasLineOfSight = false;
	AActor* TriggeringFire = nullptr;

	UWorld* World = GetWorld();
	if (World && ActivationDistance > 0.0f)
	{
		const FVector ExplosiveLocation = GetActorLocation() + FVector(0.f,0.f,50.f);
		const float ActivationDistanceSquared = FMath::Square(ActivationDistance);
		float ClosestDistanceSquared = ActivationDistanceSquared;
		AFire* ClosestFire = nullptr;

		TArray<FOverlapResult> Overlaps;
		FCollisionObjectQueryParams ObjectQueryParams(ECC_WorldDynamic);
		FCollisionQueryParams OverlapParams(SCENE_QUERY_STAT(ExplosiveFireSearch), false);
		OverlapParams.AddIgnoredActor(this);

		World->OverlapMultiByObjectType(
			Overlaps,
			ExplosiveLocation,
			FQuat::Identity,
			ObjectQueryParams,
			FCollisionShape::MakeSphere(ActivationDistance),
			OverlapParams
		);

		for (const FOverlapResult& Overlap : Overlaps)
		{
			AFire* Fire = Cast<AFire>(Overlap.GetActor());
			if (!Fire)
			{
				continue;
			}

			const float DistanceSquared = FVector::DistSquared(ExplosiveLocation, Fire->GetActorLocation());

			if (DistanceSquared < ClosestDistanceSquared)
			{
				ClosestDistanceSquared = DistanceSquared;
				ClosestFire = Fire;
			}
		}

		if (ClosestFire)
		{
			TriggeringFire = ClosestFire;
			bHasFireInRange = true;
			Distance = FMath::Sqrt(ClosestDistanceSquared);

			FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(ExplosiveFireVisibility), true);
			TraceParams.AddIgnoredActor(this);

			FHitResult Hit;
			const bool bHit = World->LineTraceSingleByChannel(
				Hit,
				ExplosiveLocation,
				ClosestFire->GetActorLocation(),
				ECC_Visibility,
				TraceParams
			);

			bHasLineOfSight = !bHit || Hit.GetActor() == ClosestFire;
			if (bHasLineOfSight)
			{
				ExplosionChance = 1.0f - FMath::Clamp(Distance / ActivationDistance, 0.0f, 1.0f);
			}
		}
	}

	if (bHasFireInRange)
	{
		UE_LOG(
			LogTemp,
			Log,
			TEXT("%s: explosion chance %.1f%% at fire distance %.1f%s"),
			*GetName(),
			ExplosionChance * 100.0f,
			Distance,
			bHasLineOfSight ? TEXT("") : TEXT(" (line of sight blocked)")
		);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("%s: explosion chance 0.0%% (no fire in range)"), *GetName());
	}

	if (bHasLineOfSight && FMath::FRand() < ExplosionChance)
	{
		Explode(TriggeringFire);
	}
}

void AExplosive::Explode(AActor* TriggeringFire)
{
	if (bHasExploded)
	{
		return;
	}

	bHasExploded = true;
	GetWorldTimerManager().ClearTimer(FireCheckTimerHandle);

	const FVector ExplosionLocation = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
	if (ExplosionParticleSystem)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			this,
			ExplosionParticleSystem,
			ExplosionLocation,
			GetActorRotation()
		);
	}

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(this);
	if (IsValid(TriggeringFire))
	{
		IgnoredActors.Add(TriggeringFire);
	}

	const float OuterRadius = FMath::Max(0.0f, ExplosionRadius);
	const float InnerRadius = FMath::Clamp(DamageInnerRadius, 0.0f, OuterRadius);
	const float BaseDamage = FMath::Max(0.0f, ExplosionDamage);
	const float MinimumDamage = FMath::Clamp(MinimumExplosionDamage, 0.0f, BaseDamage);

	const bool bDamageApplied = UGameplayStatics::ApplyRadialDamageWithFalloff(
		this,
		BaseDamage,
		MinimumDamage,
		ExplosionLocation,
		InnerRadius,
		OuterRadius,
		FMath::Max(0.0f, DamageFalloff),
		UDamageType::StaticClass(),
		IgnoredActors,
		this,
		GetInstigatorController(),
		ECC_Visibility
	);

	if (!bDamageApplied)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("%s: explosion hit no damageable actors (damage %.1f, radius %.1f)."),
			*GetName(),
			BaseDamage,
			OuterRadius
		);
	}

	Destroy();
}