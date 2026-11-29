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
	//1. Creates a new queue
	SpawnQueue.Empty();
	
	//2. Creates enemies based on the ratio of each one
	const int32 MeleeCount = FMath::RoundToInt(TotalEnemiesToSpawn * MeleeRatio);
    const int32 DardosCount = FMath::RoundToInt(TotalEnemiesToSpawn * DardosRatio);
	// Assign remainder to Hondas so total always equals TotalEnemiesToSpawn (e.g., 18 + 9 + 3 = 30)
	const int32 HondasCount = FMath::Max(0, TotalEnemiesToSpawn - MeleeCount - DardosCount);
	
	//3. Add Melee enemies to the queue
	if (MeleeEnemyClass)
	{
		for (int32 i = 0; i < MeleeCount; ++i)
		{
			SpawnQueue.Add(MeleeEnemyClass);
		}
	}

	//4. Add Dardos enemies to the queue
	if (DardosEnemyClass)
	{
		for (int32 i = 0; i < DardosCount; ++i)
		{
			SpawnQueue.Add(DardosEnemyClass);
		}
	}

	//5. Add Hondas enemies to the queue
	if (HondasEnemyClass)
	{
		for (int32 i = 0; i < HondasCount; ++i)
		{
			SpawnQueue.Add(HondasEnemyClass);
		}
	}
	
	//6. Shuffle so enemy types spawn in randomized order while keeping exact percentages
	for (int32 i = SpawnQueue.Num() - 1; i > 0; --i)
	{
		const int32 SwapIdx = FMath::RandRange(0, i);
		SpawnQueue.Swap(i, SwapIdx);
	}
}

//Function that gets called by the Timer to spawn a new enemy from the queue
void AEnemySpawner::SpawnNextEnemy()
{
	//1. Update the list of enemies alive if they were killed
	AliveEnemies.RemoveAll([](const TWeakObjectPtr<AActor>& Ptr)
	{
		return !Ptr.IsValid();
	});

	//2. Restarts the spawn timer
	if (SpawnQueue.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
		return;
	}

	//3. Stops the spawn of new enemies if it reached the maximum concurrent alive
	if (MaxConcurrentAlive > 0 && AliveEnemies.Num() >= MaxConcurrentAlive)
	{
		return;
	}

	//4. Searches for a location to spawn the enemy in
	FVector SpawnLoc;
	if (!FindValidNavLocation(SpawnLoc))
	{
		return;
	}

	//5. Creates a new class for the new enemy and adds them dynamically into the spawnQueue
	TSubclassOf<ACharacter> ClassToSpawn = SpawnQueue.Pop(EAllowShrinking::No);
	if (!ClassToSpawn)
	{
		return;
	}

	//6. Establish spawning parameters
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

	//7. Configures the rotation and spawns the player at the position, rotation and with its parameters
	const FRotator SpawnRot(0.f, FMath::RandRange(0.f, 360.f), 0.f);
	ACharacter* SpawnedEnemy = GetWorld()->SpawnActor<ACharacter>(
		ClassToSpawn,
		SpawnLoc,
		SpawnRot,
		SpawnParams
	);

	//8. Lets the enemy be controlled by its controller after being spawned as well has adding it to the list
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

