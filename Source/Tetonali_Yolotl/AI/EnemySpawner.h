// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "EnemySpawner.generated.h"

UCLASS()
class TETONALI_YOLOTL_API AEnemySpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AEnemySpawner();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	//Total enemies to be spawned
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Settings", meta = (ClampMin = "30"))
	int32 TotalEnemiesToSpawn = 30;
	
	//Ratio for each class of enemy to appear
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MeleeRatio = 0.60f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DardosRatio = 0.30f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HondasRatio = 0.10f;

	//Spawn Configurations
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Settings")
	float SpawnRadius = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Settings")
	float SpawnInterval = 0.5f;
	
	// Limits how many enemies can be alive at the same time
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Settings")
	int32 MaxConcurrentAlive = 15;

public:	
	//Enemy classes to Spawn
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Classes")
	TSubclassOf<ACharacter> MeleeEnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Classes")
	TSubclassOf<ACharacter> DardosEnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner|Classes")
	TSubclassOf<ACharacter> HondasEnemyClass;
	
	//Array of enemies to be spawned in the queue
	TArray<TSubclassOf<ACharacter>> SpawnQueue;
	TArray<TWeakObjectPtr<AActor>> AliveEnemies;
	
	//Timer to handle the spawns
	FTimerHandle SpawnTimerHandle;
	
	void BuildShuffledSpawnQueue();
	void SpawnNextEnemy();
	bool FindValidNavLocation(FVector& OutLocation) const;

};
