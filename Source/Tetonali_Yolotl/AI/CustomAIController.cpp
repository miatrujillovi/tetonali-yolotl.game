// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/CustomAIController.h"
#include "Components/StateTreeAIComponent.h"
#include "TimerManager.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

ACustomAIController::ACustomAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	
	// Creating the StateTree AI Component
	StateTreeAIComponent = CreateDefaultSubobject<UStateTreeAIComponent>("StateTreeAIComponent");
	
	// Creating the AIPerception Component and its configuration of the Sight
	AIPerception = CreateDefaultSubobject<UAIPerceptionComponent>("AIPerception");
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>("SightConfig");
	SightConfig->SightRadius = 2000.0f;
	SightConfig->LoseSightRadius = 2500.0f;
	SightConfig->PeripheralVisionAngleDegrees = 180.0f;
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	
	// Registers the Sight as the AIPerception sense for the Controller
	AIPerception->ConfigureSense(*SightConfig);
	SetPerceptionComponent(*AIPerception);
}

//Setter for the ID Affiliation Team
void ACustomAIController::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	TeamID = NewTeamID.GetId();
}

//Getter for the ID Affiliation Team
FGenericTeamId ACustomAIController::GetGenericTeamId() const
{
	return FGenericTeamId(TeamID);
}

//Getter for the Attitude of the Other Actor registered
ETeamAttitude::Type ACustomAIController::GetTeamAttitudeTowards(const AActor& Other) const
{
	//1. We get the ID of the current AIController and returns a Neutral Attitude if the ID represents "NoTeam"
	const FGenericTeamId MyTeamId = GetGenericTeamId(); 
	if (MyTeamId == FGenericTeamId::NoTeam)
	{
		return ETeamAttitude::Neutral;
	}
	
	//2. Checks the ID of the detected actor, if not team is found, checks the TeamID of its controller
	FGenericTeamId OtherTeamId = FGenericTeamId::GetTeamIdentifier(&Other);
	if (OtherTeamId == FGenericTeamId::NoTeam)
	{
		if (const APawn* OtherPawn = Cast<APawn>(&Other))
		{
			if (const AController* OtherController = OtherPawn->GetController())
			{
				OtherTeamId = FGenericTeamId::GetTeamIdentifier(OtherController);
			}
		}
	}
	
	//3. If the detected actor ID is equal to "NoTeam" set to neutral attitude
	if (OtherTeamId == FGenericTeamId::NoTeam)
	{
		return ETeamAttitude::Neutral;
	}
	
	//4. If the IDs are the same return Friendly attitude, otherwise, Hostile attitude.
	return (MyTeamId == OtherTeamId) ? ETeamAttitude::Friendly : ETeamAttitude::Hostile;
}

//Getter for the count of nearby Allies
int32 ACustomAIController::GetNearbyAllyCount() const
{
	return NearbyAllies.Num();
}

////Getter for the count of nearby Enemies
int32 ACustomAIController::GetNearbyEnemyCount() const
{
	return NearbyEnemies.Num();
}

void ACustomAIController::BeginPlay()
{
	Super::BeginPlay();
	
	//Listener for the Perception Event, its triggered when the player is in out of sight
	if (AIPerception)
	{
		AIPerception->OnTargetPerceptionUpdated.AddDynamic(this, &ACustomAIController::HandleTargetPerceptionUpdated);
	}
}

