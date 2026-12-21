
#include "AI_ProjectCharacter.h"

#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "CombatEvaluationSubsystem.h"
#include "CombatEnemy.h"
#include "AI_Project.h"
#include "GameFramework/PlayerController.h"
#include "CombatLifeBar.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

AAI_ProjectCharacter::AAI_ProjectCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

    GetCharacterMovement()->JumpZVelocity = 500.f;
    GetCharacterMovement()->AirControl = 0.35f;
    GetCharacterMovement()->MaxWalkSpeed = 500.f;
    GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
    GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
    GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

    // Camera boom
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 400.0f;
    CameraBoom->bUsePawnControlRotation = true;

    // Player tag for AI detection
    Tags.Add(FName("Player"));

    // Follow camera
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    // Player health bar
    HealthBar = CreateDefaultSubobject<UWidgetComponent>(TEXT("PlayerHealthBar"));
    HealthBar->SetupAttachment(RootComponent);
    HealthBar->SetRelativeLocation(FVector(0.0f, 0.0f, 115.0f));
    HealthBar->SetWidgetSpace(EWidgetSpace::World);
    HealthBar->SetDrawSize(FVector2D(120.0f, 16.0f));
    HealthBar->SetPivot(FVector2D(0.5f, 0.5f));

    CurrentHealth = MaxHealth;
    CurrentStamina = MaxStamina;

    OnAttackMontageEnded.BindUObject(
        this,
        &AAI_ProjectCharacter::AttackMontageEnded
    );
}

void AAI_ProjectCharacter::BeginPlay()
{
    Super::BeginPlay();

    CurrentHealth = MaxHealth;
    CurrentStamina = MaxStamina;

    bIsDead = false;
    bIsAttacking = false;
    bIsChargingAttack = false;
    bIsChargedAttack = false;

    if (HealthBar)
    {
        HealthBar->InitWidget();

        HealthBarWidget = Cast<UCombatLifeBar>(
            HealthBar->GetUserWidgetObject()
        );

        if (HealthBarWidget)
        {
            UpdateHealthBar();
        }
        else
        {
            UE_LOG(
                LogAI_Project,
                Error,
                TEXT("Player HealthBar widget failed to initialise.")
            );
        }
    }
}

void AAI_ProjectCharacter::UpdateHealthBar()
{
    if (!HealthBarWidget)
    {
        if (!HealthBar)
        {
            return;
        }

        HealthBar->InitWidget();

        HealthBarWidget = Cast<UCombatLifeBar>(
            HealthBar->GetUserWidgetObject()
        );
    }

    if (!HealthBarWidget)
    {
        return;
    }

    const float HealthPercentage = MaxHealth > 0.0f
        ? FMath::Clamp(CurrentHealth / MaxHealth, 0.0f, 1.0f)
        : 0.0f;

    HealthBarWidget->SetLifePercentage(HealthPercentage);
    HealthBarWidget->SetBarColor(FLinearColor::Red);
}

void AAI_ProjectCharacter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInputComponent =
        Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        // Jump
        EnhancedInputComponent->BindAction(
            JumpAction,
            ETriggerEvent::Started,
            this,
            &ACharacter::Jump
        );

        EnhancedInputComponent->BindAction(
            JumpAction,
            ETriggerEvent::Completed,
            this,
            &ACharacter::StopJumping
        );

        // Movement
        EnhancedInputComponent->BindAction(
            MoveAction,
            ETriggerEvent::Triggered,
            this,
            &AAI_ProjectCharacter::Move
        );

        // Mouse look
        EnhancedInputComponent->BindAction(
            MouseLookAction,
            ETriggerEvent::Triggered,
            this,
            &AAI_ProjectCharacter::Look
        );

        EnhancedInputComponent->BindAction(
            LookAction,
            ETriggerEvent::Triggered,
            this,
            &AAI_ProjectCharacter::Look
        );

        // Combo attack
        if (ComboAttackAction)
        {
            EnhancedInputComponent->BindAction(
                ComboAttackAction,
                ETriggerEvent::Started,
                this,
                &AAI_ProjectCharacter::DoComboAttackStart
            );
        }
        else
        {
            UE_LOG(
                LogAI_Project,
                Warning,
                TEXT("ComboAttackAction is not assigned.")
            );
        }

        // Charged attack
        if (ChargedAttackAction)
        {
            EnhancedInputComponent->BindAction(
                ChargedAttackAction,
                ETriggerEvent::Started,
                this,
                &AAI_ProjectCharacter::DoChargedAttackStart
            );

            EnhancedInputComponent->BindAction(
                ChargedAttackAction,
                ETriggerEvent::Completed,
                this,
                &AAI_ProjectCharacter::DoChargedAttackEnd
            );

            EnhancedInputComponent->BindAction(
                ChargedAttackAction,
                ETriggerEvent::Canceled,
                this,
                &AAI_ProjectCharacter::DoChargedAttackEnd
            );
        }
        else
        {
            UE_LOG(
                LogAI_Project,
                Warning,
                TEXT("ChargedAttackAction is not assigned.")
            );
        }
    }
    else
    {
        UE_LOG(
            LogAI_Project,
            Error,
            TEXT("'%s' Failed to find an Enhanced Input component!"),
            *GetNameSafe(this)
        );
    }
}

