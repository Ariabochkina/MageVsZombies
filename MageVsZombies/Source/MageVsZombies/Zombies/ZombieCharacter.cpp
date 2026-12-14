#include "Zombies/ZombieCharacter.h"
#include "Zombies/ZombieAIController.h"
#include "MageVsZombies.h"
#include "MageVsZombiesCharacter.h"
#include "Combat/MageHealthComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/TextRenderComponent.h"
#include "AIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AZombieCharacter::AZombieCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	AIControllerClass = AZombieAIController::StaticClass();
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Roar(TEXT("/Game/Characters/Zombie/ZombieZombie_Roar"));
	RoarAnimation = Roar.Object;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(40.f, 94.f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -93.f), FRotator(0.f, -90.f, 0.f));
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 150.f;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	HealthComponent = CreateDefaultSubobject<UMageHealthComponent>(TEXT("Health"));
	HealthText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthText"));
	HealthText->SetupAttachment(GetCapsuleComponent());
	HealthText->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	HealthText->SetHorizontalAlignment(EHTA_Center);
	HealthText->SetVerticalAlignment(EVRTA_TextCenter);
	HealthText->SetWorldSize(56.f);
	HealthText->SetTextRenderColor(FColor::Yellow);
	HealthText->SetText(FText::GetEmpty());
	HealthText->SetHiddenInGame(true);

	HandCollision = CreateDefaultSubobject<USphereComponent>(TEXT("HandCollision"));
	HandCollision->SetupAttachment(GetMesh());
	HandCollision->SetUsingAbsoluteScale(true);
	HandCollision->InitSphereRadius(20.f);
	HandCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HandCollision->SetCollisionObjectType(ECC_WorldDynamic);
	HandCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	HandCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	HandCollision->SetGenerateOverlapEvents(true);
	HandCollision->SetCanEverAffectNavigation(false);
}

void AZombieCharacter::BeginPlay()
{
	Super::BeginPlay();
	WalkingSpeed = GetCharacterMovement()->MaxWalkSpeed;
	HealthComponent->OnDeath.AddUObject(this, &AZombieCharacter::HandleDeath);
	HealthComponent->OnHealthChanged.AddDynamic(this, &AZombieCharacter::OnHealthChanged);
	RefreshHealthText();
	HandCollision->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, AttackSocket);
	HandCollision->OnComponentBeginOverlap.AddDynamic(this, &AZombieCharacter::OnHandOverlap);
	if (!GetMesh()->DoesSocketExist(AttackSocket))
	{
		UE_LOG(LogMageVsZombies, Warning, TEXT("%s: melee bone/socket '%s' is missing."), *GetName(), *AttackSocket.ToString());
	}
}

void AZombieCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HealthText || HealthText->bHiddenInGame)
	{
		return;
	}
	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector ToCamera = ViewLocation - HealthText->GetComponentLocation();
		HealthText->SetWorldRotation(FRotationMatrix::MakeFromX(ToCamera).Rotator());
	}
}

void AZombieCharacter::OnHealthChanged(float HealthFraction)
{
	RefreshHealthText();
}

void AZombieCharacter::RefreshHealthText()
{
	if (!HealthText || !HealthComponent)
	{
		return;
	}
	if (!HealthComponent->bShowHPNumbers || !HealthComponent->IsAlive())
	{
		HealthText->SetText(FText::GetEmpty());
		HealthText->SetHiddenInGame(true);
		return;
	}
	HealthText->SetText(FText::AsNumber(FMath::CeilToInt(HealthComponent->Health)));
	HealthText->SetHiddenInGame(false);
}

bool AZombieCharacter::UpdatePursuit(AMageVsZombiesCharacter* Hero)
{
	if (!HealthComponent->IsAlive() || !IsValid(Hero) || !Hero->HealthComponent->IsAlive())
	{
		TrackedHero.Reset();
		return false;
	}
	const float DistanceSq = GetSquaredDistanceTo(Hero);
	if (PursuitState == EPursuitState::Walking && !bAlertedBySpell && DistanceSq > FMath::Square(DetectionRadius))
	{
		TrackedHero.Reset();
		return false;
	}
	TrackedHero = Hero;
	// Leaving the roar bubble re-arms the next roar. Frost only strips the current sprint.
	if (DistanceSq > FMath::Square(RoarRadius))
	{
		bRoarSpent = false;
	}
	if (PursuitState != EPursuitState::Walking)
	{
		return PursuitState == EPursuitState::Running;
	}
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (DistanceSq > FMath::Square(AttackRange) && DistanceSq <= FMath::Square(RoarRadius) &&
		!bRoarSpent && !IsAttacking() && RoarAnimation && Anim)
	{
		RoarMontage = Anim->PlaySlotAnimationAsDynamicMontage(RoarAnimation, TEXT("DefaultSlot"), 0.1f, 0.15f);
		if (RoarMontage)
		{
			bRoarSpent = true;
			FOnMontageEnded OnEnded;
			OnEnded.BindUObject(this, &AZombieCharacter::RoarEnded);
			Anim->Montage_SetEndDelegate(OnEnded, RoarMontage);
			SetActorRotation(FRotator(0.f, (Hero->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.f));
			PausePursuit(EPursuitState::Roaring);
			return false;
		}
	}
	return true;
}

void AZombieCharacter::PausePursuit(EPursuitState NewState)
{
	PursuitState = NewState;
	GetCharacterMovement()->MaxWalkSpeed = 0.f;
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
}

void AZombieCharacter::StartRunning()
{
	if (HealthComponent->IsAlive())
	{
		PursuitState = EPursuitState::Running;
		GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
	}
}

void AZombieCharacter::RoarEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != RoarMontage)
	{
		return;
	}
	RoarMontage = nullptr;
	if (PursuitState != EPursuitState::Roaring || !HealthComponent->IsAlive())
	{
		return;
	}
	if (bInterrupted)
	{
		PursuitState = EPursuitState::Walking;
		GetCharacterMovement()->MaxWalkSpeed = WalkingSpeed;
		return;
	}
	StartRunning();
}

