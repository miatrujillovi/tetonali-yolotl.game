// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AISenseConfig_Sight.h"
#include "GenericTeamAgentInterface.h"
#include "CustomAIController.generated.h"

class UStateTree;
class UStateTreeAIComponent;

class UAIPerceptionComponent;
class UAISenseConfig_Sight;

USTRUCT(BlueprintType)
struct FNearbyAgentData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> Agent = nullptr;

	UPROPERTY(BlueprintReadWrite)
	TEnumAsByte<ETeamAttitude::Type> Attitude = ETeamAttitude::Neutral;

	UPROPERTY(BlueprintReadWrite)
	float Distance = 0.f;
};

UCLASS()
class TETONALI_YOLOTL_API ACustomAIController : public AAIController
{
	GENERATED_BODY()
	
public:
	ACustomAIController();
	
	// Perceives the player. Used on the Evalutor and EQContext_PlayerTarget
	UFUNCTION(BlueprintPure, Category = "AI|Perception")
	AActor* GetTargetActor() const { return TargetActor; }
	
	// Getter: True as long as the TargetActor is on View
	UFUNCTION(BlueprintPure, Category = "AI|Perception")
	bool HasTarget() const { return bHasTarget; }
	
	//Setter for the ID on Team Affiliation
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	
	//Getter for the ID on Team Affiliation
	virtual FGenericTeamId GetGenericTeamId() const override;
	
	//Getter for the Attitude the AI should have towards certain affiliation.
	virtual ETeamAttitude::Type GetTeamAttitudeTowards(const AActor& Other) const override;
	
	//List of nearby allies
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI|Perception")
	TArray<FNearbyAgentData> NearbyAllies;

	//List of nearby enemies
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI|Perception")
	TArray<FNearbyAgentData> NearbyEnemies;

	//Function to get amount of allies on scene
	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	int32 GetNearbyAllyCount() const;

	//Function to get amount of enemies on scene
	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	int32 GetNearbyEnemyCount() const;
	
protected:
	virtual void BeginPlay() override;
	
	//Executes when player goes in and out of the vision cone
	UFUNCTION()
	void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);
	
	// Executes when Grace Time is over without seeing the player
	void ClearPlayerSight();

	//Component that executes StateTree
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UStateTreeAIComponent> StateTreeAIComponent;
	
	//Component for the AIPerception
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI|Perception")
	TObjectPtr<UAIPerceptionComponent> AIPerception;
	
	//Configuration of the Sight Config for the AIPerception
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI|Perception")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;
	
	//Amount of seconds of Grace given when the AI loses the player before losing it completly
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Perception", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float LoseSightGraceTime = 1.0f;

	//Timer for the Grace Time
	FTimerHandle LoseSightTimer;

	//Last objective percevied by the OnTargetPerceptionUpdated
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI|Perception")
	TObjectPtr<AActor> TargetActor = nullptr;
	
	//True as long as the TargetActor is on View
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI|Perception")
	bool bHasTarget = false;
	
	//ID for the Team Affiliation
	UPROPERTY(EditDefaultsOnly, Category = "AI|Team")
	uint8 TeamID = 1;
	
	virtual void Tick(float DeltaSeconds) override;
	
	//Refreshes the information of the FNearbyAgentData struct
	void UpdateNearbyAgentList(AActor* Actor, bool bSensed);
	
	//Refreshes the specific Distance of the Struct for each actor
	void RefreshNearbyAgentDistances();
};
