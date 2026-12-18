#include "XRGameModeGameplay.h"

#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AXRGameModeGameplay::AXRGameModeGameplay()
{
	static ConstructorHelpers::FClassFinder<APawn> PawnBP(TEXT("/Game/XRFramework/Blueprints/BP_XRPawn"));						// Cerca la classe Blueprint del Pawn VR.
	if (PawnBP.Succeeded()) DefaultPawnClass = PawnBP.Class;																	// La usa come Pawn predefinito se esiste.
	static ConstructorHelpers::FClassFinder<AGameStateBase> GameStateBP(TEXT("/Game/XRFramework/Blueprints/BP_XRGameState"));	// Cerca la classe Blueprint del GameState.
	if (GameStateBP.Succeeded()) GameStateClass = GameStateBP.Class;															// La usa come GameState della partita se esiste.
	static ConstructorHelpers::FClassFinder<ACharacter> ZombieBP(TEXT("/Game/BPs/Enemy/BP_Zombie"));							// Cerca la classe Blueprint dello zombie.
	if (ZombieBP.Succeeded()) ZombieClass = ZombieBP.Class;																		// La assegna alla classe da generare nei round.
}

void AXRGameModeGameplay::BeginPlay()
{
	
	Super::BeginPlay();
	CollectSpawnPoints();
	GetWorldTimerManager().SetTimer(DeathCheckTimer, this, &AXRGameModeGameplay::CheckZombieDeaths, 0.25f, true);
	GetWorldTimerManager().SetTimer(
		NextRoundTimer, this,
		&AXRGameModeGameplay::StartNewRound,
		1.0f, false
	);
}

void AXRGameModeGameplay::CollectSpawnPoints()																					// Se SpawnPoints è vuoto, raccoglie tutti i TargetPoint presenti nella mappa.
{
	if (!SpawnPoints.IsEmpty()) 
		return;

	for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It) SpawnPoints.Add(*It);
}

void AXRGameModeGameplay::StartNewRound()
{
	if (!HasAuthority() || PendingToSpawn > 0 || Alive > 0)																		// Non avvia un nuovo round (sul server) se il precedente non è finito o se ci sono zombie in giro.
		return;

	GetWorldTimerManager().ClearTimer(NextRoundTimer);																			// Evita timer doppi se il round precedente è finito e il timer è ancora attivo.
	++Round;
	ToSpawn = FMath::Max(1, FirstRoundCount + (Round - 1) * ZombiesAddedPerRound);												// Calcola il numero di zombie da generare in questo round, almeno 1.
	PendingToSpawn = ToSpawn;
	OnRoundStarted.Broadcast(Round); // Comunica il round attuale dopo aver inizializzato i contatori.

	UE_LOG(LogTemp, Log, TEXT("Starting zombie round %d with %d zombies"), Round, ToSpawn);

	GetWorldTimerManager().SetTimer(SpawnTimer, this, &AXRGameModeGameplay::SpawnZombie,										// Avvia il timer per spawnare zombie a intervalli regolari.
		FMath::Max(0.01f, SpawnInterval), true, 0.01f);																			// FMath::Max evita un intervallo di 0 secondi che bloccherebbe il gioco; il primo spawn avviene dopo 0,01 secondi, l'intervallo successivo è SpawnInterval, true per ripetere il timer e l'ultimo parametro è il tempo iniziale prima del primo tick.
}

void AXRGameModeGameplay::SpawnZombie()
{
	if (!HasAuthority() || PendingToSpawn <= 0 || Alive >= MaxAlive)															// Non genera zombie se il round è finito, se non ci sono più zombie da generare o se si è raggiunto il limite di zombie vivi.
		return;

	if (!ZombieClass || SpawnPoints.IsEmpty())																					// Non genera zombie se non è stata configurata la classe da generare o se non ci sono punti di spawn disponibili.
	{
		UE_LOG(LogTemp, Warning, TEXT("Round %d: missing ZombieClass or SpawnPoints"), Round);
		return;
	}

	const int32 FirstPoint = FMath::RandRange(0, SpawnPoints.Num() - 1);														// Sceglie un punto di spawn casuale come primo tentativo, poi cicla sugli altri.
	for (int32 Offset = 0; Offset < SpawnPoints.Num(); ++Offset)
	{
		ATargetPoint* Point = SpawnPoints[(FirstPoint + Offset) % SpawnPoints.Num()];

		if (!IsValid(Point)) 
			continue;

		ACharacter* Zombie = nullptr;

		while (!AvailableZombies.IsEmpty())
		{
			Zombie = AvailableZombies.Pop().Get();

			if (IsValid(Zombie)) 
				break;

			Zombie = nullptr;																									// Se l'attore non è più valido, scarta e prova il successivo.

		}
		if (Zombie)
		{
			if (!TryActivateZombie(Zombie, Point->GetActorTransform()))
			{
				AvailableZombies.Add(Zombie);
				continue;
			}
		}
		else
		{
																																// Se il pool è vuoto, crea un nuovo BP_Zombie usando la classe configurata.
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
			Zombie = GetWorld()->SpawnActor<ACharacter>(ZombieClass, Point->GetActorTransform(), Params);

			if (!IsValid(Zombie))
				continue;

			ZombieSpawned.Add(Zombie);
		}

		const bool bShouldRun = Round > 3 && (Round % 2 == 0);																	// Dopo il round 3, gli zombie corrono nei round pari e camminano in quelli dispari.
		if (UCharacterMovementComponent* Movement = Zombie->GetCharacterMovement())
		{
			if (bShouldRun)		
				Movement->MaxWalkSpeed = 350.f;																					// Velocità di corsa dello zombie, configurabile in BP_Zombie.
			else if (Round > 3)
				Movement->MaxWalkSpeed = 175.f;																					// Velocità di camminata dello zombie, configurabile in BP_Zombie.
			else
				Movement->MaxWalkSpeed = 120.f;
		}
																																// I contatori cambiano esclusivamente quando l'attore è entrato davvero nel round.
		CountedDeadZombies.Remove(Zombie);
		++Alive;
		--PendingToSpawn;

		UE_LOG(LogTemp, Log, TEXT("Zombie activated: %s (%d alive, %d pending)"), *GetNameSafe(Zombie), Alive, PendingToSpawn);

		if (PendingToSpawn == 0) GetWorldTimerManager().ClearTimer(SpawnTimer);
			return;
	}
}

