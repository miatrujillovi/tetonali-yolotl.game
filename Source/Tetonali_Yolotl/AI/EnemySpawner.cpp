// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/EnemySpawner.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "Engine/World.h"

// Sets default values
AEnemySpawner::AEnemySpawner()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AEnemySpawner::BeginPlay()
{
	Super::BeginPlay();
	
	BuildShuffledSpawnQueue();
	
	//Set a timer for it to spawn the next enemy as long as theres a queue
	if (SpawnQueue.Num() > 0)
	{
		GetWorldTimerManager().SetTimer(
			SpawnTimerHandle,
			this,
			&AEnemySpawner::SpawnNextEnemy,
			SpawnInterval,
			true,
			0.2f);
	}
	
}

//Function to add the amount of enemies to the queue based on their percentages
void AEnemySpawner::BuildShuffledSpawnQueue()
{
	//Create a new queue
	SpawnQueue.Empty();
	
	//Create enemies based on ratio
	const int32 MeleeCount = FMath::RoundToInt(TotalEnemiesToSpawn * MeleeRatio);
    const int32 DardosCount = FMath::RoundToInt(TotalEnemiesToSpawn * DardosRatio);
	// Assign remainder to Hondas so total always equals TotalEnemiesToSpawn (e.g., 18 + 9 + 3 = 30)
	const int32 HondasCount = FMath::Max(0, TotalEnemiesToSpawn - MeleeCount - DardosCount);
	
	//Add Melee enemies to the queue
	if (MeleeEnemyClass)
	{
		for (int32 i = 0; i < MeleeCount; ++i)
		{
			SpawnQueue.Add(MeleeEnemyClass);
		}
	}

	//Add Dardos enemies to the queue
	if (DardosEnemyClass)
	{
		for (int32 i = 0; i < DardosCount; ++i)
		{
			SpawnQueue.Add(DardosEnemyClass);
		}
	}

	//Add Hondas enemies to the queue
	if (HondasEnemyClass)
	{
		for (int32 i = 0; i < HondasCount; ++i)
		{
			SpawnQueue.Add(HondasEnemyClass);
		}
	}
	
	// Shuffle so enemy types spawn in randomized order while keeping exact percentages
	for (int32 i = SpawnQueue.Num() - 1; i > 0; --i)
	{
		const int32 SwapIdx = FMath::RandRange(0, i);
		SpawnQueue.Swap(i, SwapIdx);
	}
}

void AEnemySpawner::SpawnNextEnemy()
{
	AliveEnemies.RemoveAll([](const TWeakObjectPtr<AActor>& Ptr)
	{
		return !Ptr.IsValid();
	});

	if (SpawnQueue.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
		return;
	}

	if (MaxConcurrentAlive > 0 && AliveEnemies.Num() >= MaxConcurrentAlive)
	{
		return;
	}

	FVector SpawnLoc;
	if (!FindValidNavLocation(SpawnLoc))
	{
		return;
	}

	TSubclassOf<ACharacter> ClassToSpawn = SpawnQueue.Pop(EAllowShrinking::No);
	if (!ClassToSpawn)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

	const FRotator SpawnRot(0.f, FMath::RandRange(0.f, 360.f), 0.f);
	ACharacter* SpawnedEnemy = GetWorld()->SpawnActor<ACharacter>(
		ClassToSpawn,
		SpawnLoc,
		SpawnRot,
		SpawnParams
	);

	if (SpawnedEnemy)
	{
		SpawnedEnemy->SpawnDefaultController();
		AliveEnemies.Add(SpawnedEnemy);
	}
	else
	{
		SpawnQueue.Add(ClassToSpawn);
	}
}

//Function to find a suitable spawn location (true) based on the SpawnRadius provided
bool AEnemySpawner::FindValidNavLocation(FVector& OutLocation) const
{
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys)
	{
		OutLocation = GetActorLocation();
		return true;
	}

	FNavLocation RandomNavPoint;
	if (NavSys->GetRandomReachablePointInRadius(GetActorLocation(), SpawnRadius, RandomNavPoint))
	{
		OutLocation = RandomNavPoint.Location + FVector(0.f, 0.f, 96.f);
		return true;
	}

	return false;
}

