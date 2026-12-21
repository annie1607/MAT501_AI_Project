
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CombatAttacker.h"
#include "CombatDamageable.h"
#include "Animation/AnimMontage.h"
#include "Engine/TimerHandle.h"
#include "CombatEnemy.generated.h"

class UWidgetComponent;
class UCombatLifeBar;
class UAnimMontage;

UENUM(BlueprintType)
enum class ECombatEnemyPersonality : uint8
{
    Berserker UMETA(DisplayName = "Berserker"),
    Guardian UMETA(DisplayName = "Guardian"),
    Warden UMETA(DisplayName = "Warden")
};

DECLARE_DELEGATE(FOnEnemyAttackCompleted);
DECLARE_DELEGATE(FOnEnemyLanded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyDied);

UCLASS(abstract)
class ACombatEnemy : public ACharacter, public ICombatAttacker, public ICombatDamageable
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    UWidgetComponent* LifeBar;

public:

    ACombatEnemy();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = 0, ClampMax = 100))
    float CurrentHP = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Personality")
    ECombatEnemyPersonality EnemyPersonality = ECombatEnemyPersonality::Berserker;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI|Defence")
    bool bIsBlocking = false;

    void SetBlocking(bool bNewBlocking);

    bool IsBlocking() const
    {
        return bIsBlocking;
    }

protected:

    UPROPERTY(EditAnywhere, Category = "Damage")
    float MaxHP = 30.0f;

    UPROPERTY(EditAnywhere, Category = "Damage")
    FName PelvisBoneName;

    UPROPERTY(EditAnywhere, Category = "Damage")
    UCombatLifeBar* LifeBarWidget;

    bool bIsAttacking = false;

    // Personality movement tuning
    UPROPERTY(EditAnywhere, Category = "AI|Personality|Movement")
    float BerserkerMoveSpeed = 650.0f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Movement")
    float BerserkerLowHealthMoveSpeed = 750.0f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Movement")
    float GuardianMoveSpeed = 350.0f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Movement")
    float WardenMoveSpeed = 450.0f;

    // Berserker aggression tuning
    UPROPERTY(EditAnywhere, Category = "AI|Personality|Berserker", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float BerserkerLowHealthThreshold = 0.5f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Berserker", meta = (ClampMin = 1, ClampMax = 10))
    int32 BerserkerMinComboStrikes = 2;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Berserker", meta = (ClampMin = 1, ClampMax = 10))
    int32 BerserkerMaxComboStrikes = 3;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Berserker", meta = (ClampMin = 1, ClampMax = 10))
    int32 BerserkerLowHealthMaxComboStrikes = 4;

    // Guardian tuning
    UPROPERTY(EditAnywhere, Category = "AI|Personality|Guardian", meta = (ClampMin = 1, ClampMax = 10))
    int32 GuardianMinComboStrikes = 1;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Guardian", meta = (ClampMin = 1, ClampMax = 10))
    int32 GuardianMaxComboStrikes = 2;

    // Time before the next normal combo can begin
    UPROPERTY(EditAnywhere, Category = "AI|Personality|Recovery")
    float BerserkerAttackRecovery = 0.45f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Recovery")
    float GuardianAttackRecovery = 1.5f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Recovery")
    float WardenAttackRecovery = 1.0f;

    float NextAttackAllowedTime = 0.0f;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Trace", meta = (ClampMin = 0, ClampMax = 500, Units = "cm"))
    float MeleeTraceDistance = 75.0f;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Trace", meta = (ClampMin = 0, ClampMax = 500, Units = "cm"))
    float MeleeTraceRadius = 50.0f;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage", meta = (ClampMin = 0, ClampMax = 100))
    float MeleeDamage = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm/s"))
    float MeleeKnockbackImpulse = 150.0f;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Damage", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm/s"))
    float MeleeLaunchImpulse = 350.0f;

    UPROPERTY(EditAnywhere, Category = "AI|Defence", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float BlockDamageMultiplier = 0.25f;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Combo")
    UAnimMontage* ComboAttackMontage;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Combo")
    TArray<FName> ComboSectionNames;

    int32 TargetComboCount = 0;
    int32 CurrentComboAttack = 0;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
    UAnimMontage* ChargedAttackMontage;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
    FName ChargeLoopSection;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged")
    FName ChargeAttackSection;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged", meta = (ClampMin = 1, ClampMax = 20))
    int32 MinChargeLoops = 2;

    UPROPERTY(EditAnywhere, Category = "Melee Attack|Charged", meta = (ClampMin = 1, ClampMax = 20))
    int32 MaxChargeLoops = 5;

    int32 TargetChargeLoops = 0;
    int32 CurrentChargeLoop = 0;

    UPROPERTY(EditAnywhere, Category = "Death")
    float DeathRemovalTime = 5.0f;

    FTimerHandle DeathTimer;

    FOnMontageEnded OnAttackMontageEnded;

    FVector LastDangerLocation = FVector::ZeroVector;
    float LastDangerTime = -1000.0f;

    // Warden boss behaviour: one reliable in-place swipe in both phases.
    // Warden boss attacks
    UPROPERTY(EditAnywhere, Category = "AI|Personality|Warden|Attacks")
    UAnimMontage* WardenSwipeMontage = nullptr;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Warden|Attacks")
    UAnimMontage* WardenJumpSlamMontage = nullptr;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Warden|Phases",
        meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float WardenPhaseTwoThreshold = 0.5f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Warden|Phases",
        meta = (ClampMin = "0.0"))
    float WardenPhaseTwoMoveSpeed = 600.0f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Warden|Phases",
        meta = (ClampMin = "0.0"))
    float WardenPhaseTwoRecovery = 0.65f;

    UPROPERTY(EditAnywhere, Category = "AI|Personality|Warden|Phases",
        meta = (ClampMin = "0.1", ClampMax = "3.0"))
    float WardenPhaseTwoAttackRate = 1.15f;

    bool bWardenPhaseTwo = false;