//Handles the Actor perceived and its Team ID Affiliation
void ACustomAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	//1. If the actor is the actor itself, return
	if (!Actor || Actor == this)
	{
		return;
	}
	
	//2. If a Actor was successfully sensed, call to Update the Nearby Agent List
	const bool bSensed = Stimulus.WasSuccessfullySensed();
	UpdateNearbyAgentList(Actor, bSensed);
	
	//3. Get the Attitude of the other Actor, if Hostile, get the Actor has the TargetActor
	const ETeamAttitude::Type Attitude = GetTeamAttitudeTowards(*Actor);
	if (Attitude == ETeamAttitude::Hostile)
	{
		if (bSensed)
		{
			GetWorldTimerManager().ClearTimer(LoseSightTimer);
			TargetActor = Actor;
			bHasTarget = true;
		}
		else if (TargetActor == Actor)
		{
			GetWorldTimerManager().SetTimer(LoseSightTimer, this, &ACustomAIController::ClearPlayerSight, LoseSightGraceTime, false);
		}
	}
	
	const FGenericTeamId MyId = GetGenericTeamId();
	const FGenericTeamId OtherId = FGenericTeamId::GetTeamIdentifier(Actor);

	//Debugging-----------------------------------------------------------------------------
	/*const FString Msg = FString::Printf(
		TEXT("[%s] Sensed %s (MyTeam=%d, OtherTeam=%d, Att=%d) | Allies: %d | Enemies: %d"),
		*GetName(),
		*Actor->GetName(),
		MyId.GetId(),
		OtherId.GetId(),
		static_cast<int32>(Attitude),
		NearbyAllies.Num(),
		NearbyEnemies.Num()
	);

	UE_LOG(LogTemp, Warning, TEXT("%s"), *Msg);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.5f, bSensed ? FColor::Green : FColor::Red, Msg);
	}*/
}

// Executes when the sight time is over and loses the player.
void ACustomAIController::ClearPlayerSight()
{
	TargetActor = nullptr;
	bHasTarget = false;
}

void ACustomAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	RefreshNearbyAgentDistances();
}

// Refreshes the information of the FNearbyAgentData struct
void ACustomAIController::UpdateNearbyAgentList(AActor* Actor, bool bSensed)
{
	//1. Declares the neccesary variables.
	const ETeamAttitude::Type Attitude = GetTeamAttitudeTowards(*Actor);
	TArray<FNearbyAgentData>* TargetArray = nullptr;

	//2. Adds the TargetArray to its corresponding Team depending on the ID.
	if (Attitude == ETeamAttitude::Friendly)
	{
		TargetArray = &NearbyAllies;
	}
	else if (Attitude == ETeamAttitude::Hostile)
	{
		TargetArray = &NearbyEnemies;
	}

	//3. Remove from both lists first to avoid duplicates or stale entries.
	NearbyAllies.RemoveAll([Actor](const FNearbyAgentData& Entry)
	{
		return Entry.Agent == Actor || !IsValid(Entry.Agent);
	});

	NearbyEnemies.RemoveAll([Actor](const FNearbyAgentData& Entry)
	{
		return Entry.Agent == Actor || !IsValid(Entry.Agent);
	});

	//4. Adds/Updates the information of the Struct (Actor, Attitude and Distance)
	if (bSensed && TargetArray)
	{
		APawn* ControlledPawn = GetPawn();
		const float Dist = ControlledPawn ? FVector::Dist(ControlledPawn->GetActorLocation(), Actor->GetActorLocation()) : 0.f;

		FNearbyAgentData Entry;
		Entry.Agent = Actor;
		Entry.Attitude = Attitude;
		Entry.Distance = Dist;

		TargetArray->Add(Entry);
	}
}

//Refreshes the specific Distance of the Struct for each actor
void ACustomAIController::RefreshNearbyAgentDistances()
{
	//1. Gets the pawn of the AIController
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return;
	}

	//2. Gets the current location of the Pawn
	const FVector MyLocation = ControlledPawn->GetActorLocation();
	
	//3. Creates a new Location of the pawn by removing the previous Distance value and adding a new one
	auto UpdateArray = [&MyLocation](TArray<FNearbyAgentData>& List)
	{
		for (int32 i = List.Num() - 1; i >= 0; --i)
		{
			if (!IsValid(List[i].Agent))
			{
				List.RemoveAt(i);
				continue;
			}
			List[i].Distance = FVector::Dist(MyLocation, List[i].Agent->GetActorLocation());
		}
	};

	//4. Updates the Array of Allies and Enemies with the new Location
	UpdateArray(NearbyAllies);
	UpdateArray(NearbyEnemies);
}


