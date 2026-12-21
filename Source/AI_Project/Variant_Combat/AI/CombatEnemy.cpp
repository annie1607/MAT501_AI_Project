
#include "CombatEnemy.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CombatAIController.h"
#include "Components/WidgetComponent.h"
#include "Engine/DamageEvents.h"
#include "CombatLifeBar.h"
#include "CombatEvaluationSubsystem.h"
#include "TimerManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"

// set up the enemy and its basic components
ACombatEnemy::ACombatEnemy()
{
    PrimaryActorTick.bCanEverTick = true;

    OnAttackMontageEnded.BindUObject(
        this,
        &ACombatEnemy::AttackMontageEnded
    );

    AIControllerClass = ACombatAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

    bUseControllerRotationYaw = false;

    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->bUseControllerDesiredRotation = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 720.0f, 0.0f);

    LifeBar = CreateDefaultSubobject<UWidgetComponent>(TEXT("LifeBar"));
    LifeBar->SetupAttachment(RootComponent);

    GetCapsuleComponent()->SetCapsuleSize(35.0f, 90.0f);

    CurrentHP = MaxHP;
}

// set the starting values based on the enemy type
void ACombatEnemy::BeginPlay()
{
    Super::BeginPlay();

    CurrentHP = MaxHP;
    bIsBlocking = false;
    NextAttackAllowedTime = 0.0f;

    float MovementSpeed = WardenMoveSpeed;

    switch (EnemyPersonality)
    {
    case ECombatEnemyPersonality::Berserker:
        MovementSpeed = BerserkerMoveSpeed;
        break;

    case ECombatEnemyPersonality::Guardian:
        MovementSpeed = GuardianMoveSpeed;
        break;

    case ECombatEnemyPersonality::Warden:
        MovementSpeed = WardenMoveSpeed;
        break;

    default:
        break;
    }

    GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;

    if (LifeBar)
    {
        LifeBarWidget = Cast<UCombatLifeBar>(
            LifeBar->GetUserWidgetObject()
        );
    }

    check(LifeBarWidget);

    LifeBarWidget->SetLifePercentage(1.0f);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[ENEMY] %s | Personality: %d | HP: %.1f | Speed: %.1f"),
        *GetName(),
        static_cast<int32>(EnemyPersonality),
        MaxHP,
        MovementSpeed
    );
}

// only the guardian can block, and not while attacking
void ACombatEnemy::SetBlocking(bool bNewBlocking)
{
    if (CurrentHP <= 0.0f || bIsAttacking)
    {
        bNewBlocking = false;
    }

    if (EnemyPersonality != ECombatEnemyPersonality::Guardian)
    {
        bNewBlocking = false;
    }

    if (bIsBlocking != bNewBlocking)
    {
        bIsBlocking = bNewBlocking;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("%s: %s"),
            *GetName(),
            bIsBlocking ? TEXT("GUARDIAN BLOCKING")
            : TEXT("GUARDIAN STOPPED BLOCKING")
        );
    }
}