bool AXRGameModeGameplay::TryActivateZombie(ACharacter* Zombie, const FTransform& SpawnTransform)
{	
																																// Il Blueprint disabilita la collisione alla morte: controlliamo lo spazio prima del teletrasporto.
	const UCapsuleComponent* Capsule = Zombie->GetCapsuleComponent();
	if (Capsule && GetWorld()->OverlapBlockingTestByChannel(
		SpawnTransform.GetLocation(), SpawnTransform.GetRotation(), ECC_Pawn,
		FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight())))
			return false;

	if (!Zombie->TeleportTo(SpawnTransform.GetLocation(), SpawnTransform.Rotator(), false, false)) 
		return false;

	if (UFunction* Reset = Zombie->FindFunction(TEXT("ResetStatus")))															// Cerca la funzione ResetStatus definita in BP_Zombie.
	{
																																// ResetStatus ripristina vita, visibilità, collisione e movimento definiti in BP_Zombie.
		Zombie->ProcessEvent(Reset, nullptr);
		return true;
	}

	UE_LOG(LogTemp, Error, TEXT("%s has no ResetStatus function"), *GetNameSafe(Zombie));
		return false;
}

bool AXRGameModeGameplay::IsZombieAlive(ACharacter* Zombie) const
{
	
	if (!IsValid(Zombie)) 
		return false;

	UFunction* Status = Zombie->FindFunction(TEXT("GetStatus"));
	if (!Status) 
		return false;

	struct FGetStatusParams
	{
		bool bIsAlive = false;
	};

	FGetStatusParams Params;
	Zombie->ProcessEvent(Status, &Params);
	return Params.bIsAlive;
}

void AXRGameModeGameplay::CheckZombieDeaths()
{
	if (!HasAuthority()) 
		return;

	for (ACharacter* Zombie : ZombieSpawned)
	{
		if (!IsValid(Zombie) || CountedDeadZombies.Contains(Zombie))																// Lo zombie non è valido o è già stato contato come morto, quindi salta al prossimo.
			continue;

		if (IsZombieAlive(Zombie))																									// Lo zombie è ancora vivo, non fare nulla.
			continue;

		CountedDeadZombies.Add(Zombie);																								// Lo zombie è morto e non è stato ancora contato, quindi aggiorna i contatori e avvia il timer per il ritorno al pool.

		Alive = FMath::Max(0, Alive - 1);																							// Decrementa il numero di zombie vivi, evitando valori negativi.

		UE_LOG(LogTemp, Log, TEXT("Zombie death counted: %s (%d alive, %d pending)"), *GetNameSafe(Zombie), Alive, PendingToSpawn);	

		FTimerHandle RecycleTimer;
		FTimerDelegate RecycleDelegate = FTimerDelegate::CreateUObject(this, &AXRGameModeGameplay::ReturnZombieToPool, Zombie);		// Crea un delegate (dispatcher) per chiamare ReturnZombieToPool con lo zombie specifico.

		GetWorldTimerManager().SetTimer(RecycleTimer, RecycleDelegate, FMath::Max(0.01f, RecycleDelay), false);						// Avvia il timer per il ritorno dello zombie al pool, evitando un ritardo di 0 secondi che bloccherebbe il gioco.
	}
	CheckRoundEnd();
}

void AXRGameModeGameplay::ReturnZombieToPool(ACharacter* Zombie)																	// Lo zombie è già stato contato come morto, quindi può essere riutilizzato.
{
	if (!IsValid(Zombie) || !CountedDeadZombies.Contains(Zombie)) 
		return;
																																	// Aspetta che il montage di morte finisca e che BP_Zombie nasconda l'attore.
	if (Zombie->IsHidden())
	{
		AvailableZombies.AddUnique(Zombie);
		return;
	}
	
	FTimerHandle RetryTimer;																										// Se lo zombie non è ancora nascosto, riprova tra 0,5 secondi.
	GetWorldTimerManager().SetTimer(RetryTimer,
		FTimerDelegate::CreateUObject(this, &AXRGameModeGameplay::ReturnZombieToPool, Zombie), 0.5f, false);						// Avvia il timer per riprovare a riportare lo zombie al pool, con un ritardo di 0,5 secondi.
}

void AXRGameModeGameplay::CheckRoundEnd()
{
	// Il timer evita avvii doppi anche se il controllo gira ogni 0,25 secondi.
	if (Round == 0 || PendingToSpawn > 0 || Alive > 0 || GetWorldTimerManager().IsTimerActive(NextRoundTimer)) 
		return;

	GetWorldTimerManager().SetTimer(NextRoundTimer, this, &AXRGameModeGameplay::StartNewRound,
		FMath::Max(0.01f, InterRoundDelay), false);																					// Avvia il timer per il prossimo round, evitando un ritardo di 0 secondi che bloccherebbe il gioco.
}
