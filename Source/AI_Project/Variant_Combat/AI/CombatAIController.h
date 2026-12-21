
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "AI_Blackboard.h"
#include "AI_BehaviourTree.h"
#include "CombatEvaluationSubsystem.h"
#include "CombatAIController.generated.h"

class ACombatEnemy;

UCLASS(abstract)
class ACombatAIController : public AAIController
{
    GENERATED_BODY()

public:

    ACombatAIController();

protected:

    virtual void OnPossess(APawn* InPawn) override;

    virtual void Tick(float DeltaSeconds) override;

    TWeakObjectPtr<ACombatEnemy> ControlledEnemy;

    FAI_Blackboard Blackboard;
    FAI_BehaviourTree BehaviourTree;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Combat", meta = (ClampMin = "50.0"))
    float DisengageRange = 260.0f;

    UPROPERTY(EditDefaultsOnly, Category = "AI|Combat", meta = (ClampMin = "50.0"))
    float AttackRange = 180.0f;

    /** Distance within which the Guardian can react to attacks */
    UPROPERTY(EditDefaultsOnly, Category = "AI|Guardian", meta = (ClampMin = "50.0"))
    float GuardianBlockRange = 260.0f;

    /** How directly the player must be in front of the Guardian */
    UPROPERTY(EditDefaultsOnly, Category = "AI|Guardian", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
    float GuardianFrontDotThreshold = 0.25f;

    bool bAttackStarted = false;

    /** Guardian has blocked an attack and is waiting to counter */
    bool bGuardianCounterattackPending = false;

    /** Guardian is currently performing its counterattack */
    bool bGuardianCounterattackStarted = false;

    void UpdateTarget();

    EAI_NodeStatus HandleGuardianDefence();
};