void AAI_ProjectCharacter::Move(const FInputActionValue& Value)
{
    FVector2D MovementVector = Value.Get<FVector2D>();

    DoMove(MovementVector.X, MovementVector.Y);
}

void AAI_ProjectCharacter::Look(const FInputActionValue& Value)
{
    FVector2D LookAxisVector = Value.Get<FVector2D>();

    DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AAI_ProjectCharacter::DoMove(float Right, float Forward)
{
    if (GetController() != nullptr && !bIsDead)
    {
        const FRotator Rotation = GetController()->GetControlRotation();
        const FRotator YawRotation(0, Rotation.Yaw, 0);

        const FVector ForwardDirection =
            FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

        const FVector RightDirection =
            FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

        AddMovementInput(ForwardDirection, Forward);
        AddMovementInput(RightDirection, Right);
    }
}

void AAI_ProjectCharacter::DoLook(float Yaw, float Pitch)
{
    if (GetController() != nullptr && !bIsDead)
    {
        AddControllerYawInput(Yaw);
        AddControllerPitchInput(Pitch);
    }
}

void AAI_ProjectCharacter::DoJumpStart()
{
    Jump();
}

void AAI_ProjectCharacter::DoJumpEnd()
{
    StopJumping();
}

// ----------------------------------------------------
// COMBO ATTACK INPUT
// ----------------------------------------------------

void AAI_ProjectCharacter::DoComboAttackStart()
{
    if (bIsDead)
    {
        return;
    }

    if (bIsAttacking)
    {
        CachedAttackInputTime = GetWorld()->GetTimeSeconds();
        return;
    }

    ComboAttack();
}

void AAI_ProjectCharacter::DoComboAttackEnd()
{
    // Combo progression is handled by animation notifies.
}

// ----------------------------------------------------
// CHARGED ATTACK INPUT
// ----------------------------------------------------

void AAI_ProjectCharacter::DoChargedAttackStart()
{
    if (bIsDead)
    {
        return;
    }

    bIsChargingAttack = true;

    if (bIsAttacking)
    {
        if (!bHasLoopedChargedAttack)
        {
            bHasReleasedChargedAttack = false;
        }

        CachedAttackInputTime = GetWorld()->GetTimeSeconds();
        return;
    }

    ChargedAttack();
}

void AAI_ProjectCharacter::DoChargedAttackEnd()
{
    bIsChargingAttack = false;

    if (bHasLoopedChargedAttack && !bHasReleasedChargedAttack)
    {
        bHasReleasedChargedAttack = true;
        LoopOrResolveChargedAttack();
    }
}

// ----------------------------------------------------
// STAMINA
// ----------------------------------------------------

bool AAI_ProjectCharacter::ConsumeStamina(float Amount)
{
    if (Amount <= 0.0f || CurrentStamina < Amount)
    {
        UE_LOG(
            LogAI_Project,
            Warning,
            TEXT("Not enough stamina to attack.")
        );

        return false;
    }

    CurrentStamina -= Amount;
    LastStaminaUseTime = GetWorld()->GetTimeSeconds();

    return true;
}

void AAI_ProjectCharacter::UpdateStamina(float DeltaTime)
{
    if (CurrentStamina >= MaxStamina)
    {
        return;
    }

    const float CurrentTime = GetWorld()->GetTimeSeconds();

    if (CurrentTime - LastStaminaUseTime >= StaminaRecoveryDelay)
    {
        CurrentStamina = FMath::Clamp(
            CurrentStamina + StaminaRecoveryRate * DeltaTime,
            0.0f,
            MaxStamina
        );
    }
}

void AAI_ProjectCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsDead)
    {
        UpdateStamina(DeltaTime);
    }
}

