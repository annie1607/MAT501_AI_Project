
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CombatEvaluationSubsystem.generated.h"

class ACombatEnemy;
class ACombatCharacter;

UENUM(BlueprintType)
enum class ECombatTrialOutcome : uint8
{
    PlayerDefeated,
    EnemyDefeated,
    ManuallyStopped
};

UCLASS()
class AI_PROJECT_API UCombatEvaluationSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:

    void StartTrial(
        ACombatEnemy* Enemy,
        ACombatCharacter* Player
    );

    UFUNCTION(BlueprintCallable, Category = "Combat Evaluation")
    void EndTrial(ECombatTrialOutcome Outcome);

    void RecordEnemyAttackStarted();

    void RecordEnemyHit(float Damage);

    void RecordEnemyDamageReceived(float Damage);

    void RecordPlayerDamageReceived(float Damage);

    bool IsTrialActive() const
    {
        return bTrialActive;
    }

private:

    bool bTrialActive = false;

    int32 TrialID = 0;

    float TrialStartTime = 0.0f;

    TWeakObjectPtr<ACombatEnemy> ActiveEnemy;

    TWeakObjectPtr<ACombatCharacter> ActivePlayer;

    int32 EnemyAttackSequences = 0;

    int32 EnemySuccessfulHits = 0;

    float EnemyDamageDealt = 0.0f;

    float EnemyDamageReceived = 0.0f;

    float PlayerDamageReceived = 0.0f;

    void ExportTrial(ECombatTrialOutcome Outcome, float Duration);
};
