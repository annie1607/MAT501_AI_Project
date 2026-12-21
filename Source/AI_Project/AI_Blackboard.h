
#pragma once

#include "CoreMinimal.h"

class AActor;

class FAI_Blackboard
{
public:

    // Target information
    AActor* TargetActor = nullptr;
    float DistanceToTarget = 0.0f;

    // Character status
    float CurrentHealth = 100.0f;
    float CurrentStamina = 100.0f;

    // Combat conditions
    bool bIsTargetInRange = false;
    bool bIsDead = false;
    bool bCanAttack = true;

    // Update target information
    void SetTarget(AActor* NewTarget);

    // Clear target information
    void ClearTarget();

    // Update combat values
    void SetHealth(float Health);
    void SetStamina(float Stamina);
};