// ----------------------------------------------------
// PLAY COMBO MONTAGE
// ----------------------------------------------------

void AAI_ProjectCharacter::ComboAttack()
{
    if (bIsDead || bIsAttacking)
    {
        return;
    }

    if (!ComboAttackMontage)
    {
        UE_LOG(
            LogAI_Project,
            Error,
            TEXT("ComboAttackMontage is not assigned.")
        );

        return;
    }

    if (ComboSectionNames.Num() == 0)
    {
        UE_LOG(
            LogAI_Project,
            Error,
            TEXT("ComboSectionNames is empty.")
        );

        return;
    }

    if (!ConsumeStamina(ComboAttackStaminaCost))
    {
        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

    if (!AnimInstance)
    {
        return;
    }

    bIsAttacking = true;
    bIsChargedAttack = false;
    ComboCount = 0;

    const float MontageLength = AnimInstance->Montage_Play(
        ComboAttackMontage,
        1.0f,
        EMontagePlayReturnType::MontageLength,
        0.0f,
        true
    );

    if (MontageLength > 0.0f)
    {
        AnimInstance->Montage_SetEndDelegate(
            OnAttackMontageEnded,
            ComboAttackMontage
        );

        UE_LOG(
            LogAI_Project,
            Warning,
            TEXT("Player combo attack started.")
        );
    }
    else
    {
        bIsAttacking = false;
    }
}

// ----------------------------------------------------
// PLAY CHARGED MONTAGE
// ----------------------------------------------------

void AAI_ProjectCharacter::ChargedAttack()
{
    if (bIsDead || bIsAttacking)
    {
        return;
    }

    if (!ChargedAttackMontage)
    {
        UE_LOG(
            LogAI_Project,
            Error,
            TEXT("ChargedAttackMontage is not assigned.")
        );

        return;
    }

    if (!ConsumeStamina(ChargedAttackStaminaCost))
    {
        bIsChargingAttack = false;
        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

    if (!AnimInstance)
    {
        return;
    }

    bIsAttacking = true;
    bIsChargedAttack = true;

    bHasLoopedChargedAttack = false;
    bHasReleasedChargedAttack = false;

    const float MontageLength = AnimInstance->Montage_Play(
        ChargedAttackMontage,
        1.0f,
        EMontagePlayReturnType::MontageLength,
        0.0f,
        true
    );

    if (MontageLength > 0.0f)
    {
        AnimInstance->Montage_SetEndDelegate(
            OnAttackMontageEnded,
            ChargedAttackMontage
        );

        UE_LOG(
            LogAI_Project,
            Warning,
            TEXT("Player charged attack started.")
        );
    }
    else
    {
        bIsAttacking = false;
        bIsChargedAttack = false;
    }
}

// ----------------------------------------------------
// MONTAGE COMPLETED
// ----------------------------------------------------

void AAI_ProjectCharacter::AttackMontageEnded(
    UAnimMontage* Montage,
    bool bInterrupted)
{
    bIsAttacking = false;

    if (bInterrupted)
    {
        bIsChargingAttack = false;
        bIsChargedAttack = false;
        bHasLoopedChargedAttack = false;
        bHasReleasedChargedAttack = false;
        CachedAttackInputTime = -1000.0f;
        return;
    }

    if (GetWorld()->GetTimeSeconds() - CachedAttackInputTime
        <= ComboInputCacheTimeTolerance)
    {
        CachedAttackInputTime = -1000.0f;

        if (bIsChargingAttack)
        {
            ChargedAttack();
        }
        else
        {
            bIsChargedAttack = false;
            ComboAttack();
        }
    }
    else
    {
        bIsChargingAttack = false;
        bIsChargedAttack = false;
        bHasLoopedChargedAttack = false;
        bHasReleasedChargedAttack = false;
    }
}

// ----------------------------------------------------
// ANIMATION NOTIFY: ATTACK TRACE
// ----------------------------------------------------

void AAI_ProjectCharacter::DoAttackTrace(FName DamageSourceBone)
{
    if (bIsDead || !GetWorld())
    {
        return;
    }

    if (!GetMesh()->DoesSocketExist(DamageSourceBone))
    {
        UE_LOG(
            LogAI_Project,
            Error,
            TEXT("Attack socket '%s' does not exist on player mesh."),
            *DamageSourceBone.ToString()
        );

        return;
    }

    const FVector TraceStart =
        GetMesh()->GetSocketLocation(DamageSourceBone);

    const FVector TraceEnd =
        TraceStart + GetActorForwardVector() * AttackRange;

    FCollisionObjectQueryParams ObjectParams;
    ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
    ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);

    const FCollisionShape CollisionShape =
        FCollisionShape::MakeSphere(AttackRadius);

    TArray<FHitResult> HitResults;

    const bool bHit = GetWorld()->SweepMultiByObjectType(
        HitResults,
        TraceStart,
        TraceEnd,
        FQuat::Identity,
        ObjectParams,
        CollisionShape,
        QueryParams
    );

    if (!bHit)
    {
        return;
    }

    TSet<AActor*> DamagedActors;

    for (const FHitResult& Hit : HitResults)
    {
        ACombatEnemy* Enemy = Cast<ACombatEnemy>(Hit.GetActor());

        if (!IsValid(Enemy) || DamagedActors.Contains(Enemy))
        {
            continue;
        }

        if (Enemy->CurrentHP <= 0.0f)
        {
            continue;
        }

        DamagedActors.Add(Enemy);

        FVector KnockbackDirection =
            Enemy->GetActorLocation() - GetActorLocation();

        KnockbackDirection.Z = 0.0f;
        KnockbackDirection.Normalize();

        const FVector Impulse =
            KnockbackDirection * AttackKnockback
            + FVector::UpVector * AttackLaunchImpulse;

        const float DamageToApply =
            bIsChargedAttack ? ChargedAttackDamage : AttackDamage;

        Enemy->ApplyDamage(
            DamageToApply,
            this,
            Hit.ImpactPoint,
            Impulse
        );

        UE_LOG(
            LogAI_Project,
            Warning,
            TEXT("Player dealt %.1f damage to %s. Remaining enemy HP: %.1f"),
            DamageToApply,
            *Enemy->GetName(),
            Enemy->CurrentHP
        );
    }
}

// ----------------------------------------------------
// ANIMATION NOTIFY: COMBO CHECK
// ----------------------------------------------------

void AAI_ProjectCharacter::CheckCombo()
{
    if (!bIsAttacking || bIsChargedAttack)
    {
        return;
    }

    if (GetWorld()->GetTimeSeconds() - CachedAttackInputTime
        <= ComboInputCacheTimeTolerance)
    {
        CachedAttackInputTime = -1000.0f;

        ++ComboCount;

        if (ComboCount < ComboSectionNames.Num())
        {
            if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
            {
                AnimInstance->Montage_JumpToSection(
                    ComboSectionNames[ComboCount],
                    ComboAttackMontage
                );

                UE_LOG(
                    LogAI_Project,
                    Warning,
                    TEXT("Combo advanced to section: %s"),
                    *ComboSectionNames[ComboCount].ToString()
                );
            }
        }
    }
}

// ----------------------------------------------------
// ANIMATION NOTIFY: CHARGED ATTACK CHECK
// ----------------------------------------------------

void AAI_ProjectCharacter::CheckChargedAttack()
{
    if (!bIsAttacking || !bIsChargedAttack)
    {
        return;
    }

    bHasLoopedChargedAttack = true;
    bHasReleasedChargedAttack = !bIsChargingAttack;

    LoopOrResolveChargedAttack();
}

// ----------------------------------------------------
// CHARGED ATTACK LOOP / RELEASE
// ----------------------------------------------------

void AAI_ProjectCharacter::LoopOrResolveChargedAttack()
{
    if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
    {
        const FName TargetSection =
            bHasReleasedChargedAttack
            ? ChargeAttackSection
            : ChargeLoopSection;

        AnimInstance->Montage_JumpToSection(
            TargetSection,
            ChargedAttackMontage
        );

        UE_LOG(
            LogAI_Project,
            Warning,
            TEXT("Charged attack moved to section: %s"),
            *TargetSection.ToString()
        );
    }
}

// ----------------------------------------------------
// PLAYER RECEIVES DAMAGE
// ----------------------------------------------------

void AAI_ProjectCharacter::ApplyDamage(
    float Damage,
    AActor* DamageCauser,
    const FVector& DamageLocation,
    const FVector& DamageImpulse)
{
    if (bIsDead || CurrentHealth <= 0.0f || Damage <= 0.0f)
    {
        return;
    }

    const float ActualDamage = FMath::Min(Damage, CurrentHealth);

    CurrentHealth = FMath::Clamp(
        CurrentHealth - ActualDamage,
        0.0f,
        MaxHealth
    );

    // Record damage for evaluation
    if (UCombatEvaluationSubsystem* Evaluation =
        GetWorld()->GetSubsystem<UCombatEvaluationSubsystem>())
    {
        Evaluation->RecordPlayerDamageReceived(ActualDamage);

        if (Cast<ACombatEnemy>(DamageCauser))
        {
            Evaluation->RecordEnemyHit(ActualDamage);
        }
    }

    UpdateHealthBar();

    UE_LOG(
        LogAI_Project,
        Warning,
        TEXT("Player took %.1f damage. Health: %.1f / %.1f"),
        ActualDamage,
        CurrentHealth,
        MaxHealth
    );

    if (!DamageImpulse.IsNearlyZero())
    {
        FVector HorizontalImpulse = DamageImpulse;
        HorizontalImpulse.Z = 0.0f;

        if (!HorizontalImpulse.IsNearlyZero())
        {
            LaunchCharacter(HorizontalImpulse, true, false);
        }
    }

    if (CurrentHealth <= 0.0f)
    {
        if (UCombatEvaluationSubsystem* Evaluation =
            GetWorld()->GetSubsystem<UCombatEvaluationSubsystem>())
        {
            Evaluation->EndTrial(
                ECombatTrialOutcome::PlayerDefeated
            );
        }

        HandleDeath();
    }
}

// ----------------------------------------------------
// PLAYER DEATH
// ----------------------------------------------------

void AAI_ProjectCharacter::HandleDeath()
{
    if (bIsDead || CurrentHealth > 0.0f)
    {
        return;
    }

    bIsDead = true;

    UpdateHealthBar();

    if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
    {
        AnimInstance->StopAllMontages(0.2f);
    }

    UE_LOG(
        LogAI_Project,
        Warning,
        TEXT("Player has died.")
    );

    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();

    if (APlayerController* PlayerController =
        Cast<APlayerController>(GetController()))
    {
        PlayerController->SetIgnoreMoveInput(true);
        PlayerController->SetIgnoreLookInput(true);
    }
}

// ----------------------------------------------------
// PLAYER HEALING
// ----------------------------------------------------

void AAI_ProjectCharacter::ApplyHealing(
    float Healing,
    AActor* Healer)
{
    if (bIsDead || CurrentHealth <= 0.0f || Healing <= 0.0f)
    {
        return;
    }

    CurrentHealth = FMath::Clamp(
        CurrentHealth + Healing,
        0.0f,
        MaxHealth
    );

    UpdateHealthBar();

    UE_LOG(
        LogAI_Project,
        Warning,
        TEXT("Player healed. Health: %.1f / %.1f"),
        CurrentHealth,
        MaxHealth
    );
}

// ----------------------------------------------------
// DANGER NOTIFICATION
// ----------------------------------------------------

void AAI_ProjectCharacter::NotifyDanger(
    const FVector& DangerLocation,
    AActor* DangerSource)
{
    // Reserved for future incoming-attack reactions.
}
