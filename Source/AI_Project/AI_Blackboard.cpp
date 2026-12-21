#include "AI_Blackboard.h"
#include "GameFramework/Actor.h"

// update the current target
void FAI_Blackboard::SetTarget(AActor* NewTarget)
{
    TargetActor = NewTarget;
}

// clear the target and reset its related values
void FAI_Blackboard::ClearTarget()
{
    TargetActor = nullptr;
    DistanceToTarget = 0.0f;
    bIsTargetInRange = false;
}

// update health and check if the enemy is dead
void FAI_Blackboard::SetHealth(float Health)
{
    CurrentHealth = FMath::Max(0.0f, Health);
    bIsDead = CurrentHealth <= 0.0f;
}

// update stamina and check if the enemy can attack
void FAI_Blackboard::SetStamina(float Stamina)
{
    CurrentStamina = FMath::Max(0.0f, Stamina);
    bCanAttack = CurrentStamina >= 20.0f;
}