// start a combo using the settings for this enemy
void ACombatEnemy::DoAIComboAttack()
{
    if (bIsAttacking ||
        !IsValid(ComboAttackMontage) ||
        !GetWorld())
    {
        return;
    }

    if (ComboSectionNames.Num() < 2)
    {
        return;
    }

    const float CurrentTime = GetWorld()->GetTimeSeconds();

    if (CurrentTime < NextAttackAllowedTime)
    {
        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

    if (!AnimInstance)
    {
        return;
    }

    bIsBlocking = false;
    ActorsHitThisAttack.Reset();

    // work out how many strikes can be used in this combo
    const int32 AvailableComboStrikes =
        ComboSectionNames.Num() - 1;

    int32 MinimumStrikes = 1;
    int32 MaximumStrikes = AvailableComboStrikes;

    switch (EnemyPersonality)
    {
    case ECombatEnemyPersonality::Berserker:
    {
        MinimumStrikes = BerserkerMinComboStrikes;
        MaximumStrikes = BerserkerMaxComboStrikes;

        const float HealthPercentage =
            MaxHP > 0.0f ? CurrentHP / MaxHP : 1.0f;

        if (HealthPercentage <= BerserkerLowHealthThreshold)
        {
            MaximumStrikes = BerserkerLowHealthMaxComboStrikes;

            GetCharacterMovement()->MaxWalkSpeed =
                BerserkerLowHealthMoveSpeed;
        }

        break;
    }

    case ECombatEnemyPersonality::Guardian:
        MinimumStrikes = GuardianMinComboStrikes;
        MaximumStrikes = GuardianMaxComboStrikes;
        break;

    case ECombatEnemyPersonality::Warden:
        MinimumStrikes = 1;
        MaximumStrikes = AvailableComboStrikes;
        break;

    default:
        break;
    }

    MinimumStrikes = FMath::Clamp(
        MinimumStrikes,
        1,
        AvailableComboStrikes
    );

    MaximumStrikes = FMath::Clamp(
        MaximumStrikes,
        MinimumStrikes,
        AvailableComboStrikes
    );

    TargetComboCount = FMath::RandRange(
        MinimumStrikes,
        MaximumStrikes
    );

    CurrentComboAttack = 0;
    bCancelComboAfterCurrentStrike = false;

    const float MontageLength = AnimInstance->Montage_Play(
        ComboAttackMontage,
        1.0f,
        EMontagePlayReturnType::MontageLength,
        0.0f,
        true
    );

    if (MontageLength > 0.0f)
    {
        bIsAttacking = true;

        float RecoveryTime = WardenAttackRecovery;

        switch (EnemyPersonality)
        {
        case ECombatEnemyPersonality::Berserker:
            RecoveryTime = BerserkerAttackRecovery;
            break;

        case ECombatEnemyPersonality::Guardian:
            RecoveryTime = GuardianAttackRecovery;
            break;

        case ECombatEnemyPersonality::Warden:
            RecoveryTime = WardenAttackRecovery;
            break;

        default:
            break;
        }

        NextAttackAllowedTime =
            CurrentTime + FMath::Max(0.0f, RecoveryTime);

        if (UCombatEvaluationSubsystem* Evaluation =
            GetWorld()->GetSubsystem<UCombatEvaluationSubsystem>())
        {
            Evaluation->RecordEnemyAttackStarted();
        }

        AnimInstance->Montage_SetEndDelegate(
            OnAttackMontageEnded,
            ComboAttackMontage
        );

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[AI][COMBO] %s | Personality: %d | Strikes: %d | Recovery: %.2f"),
            *GetName(),
            static_cast<int32>(EnemyPersonality),
            TargetComboCount,
            RecoveryTime
        );
    }
}

