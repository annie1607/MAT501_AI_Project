
#include "CombatEvaluationSubsystem.h"

#include "CombatEnemy.h"
#include "CombatCharacter.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

void UCombatEvaluationSubsystem::StartTrial(
    ACombatEnemy* Enemy,
    ACombatCharacter* Player)
{
    if (bTrialActive ||
        !IsValid(Enemy) ||
        !IsValid(Player) ||
        !GetWorld())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Evaluation trial could not start.")
        );

        return;
    }

    ActiveEnemy = Enemy;
    ActivePlayer = Player;

    EnemyAttackSequences = 0;
    EnemySuccessfulHits = 0;

    EnemyDamageDealt = 0.0f;
    EnemyDamageReceived = 0.0f;
    PlayerDamageReceived = 0.0f;

    TrialStartTime = GetWorld()->GetTimeSeconds();

    ++TrialID;
    bTrialActive = true;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("Evaluation Trial %d Started: %s"),
        TrialID,
        *Enemy->GetName()
    );
}

void UCombatEvaluationSubsystem::EndTrial(
    ECombatTrialOutcome Outcome)
{
    if (!bTrialActive || !GetWorld())
    {
        return;
    }

    const float Duration =
        GetWorld()->GetTimeSeconds() - TrialStartTime;

    ExportTrial(Outcome, Duration);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("Evaluation Trial %d Finished. Duration: %.2f seconds"),
        TrialID,
        Duration
    );

    bTrialActive = false;

    ActiveEnemy.Reset();
    ActivePlayer.Reset();
}

void UCombatEvaluationSubsystem::RecordEnemyAttackStarted()
{
    if (bTrialActive)
    {
        ++EnemyAttackSequences;
    }
}

void UCombatEvaluationSubsystem::RecordEnemyHit(float Damage)
{
    if (!bTrialActive)
    {
        return;
    }

    ++EnemySuccessfulHits;
    EnemyDamageDealt += Damage;
}

void UCombatEvaluationSubsystem::RecordEnemyDamageReceived(
    float Damage)
{
    if (bTrialActive)
    {
        EnemyDamageReceived += Damage;
    }
}

void UCombatEvaluationSubsystem::RecordPlayerDamageReceived(
    float Damage)
{
    if (bTrialActive)
    {
        PlayerDamageReceived += Damage;
    }
}

void UCombatEvaluationSubsystem::ExportTrial(
    ECombatTrialOutcome Outcome,
    float Duration)
{
    const FString Directory =
        FPaths::ProjectSavedDir() /
        TEXT("CombatEvaluation");

    IFileManager::Get().MakeDirectory(*Directory, true);

    const FString FilePath =
        Directory / TEXT("CombatTrials.csv");

    const bool bFileExists =
        FPaths::FileExists(FilePath);

    FString CSV;

    if (!bFileExists)
    {
        CSV += TEXT(
            "TrialID,Enemy,DurationSeconds,"
            "AttackSequences,SuccessfulHits,"
            "HitsPerSequence,EnemyDamageDealt,"
            "EnemyDamageReceived,PlayerDamageReceived,"
            "Outcome\n"
        );
    }

    const float HitsPerSequence =
        EnemyAttackSequences > 0
        ? static_cast<float>(EnemySuccessfulHits) /
        static_cast<float>(EnemyAttackSequences)
        : 0.0f;

    const FString EnemyName =
        ActiveEnemy.IsValid()
        ? ActiveEnemy->GetName()
        : TEXT("Unknown");

    FString OutcomeText;

    switch (Outcome)
    {
    case ECombatTrialOutcome::PlayerDefeated:
        OutcomeText = TEXT("PlayerDefeated");
        break;

    case ECombatTrialOutcome::EnemyDefeated:
        OutcomeText = TEXT("EnemyDefeated");
        break;

    default:
        OutcomeText = TEXT("ManuallyStopped");
        break;
    }

    const FString CSVRow = FString::Printf(
        TEXT("%d,%s,%.2f,%d,%d,%.2f,%.2f,%.2f,%.2f,%s\n"),
        TrialID,
        *EnemyName,
        Duration,
        EnemyAttackSequences,
        EnemySuccessfulHits,
        HitsPerSequence,
        EnemyDamageDealt,
        EnemyDamageReceived,
        PlayerDamageReceived,
        *OutcomeText
    );

    CSV += CSVRow;

    const EFileWrite Flags =
        bFileExists ? FILEWRITE_Append : FILEWRITE_None;

    if (!FFileHelper::SaveStringToFile(
        CSV,
        *FilePath,
        FFileHelper::EEncodingOptions::ForceUTF8,
        &IFileManager::Get(),
        Flags))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("Could not save evaluation CSV: %s"),
            *FilePath
        );
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Evaluation results saved: %s"),
            *FilePath
        );
    }
}
