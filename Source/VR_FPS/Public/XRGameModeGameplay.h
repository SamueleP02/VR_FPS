#pragma once

#include "CoreMinimal.h"
#include "XRGameModeNative.h"
#include "XRGameModeGameplay.generated.h"

class ACharacter;
class ATargetPoint;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundStartedSignature, int32, CurrentRound);

UCLASS()
class VR_FPS_API AXRGameModeGameplay : public AXRGameModeNative
{
	GENERATED_BODY()
public:
	AXRGameModeGameplay();

	// Avvisa i Blueprint all'inizio di ogni round, compreso il primo, e comunica il round attuale.
	UPROPERTY(BlueprintAssignable, Category = "Rounds")
	FOnRoundStartedSignature OnRoundStarted;

	// Round: numero corrente; ToSpawn: totale del round; PendingToSpawn: quanti devono ancora entrare.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds") int32 Round = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds") int32 ToSpawn = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds") int32 Alive = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds") int32 PendingToSpawn = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds") TArray<TObjectPtr<ACharacter>> ZombieSpawned;	// Tutti gli attori creati, anche quelli morti e in pool.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rounds") TSubclassOf<ACharacter> ZombieClass;				// Classe di default per il BP_Zombie, usata solo se il pool è vuoto.
	// Se vuoto, BeginPlay raccoglie i TargetPoint presenti nella mappa.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rounds") TArray<TObjectPtr<ATargetPoint>> SpawnPoints;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rounds", meta = (ClampMin = "1")) int32 FirstRoundCount = 6;			// Numero di zombie del primo round, almeno 1.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rounds", meta = (ClampMin = "1")) int32 ZombiesAddedPerRound = 3;	// Incremento di zombie per round successivo, almeno 1.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rounds", meta = (ClampMin = "1")) int32 MaxAlive = 24;				// Numero massimo di zombie vivi contemporaneamente, almeno 1 e massimo 12.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rounds", meta = (ClampMin = "0.01")) float SpawnInterval = 1.0f;		// Intervallo tra spawn di zombie, almeno 0,01 secondi.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rounds", meta = (ClampMin = "0.0")) float InterRoundDelay = 10.0f;	// Ritardo tra la fine di un round e l'inizio del successivo, almeno 0 secondi.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rounds", meta = (ClampMin = "0.0")) float RecycleDelay = 3.0f;		// Ritardo tra la morte di uno zombie e il suo ritorno al pool, almeno 0 secondi.
	UFUNCTION(BlueprintCallable, Category = "Rounds") void StartNewRound();															// Avvia un nuovo round se il precedente è finito e non ci sono zombie in giro.
	UFUNCTION(BlueprintCallable, Category = "Rounds") void SpawnZombie();															// Avvia lo spawn di uno zombie se il round è in corso e non si è raggiunto il limite di zombie vivi.

	UFUNCTION(BlueprintCallable, Category = "Rounds") int32 GetRound() const { return Round; }

protected:
	virtual void BeginPlay() override;

private:
	// Legge lo stato già esposto da BP_Zombie e conta ogni morte una sola volta.
	void CheckZombieDeaths();
	void ReturnZombieToPool(ACharacter* Zombie);
	void CheckRoundEnd();
	bool TryActivateZombie(ACharacter* Zombie, const FTransform& SpawnTransform);
	bool IsZombieAlive(ACharacter* Zombie) const;
	void CollectSpawnPoints();
	// Gli attori restano in ZombieSpawned; solo quelli pronti al riuso entrano qui.
	TArray<TWeakObjectPtr<ACharacter>> AvailableZombies;
	TSet<TWeakObjectPtr<ACharacter>> CountedDeadZombies;
	// Timer per spawn, controllo morti e round successivo.
	FTimerHandle SpawnTimer;
	FTimerHandle DeathCheckTimer;
	FTimerHandle NextRoundTimer;
};
