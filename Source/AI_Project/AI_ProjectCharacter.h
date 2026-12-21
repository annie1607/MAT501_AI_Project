
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "CombatDamageable.h"
#include "CombatAttacker.h"
#include "AI_ProjectCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UWidgetComponent;
class UCombatLifeBar;
class UAnimMontage;

struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(abstract)
class AAI_ProjectCharacter : public ACharacter,
    public ICombatDamageable,
    public ICombatAttacker
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components",
        meta = (AllowPrivateAccess = "true"))
    USpringArmComponent* CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components",
        meta = (AllowPrivateAccess = "true"))
    UCameraComponent* FollowCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components",
        meta = (AllowPrivateAccess = "true"))
    UWidgetComponent* HealthBar;

protected:

    // INPUT ACTIONS

    UPROPERTY(EditAnywhere, Category = "Input")
    UInputAction* JumpAction;

    UPROPERTY(EditAnywhere, Category = "Input")
    UInputAction* MoveAction;

    UPROPERTY(EditAnywhere, Category = "Input")
    UInputAction* LookAction;

    UPROPERTY(EditAnywhere, Category = "Input")
    UInputAction* MouseLookAction;

    UPROPERTY(EditAnywhere, Category = "Input|Combat")
    UInputAction* ComboAttackAction;

    UPROPERTY(EditAnywhere, Category = "Input|Combat")
    UInputAction* ChargedAttackAction;

    virtual void SetupPlayerInputComponent(
        class UInputComponent* PlayerInputComponent) override;

    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);

    virtual void BeginPlay() override;

    void UpdateHealthBar();

    UPROPERTY()
    UCombatLifeBar* HealthBarWidget;

public:

    AAI_ProjectCharacter();

    // MOVEMENT

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoMove(float Right, float Forward);

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoLook(float Yaw, float Pitch);

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoJumpStart();

    UFUNCTION(BlueprintCallable, Category = "Input")
    virtual void DoJumpEnd();

    // COMBO ATTACK

    UFUNCTION(BlueprintCallable, Category = "Player|Combat")
    void DoComboAttackStart();

    UFUNCTION(BlueprintCallable, Category = "Player|Combat")
    void DoComboAttackEnd();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Combo")
    UAnimMontage* ComboAttackMontage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Combo")
    TArray<FName> ComboSectionNames;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Combo")
    float AttackDamage = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Combo")
    float ComboInputCacheTimeTolerance = 0.45f;

    // CHARGED ATTACK

    UFUNCTION(BlueprintCallable, Category = "Player|Combat")
    void DoChargedAttackStart();

    UFUNCTION(BlueprintCallable, Category = "Player|Combat")
    void DoChargedAttackEnd();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Charged")
    UAnimMontage* ChargedAttackMontage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Charged")
    FName ChargeLoopSection = "Charge";

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Charged")
    FName ChargeAttackSection = "Attack";

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Charged")
    float ChargedAttackDamage = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Charged")
    float ChargedAttackStaminaCost = 35.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat|Charged")
    float ComboAttackStaminaCost = 10.0f;

    // GENERAL COMBAT SETTINGS

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat")
    float AttackRange = 75.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat")
    float AttackRadius = 55.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat")
    float AttackKnockback = 250.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat")
    float AttackLaunchImpulse = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat")
    float MaxStamina = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Combat")
    float CurrentStamina = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat")
    float StaminaRecoveryRate = 15.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Combat")
    float StaminaRecoveryDelay = 2.0f;

    // COMBAT ATTACKER INTERFACE

    virtual void DoAttackTrace(FName DamageSourceBone) override;

    virtual void CheckCombo() override;

    virtual void CheckChargedAttack() override;

    void ComboAttack();

    void ChargedAttack();

    void LoopOrResolveChargedAttack();

    void AttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

    bool ConsumeStamina(float Amount);

    void UpdateStamina(float DeltaTime);

    // PLAYER ATTACK STATE - READ BY ENEMY AI

    UFUNCTION(BlueprintPure, Category = "Player|Combat")
    bool IsCurrentlyAttacking() const
    {
        return bIsAttacking;
    }

    UFUNCTION(BlueprintPure, Category = "Player|Combat")
    bool IsPerformingChargedAttack() const
    {
        return bIsAttacking && bIsChargedAttack;
    }

    // COMBAT DAMAGE INTERFACE

    virtual void ApplyDamage(
        float Damage,
        AActor* DamageCauser,
        const FVector& DamageLocation,
        const FVector& DamageImpulse
    ) override;

    virtual void HandleDeath() override;

    virtual void ApplyHealing(
        float Healing,
        AActor* Healer
    ) override;

    virtual void NotifyDanger(
        const FVector& DangerLocation,
        AActor* DangerSource
    ) override;

    // PLAYER HEALTH

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Player|Health")
    float MaxHealth = 500.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Health")
    float CurrentHealth = 500.0f;

    FORCEINLINE USpringArmComponent* GetCameraBoom() const
    {
        return CameraBoom;
    }

    FORCEINLINE UCameraComponent* GetFollowCamera() const
    {
        return FollowCamera;
    }

    virtual void Tick(float DeltaTime) override;

private:

    // ATTACK STATE

    bool bIsAttacking = false;

    bool bIsChargingAttack = false;

    bool bIsChargedAttack = false;

    bool bHasLoopedChargedAttack = false;

    bool bHasReleasedChargedAttack = false;

    bool bIsDead = false;

    int32 ComboCount = 0;

    float CachedAttackInputTime = -1000.0f;

    float LastStaminaUseTime = 0.0f;

    FOnMontageEnded OnAttackMontageEnded;
};