void AZombieCharacter::InterruptActions()
{
	StopAttack();
	if (RoarMontage && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Stop(0.08f, RoarMontage);
	}
}

void AZombieCharacter::ReceiveBlast(float Damage, AActor* Caster)
{
	if (!HealthComponent->IsAlive() || Damage <= 0.f)
	{
		return;
	}
	// Splash can stagger a wounded zombie but only a direct hit may kill it.
	const float NonlethalDamage = FMath::Min(Damage, HealthComponent->Health - 1.f);
	if (NonlethalDamage > 0.f)
	{
		UGameplayStatics::ApplyDamage(this, NonlethalDamage, Caster ? Caster->GetInstigatorController() : nullptr, Caster, nullptr);
	}
	bAlertedBySpell = true;
	PausePursuit(EPursuitState::Staggered);
	InterruptActions();
	GetWorldTimerManager().SetTimer(RecoveryTimer, this, &AZombieCharacter::StartRunning, BlastStaggerDuration);
}

void AZombieCharacter::Freeze(float Duration)
{
	if (!HealthComponent->IsAlive() || Duration <= 0.f)
	{
		return;
	}
	bAlertedBySpell = true;
	// Suppress an instant roar only while they are already inside the roar bubble.
	// A zombie frozen on the walk-in can still roar the first time it gets close.
	const AActor* Focus = TrackedHero.Get();
	if (PursuitState == EPursuitState::Running || (Focus && GetSquaredDistanceTo(Focus) <= FMath::Square(RoarRadius)))
	{
		bRoarSpent = true;
	}
	PausePursuit(EPursuitState::Frozen);
	InterruptActions();
	GetWorldTimerManager().SetTimer(RecoveryTimer, this, &AZombieCharacter::ResumeWalking, Duration);
}

void AZombieCharacter::ResumeWalking()
{
	if (HealthComponent->IsAlive())
	{
		PursuitState = EPursuitState::Walking;
		GetCharacterMovement()->MaxWalkSpeed = WalkingSpeed;
	}
}

bool AZombieCharacter::StartAttack(AMageVsZombiesCharacter* Target)
{
	if (!IsValid(Target) || !Target->HealthComponent->IsAlive() || !HealthComponent->IsAlive() ||
		(PursuitState != EPursuitState::Walking && PursuitState != EPursuitState::Running) ||
		IsAttacking() || !AttackAnimation || !GetMesh()->GetAnimInstance() ||
		GetSquaredDistanceTo(Target) > FMath::Square(AttackRange))
	{
		return false;
	}

	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	SetActorRotation(FRotator(0.f, ToTarget.Rotation().Yaw, 0.f));
	GetCharacterMovement()->StopMovementImmediately();
	bDealtDamage = false;
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	AttackMontage = Anim->PlaySlotAnimationAsDynamicMontage(AttackAnimation, TEXT("DefaultSlot"), 0.08f, 0.12f);
	if (!AttackMontage)
	{
		return false;
	}
	FOnMontageEnded OnEnded;
	OnEnded.BindUObject(this, &AZombieCharacter::AttackEnded);
	Anim->Montage_SetEndDelegate(OnEnded, AttackMontage);
	return true;
}

void AZombieCharacter::AttackEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage == AttackMontage)
	{
		CloseHitWindow();
		AttackMontage = nullptr;
	}
}

void AZombieCharacter::StopAttack()
{
	CloseHitWindow();
	if (AttackMontage && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Stop(0.f, AttackMontage);
	}
	AttackMontage = nullptr;
}

void AZombieCharacter::OpenHitWindow()
{
	if (IsAttacking() && !bDealtDamage && HealthComponent->IsAlive() && GetMesh()->DoesSocketExist(AttackSocket))
	{
		HandCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

void AZombieCharacter::CloseHitWindow()
{
	HandCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AZombieCharacter::OnHandOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AMageVsZombiesCharacter* Hero = Cast<AMageVsZombiesCharacter>(OtherActor);
	if (!Hero || !Hero->HealthComponent->IsAlive() || !IsAttacking() || bDealtDamage ||
		HandCollision->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
	{
		return;
	}
	bDealtDamage = true;
	UGameplayStatics::ApplyDamage(Hero, HitDamage, GetController(), this, nullptr);
}

void AZombieCharacter::HandleDeath()
{
	if (AMageVsZombiesCharacter* Mage = Cast<AMageVsZombiesCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Mage->RegisterZombieKill();
	}
	RefreshHealthText();
	TrackedHero.Reset();
	GetWorldTimerManager().ClearTimer(RecoveryTimer);
	if (RoarMontage && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Stop(0.f, RoarMontage);
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AI->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Zombie died"));
		}
		AI->StopMovement();
	}
	StopAttack();
	GetCharacterMovement()->StopMovementImmediately();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	if (DeathAnimation)
	{
		GetMesh()->PlayAnimation(DeathAnimation, false);
	}
}
