// © Copyright Hubert Filas

#pragma once

#include "CoreMinimal.h"
#include "Actors/Threat.h"
#include "Explosive.generated.h"

class UParticleSystem;
class UStaticMeshComponent;

UCLASS()
class SOMENEVERRETURN_API AExplosive : public AThreat
{
	GENERATED_BODY()

public:
	AExplosive();

	UPROPERTY(VisibleAnywhere, Category = "Explosive")
	UStaticMeshComponent* StaticMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Explosive", meta = (ClampMin = "0.0"))
	float ActivationDistance = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Explosive|Damage", meta = (ClampMin = "0.0"))
	float ExplosionRadius = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Explosive|Damage", meta = (ClampMin = "0.0"))
	float DamageInnerRadius = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Explosive|Damage", meta = (ClampMin = "0.0"))
	float ExplosionDamage = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Explosive|Damage", meta = (ClampMin = "0.0"))
	float MinimumExplosionDamage = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Explosive|Damage", meta = (ClampMin = "0.0"))
	float DamageFalloff = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Explosive|Effects")
	UParticleSystem* ExplosionParticleSystem = nullptr;

private:
	virtual void BeginPlay() override;

	void CheckForFire();
	void Explode(AActor* TriggeringFire);

	FTimerHandle FireCheckTimerHandle;
	bool bHasExploded = false;
};
