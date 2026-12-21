
#include "CombatAIController.h"

#include "CombatEnemy.h"
#include "CombatCharacter.h"

#include "AI_Node.h"
#include "AI_SelectorNode.h"
#include "AI_SequenceNode.h"
#include "AI_ConditionNode.h"
#include "AI_ActionNode.h"

#include "CombatEvaluationSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "GameFramework/Actor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"

// set up ticking so the ai can make decisions every frame
ACombatAIController::ACombatAIController()
{
    PrimaryActorTick.bCanEverTick = true;
    bAttachToPawn = true;
}

// set up the behaviour tree when this controller gets an enemy
void ACombatAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    ControlledEnemy = Cast<ACombatEnemy>(InPawn);

    if (!ControlledEnemy.IsValid())
    {
        UE_LOG(LogTemp, Error,
            TEXT("[AI] Failed to possess CombatEnemy."));
        return;
    }

    UE_LOG(LogTemp, Warning,
        TEXT("[AI] Possessed enemy: %s | Personality: %d"),
        *ControlledEnemy->GetName(),
        static_cast<int32>(ControlledEnemy->EnemyPersonality));

    bAttackStarted = false;
    bGuardianCounterattackPending = false;
    bGuardianCounterattackStarted = false;

    ControlledEnemy->SetBlocking(false);

    // the selector checks each behaviour in priority order
    TSharedPtr<FAI_SelectorNode> Root =
        MakeShared<FAI_SelectorNode>();

    // branch 1: guardian defence

    TSharedPtr<FAI_ActionNode> GuardianDefence =
        MakeShared<FAI_ActionNode>([this]()
            {
                return HandleGuardianDefence();
            });

    Root->AddChild(GuardianDefence);

    // branch 2: attack player

    TSharedPtr<FAI_SequenceNode> AttackSequence =
        MakeShared<FAI_SequenceNode>();

    AttackSequence->AddChild(
        MakeShared<FAI_ConditionNode>([this]()
            {
                return ControlledEnemy.IsValid()
                    && IsValid(Blackboard.TargetActor)
                    && Blackboard.bIsTargetInRange;
            })
    );

    AttackSequence->AddChild(
        MakeShared<FAI_ActionNode>([this]()
            {
                if (!ControlledEnemy.IsValid()
                    || !IsValid(Blackboard.TargetActor))
                {
                    UE_LOG(LogTemp, Warning,
                        TEXT("[AI][ATTACK] Invalid enemy or target."));
                    return EAI_NodeStatus::Failure;
                }

                SetFocus(
                    Blackboard.TargetActor,
                    EAIFocusPriority::Gameplay
                );

                if (!bAttackStarted)
                {
                    UE_LOG(LogTemp, Warning,
                        TEXT("[AI][ATTACK] Starting combo: %s"),
                        *ControlledEnemy->GetName());

                    StopMovement();

                    ControlledEnemy->GetCharacterMovement()
                        ->StopMovementImmediately();

                    if (ControlledEnemy->EnemyPersonality ==
                        ECombatEnemyPersonality::Warden)
                    {
                        ControlledEnemy->DoAIWardenAttack();
                    }
                    else
                    {
                        ControlledEnemy->DoAIComboAttack();
                    }

                    bAttackStarted = ControlledEnemy->IsAttacking();

                    UE_LOG(LogTemp, Warning,
                        TEXT("[AI][ATTACK] Start result: %s | IsAttacking: %s"),
                        *ControlledEnemy->GetName(),
                        bAttackStarted ? TEXT("TRUE") : TEXT("FALSE"));

                    if (bAttackStarted)
                    {
                        return EAI_NodeStatus::Running;
                    }

                    return EAI_NodeStatus::Failure;
                }

                if (ControlledEnemy->IsAttacking())
                {
                    return EAI_NodeStatus::Running;
                }

                UE_LOG(LogTemp, Warning,
                    TEXT("[AI][ATTACK] Attack ended or was interrupted: %s"),
                    *ControlledEnemy->GetName());

                bAttackStarted = false;

                return EAI_NodeStatus::Success;
            })
    );

    Root->AddChild(AttackSequence);

    // branch 3: approach player

    TSharedPtr<FAI_SequenceNode> ApproachSequence =
        MakeShared<FAI_SequenceNode>();

    ApproachSequence->AddChild(
        MakeShared<FAI_ConditionNode>([this]()
            {
                return ControlledEnemy.IsValid()
                    && IsValid(Blackboard.TargetActor);
            })
    );

    ApproachSequence->AddChild(
        MakeShared<FAI_ActionNode>([this]()
            {
                if (!ControlledEnemy.IsValid()
                    || !IsValid(Blackboard.TargetActor))
                {
                    UE_LOG(LogTemp, Warning,
                        TEXT("[AI][MOVE] Cannot approach: invalid target."));

                    StopMovement();
                    return EAI_NodeStatus::Failure;
                }

                SetFocus(
                    Blackboard.TargetActor,
                    EAIFocusPriority::Gameplay
                );

                if (Blackboard.bIsTargetInRange)
                {
                    StopMovement();

                    ControlledEnemy->GetCharacterMovement()
                        ->StopMovementImmediately();

                    return EAI_NodeStatus::Success;
                }

                if (GetMoveStatus() != EPathFollowingStatus::Moving)
                {
                    const EPathFollowingRequestResult::Type MoveResult =
                        MoveToActor(
                            Blackboard.TargetActor,
                            AttackRange * 0.8f
                        );

                    UE_LOG(LogTemp, Warning,
                        TEXT("[AI][MOVE] MoveToActor requested | Result: %d | Distance: %.1f | Enemy: %s"),
                        static_cast<int32>(MoveResult),
                        Blackboard.DistanceToTarget,
                        *ControlledEnemy->GetName());
                }

                return EAI_NodeStatus::Running;
            })
    );

    Root->AddChild(ApproachSequence);

    BehaviourTree.SetRoot(Root);

    UE_LOG(LogTemp, Warning,
        TEXT("[AI] Behaviour Tree initialized for %s"),
        *ControlledEnemy->GetName());
}