public:

    FOnEnemyAttackCompleted OnAttackCompleted;
    FOnEnemyLanded OnEnemyLanded;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnEnemyDied OnEnemyDied;

    void DoAIComboAttack();
    void DoAIWardenAttack();
    void RequestComboCancellation();

    void DoAIChargedAttack();

    bool IsAttacking() const
    {
        return bIsAttacking;
    }

    void AttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

    const FVector& GetLastDangerLocation() const;
    float GetLastDangerTime() const;

    virtual void DoAttackTrace(FName DamageSourceBone) override;

    UFUNCTION(BlueprintCallable, Category = "Attacker")
    virtual void CheckCombo() override;

    UFUNCTION(BlueprintCallable, Category = "Attacker")
    virtual void CheckChargedAttack() override;

    virtual void ApplyDamage(
        float Damage,
        AActor* DamageCauser,
        const FVector& DamageLocation,
        const FVector& DamageImpulse
    ) override;

    virtual void HandleDeath() override;

    virtual void ApplyHealing(float Healing, AActor* Healer) override;

    virtual void NotifyDanger(
        const FVector& DangerLocation,
        AActor* DangerSource
    ) override;

protected:

    void RemoveFromLevel();

    bool bCancelComboAfterCurrentStrike = false;

public:

    virtual float TakeDamage(
        float Damage,
        struct FDamageEvent const& DamageEvent,
        AController* EventInstigator,
        AActor* DamageCauser
    ) override;

    virtual void Landed(const FHitResult& Hit) override;

protected:

    UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
    void ReceivedDamage(
        float Damage,
        const FVector& ImpactPoint,
        const FVector& DamageDirection
    );

    virtual void BeginPlay() override;

    TSet<TWeakObjectPtr<AActor>> ActorsHitThisAttack;

    virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
};