// choose and play the warden attack for its current phase
void ACombatEnemy::DoAIWardenAttack()
{
    if (EnemyPersonality != ECombatEnemyPersonality::Warden
        || bIsAttacking
        || !GetWorld())
    {
        return;
    }

    const float CurrentTime = GetWorld()->GetTimeSeconds();

    if (CurrentTime < NextAttackAllowedTime)
    {
        return;
    }

    // select attack according to current boss phase.
    UAnimMontage* SelectedMontage = bWardenPhaseTwo
        ? WardenJumpSlamMontage
        : WardenSwipeMontage;

    if (!IsValid(SelectedMontage))
    {
        UE_LOG(LogTemp, Error,
            TEXT("[WARDEN] Missing attack montage for Phase %d on %s"),
            bWardenPhaseTwo ? 2 : 1,
            *GetName());

        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

    if (!AnimInstance)
    {
        return;
    }

    bIsBlocking = false;
    ActorsHitThisAttack.Reset();

    // phase 2 plays its attack faster.
    const float PlayRate = bWardenPhaseTwo
        ? WardenPhaseTwoAttackRate
        : 1.0f;

    const float MontageLength = AnimInstance->Montage_Play(
        SelectedMontage,
        PlayRate,
        EMontagePlayReturnType::MontageLength,
        0.0f,
        true
    );

    if (MontageLength <= 0.0f)
    {
        UE_LOG(LogTemp, Error,
            TEXT("[WARDEN] Failed to play attack montage: %s"),
            *GetName());

        return;
    }

    bIsAttacking = true;

    // different recovery times for each phase.
    const float RecoveryTime = bWardenPhaseTwo
        ? WardenPhaseTwoRecovery
        : WardenAttackRecovery;

    NextAttackAllowedTime = CurrentTime +
        FMath::Max(0.0f, RecoveryTime);

    if (UCombatEvaluationSubsystem* Evaluation =
        GetWorld()->GetSubsystem<UCombatEvaluationSubsystem>())
    {
        Evaluation->RecordEnemyAttackStarted();
    }

    AnimInstance->Montage_SetEndDelegate(
        OnAttackMontageEnded,
        SelectedMontage
    );

    UE_LOG(LogTemp, Warning,
        TEXT("[WARDEN] %s | Phase %d | Attack: %s | Speed: %.2f | Recovery: %.2f"),
        *GetName(),
        bWardenPhaseTwo ? 2 : 1,
        bWardenPhaseTwo ? TEXT("JUMP SLAM") : TEXT("SWIPE"),
        PlayRate,
        RecoveryTime
    );
}


// start the charged attack and choose its loop count
void ACombatEnemy::DoAIChargedAttack()
{
    if (bIsAttacking || !IsValid(ChargedAttackMontage))
    {
        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

    if (!AnimInstance)
    {
        return;
    }

    bIsBlocking = false;
    ActorsHitThisAttack.Reset();

    TargetChargeLoops = FMath::RandRange(
        MinChargeLoops,
        MaxChargeLoops
    );

    CurrentChargeLoop = 0;

    const float MontageLength = AnimInstance->Montage_Play(
        ChargedAttackMontage,
        1.0f,
        EMontagePlayReturnType::MontageLength,
        0.0f,
        true
    );

    if (MontageLength > 0.0f)
    {
        bIsAttacking = true;

        if (UCombatEvaluationSubsystem* Evaluation =
            GetWorld()->GetSubsystem<UCombatEvaluationSubsystem>())
        {
            Evaluation->RecordEnemyAttackStarted();
        }

        AnimInstance->Montage_SetEndDelegate(
            OnAttackMontageEnded,
            ChargedAttackMontage
        );
    }
}

// reset the attack state when the animation finishes
void ACombatEnemy::AttackMontageEnded(
    UAnimMontage* Montage,
    bool bInterrupted
)
{
    bIsAttacking = false;
    ActorsHitThisAttack.Reset();

    OnAttackCompleted.ExecuteIfBound();
}

const FVector& ACombatEnemy::GetLastDangerLocation() const
{
    return LastDangerLocation;
}

float ACombatEnemy::GetLastDangerTime() const
{
    return LastDangerTime;
}

// check what the attack hit and apply damage once per target
void ACombatEnemy::DoAttackTrace(FName DamageSourceBone)
{
    if (!GetWorld() || !GetMesh() || CurrentHP <= 0.0f)
    {
        return;
    }

    TArray<FHitResult> OutHits;

    const FVector TraceStart =
        GetMesh()->GetSocketLocation(DamageSourceBone);

    const FVector TraceEnd =
        TraceStart + (GetActorForwardVector() * MeleeTraceDistance);

    FCollisionObjectQueryParams ObjectParams;
    ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

    FCollisionShape CollisionShape;
    CollisionShape.SetSphere(MeleeTraceRadius);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);

    if (!GetWorld()->SweepMultiByObjectType(
        OutHits,
        TraceStart,
        TraceEnd,
        FQuat::Identity,
        ObjectParams,
        CollisionShape,
        QueryParams))
    {
        return;
    }

    for (const FHitResult& CurrentHit : OutHits)
    {
        AActor* HitActor = CurrentHit.GetActor();

        if (!IsValid(HitActor))
        {
            continue;
        }

        if (!HitActor->ActorHasTag(FName("Player")))
        {
            continue;
        }

        TWeakObjectPtr<AActor> WeakHitActor(HitActor);

        if (ActorsHitThisAttack.Contains(WeakHitActor))
        {
            continue;
        }

        ICombatDamageable* Damageable =
            Cast<ICombatDamageable>(HitActor);

        if (!Damageable)
        {
            continue;
        }

        ActorsHitThisAttack.Add(WeakHitActor);

        FVector KnockbackDirection = -CurrentHit.ImpactNormal;

        KnockbackDirection.Z = 0.0f;
        KnockbackDirection.Normalize();

        const FVector Impulse =
            KnockbackDirection * MeleeKnockbackImpulse;

        Damageable->ApplyDamage(
            MeleeDamage,
            this,
            CurrentHit.ImpactPoint,
            Impulse
        );
    }
}

// flag the combo to stop after its current strike
void ACombatEnemy::RequestComboCancellation()
{
    bCancelComboAfterCurrentStrike = true;
}

// move to the next combo strike or stop the combo
void ACombatEnemy::CheckCombo()
{
    if (bCancelComboAfterCurrentStrike)
    {
        bCancelComboAfterCurrentStrike = false;

        if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
        {
            AnimInstance->Montage_Stop(
                0.15f,
                ComboAttackMontage
            );
        }

        return;
    }

    CurrentComboAttack++;

    if (CurrentComboAttack < TargetComboCount)
    {
        ActorsHitThisAttack.Reset();

        if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
        {
            AnimInstance->Montage_JumpToSection(
                ComboSectionNames[CurrentComboAttack],
                ComboAttackMontage
            );
        }
    }
}

// decide whether to loop again or use the final attack
void ACombatEnemy::CheckChargedAttack()
{
    ++CurrentChargeLoop;

    ActorsHitThisAttack.Reset();

    if (UAnimInstance* AnimInstance =
        GetMesh()->GetAnimInstance())
    {
        const FName NextSection =
            CurrentChargeLoop >= TargetChargeLoops
            ? ChargeAttackSection
            : ChargeLoopSection;

        AnimInstance->Montage_JumpToSection(
            NextSection,
            ChargedAttackMontage
        );
    }
}

// apply incoming damage and its knockback effect
void ACombatEnemy::ApplyDamage(
    float Damage,
    AActor* DamageCauser,
    const FVector& DamageLocation,
    const FVector& DamageImpulse
)
{
    if (CurrentHP <= 0.0f || Damage <= 0.0f)
    {
        return;
    }

    FDamageEvent DamageEvent;

    const float ActualDamage = TakeDamage(
        Damage,
        DamageEvent,
        nullptr,
        DamageCauser
    );

    if (ActualDamage <= 0.0f)
    {
        return;
    }

    const bool bBlockedPlayerAttack =
        bIsBlocking &&
        IsValid(DamageCauser) &&
        DamageCauser->ActorHasTag(FName("Player"));

    const float ImpulseMultiplier =
        bBlockedPlayerAttack
        ? FMath::Clamp(BlockDamageMultiplier, 0.0f, 1.0f)
        : 1.0f;

    const FVector AppliedImpulse =
        DamageImpulse * ImpulseMultiplier;

    GetCharacterMovement()->AddImpulse(
        AppliedImpulse,
        true
    );

    if (GetMesh()->IsSimulatingPhysics())
    {
        GetMesh()->AddImpulseAtLocation(
            AppliedImpulse * GetMesh()->GetMass(),
            DamageLocation
        );
    }

    if (UAnimInstance* AnimInstance =
        GetMesh()->GetAnimInstance())
    {
        AnimInstance->Montage_Stop(0.1f, ComboAttackMontage);
        AnimInstance->Montage_Stop(0.1f, ChargedAttackMontage);
        AnimInstance->Montage_Stop(0.1f, WardenSwipeMontage);
        AnimInstance->Montage_Stop(0.1f, WardenJumpSlamMontage);
    }

    ReceivedDamage(
        ActualDamage,
        DamageLocation,
        AppliedImpulse.GetSafeNormal()
    );
}

// handle the enemy death and remove it after a short delay
void ACombatEnemy::HandleDeath()
{
    bIsBlocking = false;

    if (LifeBar)
    {
        LifeBar->SetHiddenInGame(true);
    }

    if (UCombatEvaluationSubsystem* Evaluation =
        GetWorld()->GetSubsystem<UCombatEvaluationSubsystem>())
    {
        Evaluation->EndTrial(ECombatTrialOutcome::EnemyDefeated);
    }

    ActorsHitThisAttack.Reset();

    GetCapsuleComponent()->SetCollisionEnabled(
        ECollisionEnabled::NoCollision
    );

    GetCharacterMovement()->DisableMovement();

    GetMesh()->SetSimulatePhysics(true);

    OnEnemyDied.Broadcast();

    if (GetWorld())
    {
        GetWorld()->GetTimerManager().SetTimer(
            DeathTimer,
            this,
            &ACombatEnemy::RemoveFromLevel,
            DeathRemovalTime
        );
    }
}

// restore health without going over the maximum
void ACombatEnemy::ApplyHealing(float Healing, AActor* Healer)
{
    if (CurrentHP <= 0.0f || Healing <= 0.0f)
    {
        return;
    }

    CurrentHP = FMath::Clamp(
        CurrentHP + Healing,
        0.0f,
        MaxHP
    );

    if (LifeBarWidget && MaxHP > 0.0f)
    {
        LifeBarWidget->SetLifePercentage(
            CurrentHP / MaxHP
        );
    }
}

// remember where the danger came from
void ACombatEnemy::NotifyDanger(
    const FVector& DangerLocation,
    AActor* DangerSource
)
{
    if (DangerSource &&
        DangerSource->ActorHasTag(FName("Player")))
    {
        LastDangerLocation = DangerLocation;
        LastDangerTime = GetWorld()->GetTimeSeconds();
    }
}

// remove the enemy from the level
void ACombatEnemy::RemoveFromLevel()
{
    Destroy();
}

// update health and check if the warden should change phase
float ACombatEnemy::TakeDamage(
    float Damage,
    FDamageEvent const& DamageEvent,
    AController* EventInstigator,
    AActor* DamageCauser
)
{
    if (CurrentHP <= 0.0f || Damage <= 0.0f)
    {
        return 0.0f;
    }

    float AdjustedDamage = Damage;

    const bool bBlockedPlayerAttack =
        bIsBlocking &&
        IsValid(DamageCauser) &&
        DamageCauser->ActorHasTag(FName("Player"));

    if (bBlockedPlayerAttack)
    {
        AdjustedDamage *= FMath::Clamp(
            BlockDamageMultiplier,
            0.0f,
            1.0f
        );
    }

    const float ActualDamage = FMath::Min(
        AdjustedDamage,
        CurrentHP
    );
    // evaluate the health percentage after this hit. this makes the phase
    // transition happen on the hit that actually crosses the threshold.
    const float HealthAfterDamage = FMath::Max(0.0f, CurrentHP - ActualDamage);

    if (EnemyPersonality == ECombatEnemyPersonality::Warden
        && !bWardenPhaseTwo
        && MaxHP > 0.0f
        && (HealthAfterDamage / MaxHP) <= WardenPhaseTwoThreshold)
    {
        bWardenPhaseTwo = true;
        GetCharacterMovement()->MaxWalkSpeed = WardenPhaseTwoMoveSpeed;

        UE_LOG(LogTemp, Warning,
            TEXT("[WARDEN] PHASE TWO ACTIVATED! HP after hit: %.1f / %.1f | Speed: %.1f"),
            HealthAfterDamage,
            MaxHP,
            WardenPhaseTwoMoveSpeed);
    }
    if (UCombatEvaluationSubsystem* Evaluation =
        GetWorld()->GetSubsystem<UCombatEvaluationSubsystem>())
    {
        Evaluation->RecordEnemyDamageReceived(ActualDamage);
    }

    CurrentHP = FMath::Clamp(
        CurrentHP - ActualDamage,
        0.0f,
        MaxHP
    );

    if (CurrentHP <= 0.0f)
    {
        HandleDeath();
    }
    else
    {
        if (LifeBarWidget && MaxHP > 0.0f)
        {
            LifeBarWidget->SetLifePercentage(
                CurrentHP / MaxHP
            );
        }

        GetMesh()->SetPhysicsBlendWeight(0.5f);
        GetMesh()->SetBodySimulatePhysics(
            PelvisBoneName,
            false
        );
    }

    return ActualDamage;
}

// reset the hit reaction after landing
void ACombatEnemy::Landed(const FHitResult& Hit)
{
    Super::Landed(Hit);

    if (CurrentHP > 0.0f)
    {
        GetMesh()->SetPhysicsBlendWeight(0.0f);
    }

    OnEnemyLanded.ExecuteIfBound();
}

// clear any timers when the enemy is removed
void ACombatEnemy::EndPlay(
    EEndPlayReason::Type EndPlayReason
)
{
    Super::EndPlay(EndPlayReason);

    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(DeathTimer);
    }
}