// handle the guardian's block and counterattack behaviour
EAI_NodeStatus ACombatAIController::HandleGuardianDefence()
{
    if (!ControlledEnemy.IsValid())
    {
        return EAI_NodeStatus::Failure;
    }

    if (ControlledEnemy->EnemyPersonality !=
        ECombatEnemyPersonality::Guardian)
    {
        ControlledEnemy->SetBlocking(false);

        bGuardianCounterattackPending = false;
        bGuardianCounterattackStarted = false;

        return EAI_NodeStatus::Failure;
    }

    ACombatCharacter* Player =
        Cast<ACombatCharacter>(Blackboard.TargetActor);

    if (!IsValid(Player))
    {
        ControlledEnemy->SetBlocking(false);

        bGuardianCounterattackPending = false;
        bGuardianCounterattackStarted = false;

        UE_LOG(LogTemp, Warning,
            TEXT("[AI][GUARDIAN] Player target invalid."));

        return EAI_NodeStatus::Failure;
    }

    if (bGuardianCounterattackStarted)
    {
        ControlledEnemy->SetBlocking(false);

        if (ControlledEnemy->IsAttacking())
        {
            return EAI_NodeStatus::Running;
        }

        UE_LOG(LogTemp, Warning,
            TEXT("[AI][GUARDIAN] Counterattack finished or interrupted."));

        bGuardianCounterattackStarted = false;

        return EAI_NodeStatus::Success;
    }

    const FVector EnemyLocation =
        ControlledEnemy->GetActorLocation();

    const FVector PlayerLocation =
        Player->GetActorLocation();

    const float Distance = FVector::Dist(
        EnemyLocation,
        PlayerLocation
    );

    FVector DirectionToPlayer =
        PlayerLocation - EnemyLocation;

    DirectionToPlayer.Z = 0.0f;
    DirectionToPlayer.Normalize();

    const float FrontDot = FVector::DotProduct(
        ControlledEnemy->GetActorForwardVector(),
        DirectionToPlayer
    );

    const bool bPlayerIsInFront =
        FrontDot >= GuardianFrontDotThreshold;

    const bool bPlayerIsAttacking =
        Player->IsCurrentlyAttacking();

    const bool bCanBlock =
        bPlayerIsAttacking
        && Distance <= GuardianBlockRange
        && bPlayerIsInFront;

    if (bGuardianCounterattackPending)
    {
        if (bPlayerIsAttacking)
        {
            ControlledEnemy->SetBlocking(bCanBlock);

            return EAI_NodeStatus::Running;
        }

        UE_LOG(LogTemp, Warning,
            TEXT("[AI][GUARDIAN] Player attack ended. Starting counterattack."));

        ControlledEnemy->SetBlocking(false);

        bGuardianCounterattackPending = false;

        StopMovement();

        ControlledEnemy->GetCharacterMovement()
            ->StopMovementImmediately();

        SetFocus(
            Blackboard.TargetActor,
            EAIFocusPriority::Gameplay
        );

        ControlledEnemy->DoAIComboAttack();

        bGuardianCounterattackStarted =
            ControlledEnemy->IsAttacking();

        UE_LOG(LogTemp, Warning,
            TEXT("[AI][GUARDIAN] Counterattack started: %s"),
            bGuardianCounterattackStarted ? TEXT("TRUE") : TEXT("FALSE"));

        if (bGuardianCounterattackStarted)
        {
            return EAI_NodeStatus::Running;
        }

        return EAI_NodeStatus::Failure;
    }

    if (ControlledEnemy->IsAttacking())
    {
        ControlledEnemy->SetBlocking(false);

        return EAI_NodeStatus::Failure;
    }

    if (bCanBlock)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[AI][GUARDIAN] Blocking player attack. Distance: %.1f | FrontDot: %.2f"),
            Distance,
            FrontDot);

        StopMovement();

        ControlledEnemy->GetCharacterMovement()
            ->StopMovementImmediately();

        SetFocus(
            Blackboard.TargetActor,
            EAIFocusPriority::Gameplay
        );

        ControlledEnemy->SetBlocking(true);

        bGuardianCounterattackPending = true;

        return EAI_NodeStatus::Running;
    }

    ControlledEnemy->SetBlocking(false);

    return EAI_NodeStatus::Failure;
}

// update the target and run the behaviour tree
void ACombatAIController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UpdateTarget();

    if (bAttackStarted
        && ControlledEnemy.IsValid()
        && ControlledEnemy->IsAttacking()
        && ControlledEnemy->EnemyPersonality != ECombatEnemyPersonality::Warden)
    {
        AActor* TargetActor = Blackboard.TargetActor;

        if (IsValid(TargetActor))
        {
            const float Distance = FVector::Dist(
                ControlledEnemy->GetActorLocation(),
                TargetActor->GetActorLocation()
            );

            if (Distance > DisengageRange)
            {
                UE_LOG(LogTemp, Warning,
                    TEXT("[AI][ATTACK] Cancelling combo: target too far. Distance: %.1f"),
                    Distance);

                ControlledEnemy->RequestComboCancellation();
            }
        }
    }

    BehaviourTree.Tick();
}

// find the player and keep the distance updated
void ACombatAIController::UpdateTarget()
{
    if (!ControlledEnemy.IsValid())
    {
        return;
    }

    AActor* Target = Blackboard.TargetActor;

    if (!IsValid(Target) ||
        !Target->ActorHasTag(FName("Player")))
    {
        TArray<AActor*> PlayerActors;

        UGameplayStatics::GetAllActorsWithTag(
            GetWorld(),
            FName("Player"),
            PlayerActors
        );

        Target = PlayerActors.Num() > 0
            ? PlayerActors[0]
            : nullptr;

        if (Target)
        {
            Blackboard.SetTarget(Target);

            UE_LOG(LogTemp, Warning,
                TEXT("[AI][TARGET] Player acquired: %s"),
                *Target->GetName());

            ACombatCharacter* Player =
                Cast<ACombatCharacter>(Target);

            if (Player && ControlledEnemy.IsValid())
            {
                if (UCombatEvaluationSubsystem* Evaluation =
                    GetWorld()->GetSubsystem<UCombatEvaluationSubsystem>())
                {
                    if (!Evaluation->IsTrialActive())
                    {
                        UE_LOG(LogTemp, Warning,
                            TEXT("[AI][EVALUATION] Starting trial."));

                        Evaluation->StartTrial(
                            ControlledEnemy.Get(),
                            Player
                        );
                    }
                }
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning,
                TEXT("[AI][TARGET] No Player-tagged actor found."));

            Blackboard.ClearTarget();
        }
    }

    if (IsValid(Target))
    {
        SetFocus(
            Target,
            EAIFocusPriority::Gameplay
        );

        const float Distance = FVector::Dist(
            ControlledEnemy->GetActorLocation(),
            Target->GetActorLocation()
        );

        Blackboard.DistanceToTarget = Distance;
        Blackboard.bIsTargetInRange = Distance <= AttackRange;
    }
    else
    {
        ClearFocus(EAIFocusPriority::Gameplay);
        StopMovement();
    }
}
