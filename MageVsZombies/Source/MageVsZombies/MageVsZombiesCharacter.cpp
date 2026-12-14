// Copyright Epic Games, Inc. All Rights Reserved.

#include "MageVsZombiesCharacter.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Combat/MageSpellEffect.h"
#include "UObject/ConstructorHelpers.h"
#include "Combat/MageHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "MageVsZombies.h"
#include "Zombies/ZombieCharacter.h"

AMageVsZombiesCharacter::AMageVsZombiesCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	HealthComponent = CreateDefaultSubobject<UMageHealthComponent>(TEXT("Health"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Fire(TEXT("/Game/Characters/Hero/HeroHero_SpellCast"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Frost(TEXT("/Game/Characters/Hero/HeroHero_SpellBurst"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Death(TEXT("/Game/Characters/Hero/HeroHero_Death"));
	FireballAnimation = Fire.Object;
	FrostAnimation = Frost.Object;
	DeathAnimation = Death.Object;
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AMageVsZombiesCharacter::BeginPlay()
{
	Super::BeginPlay();
	HealthComponent->OnDeath.AddUObject(this, &AMageVsZombiesCharacter::HandleDeath);
	ZombiesInLevel = 0;
	for (TActorIterator<AZombieCharacter> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It))
		{
			++ZombiesInLevel;
		}
	}
}

void AMageVsZombiesCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HealthComponent && HealthComponent->IsAlive() && !bMatchOver)
	{
		SurvivalSeconds += DeltaSeconds;
	}
	if (bMatchOver && !bRestartRequested)
	{
		if (const APlayerController* Player = Cast<APlayerController>(GetController()))
		{
			if (Player->IsInputKeyDown(EKeys::R))
			{
				RestartMatch();
			}
		}
	}
	// Same style as Stamina in FirstGame: persistent yellow on-screen debug text.
	if (GEngine && HealthComponent && HealthComponent->bShowHPNumbers)
	{
		const int32 TotalSeconds = FMath::FloorToInt(SurvivalSeconds);
		const int32 Minutes = TotalSeconds / 60;
		const int32 Seconds = TotalSeconds % 60;
		GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Yellow,
			FString::Printf(TEXT("HP: %.0f / %.0f"), HealthComponent->Health, HealthComponent->MaxHealth));
		GEngine->AddOnScreenDebugMessage(2, 0.f, FColor::Yellow,
			FString::Printf(TEXT("Time: %d:%02d"), Minutes, Seconds));
		GEngine->AddOnScreenDebugMessage(3, 0.f, FColor::Yellow,
			FString::Printf(TEXT("Zombies: %d/%d"), ZombiesKilled, ZombiesInLevel));
		if (bMatchOver)
		{
			const bool bWon = HealthComponent->IsAlive();
			GEngine->AddOnScreenDebugMessage(4, 0.f, FColor::Yellow,
				bWon ? TEXT("Win! R - again") : TEXT("R - again"));
		}
	}
}

void AMageVsZombiesCharacter::RegisterZombieKill()
{
	if (!bMatchOver && HealthComponent && HealthComponent->IsAlive())
	{
		++ZombiesKilled;
		if (ZombiesInLevel > 0 && ZombiesKilled >= ZombiesInLevel)
		{
			bMatchOver = true;
		}
	}
}

void AMageVsZombiesCharacter::RestartMatch()
{
	if (!bMatchOver || bRestartRequested)
	{
		return;
	}
	bRestartRequested = true;
	UGameplayStatics::OpenLevel(this, FName(*GetWorld()->GetName()));
}

void AMageVsZombiesCharacter::HandleDeath()
{
	bMatchOver = true;
	PendingSpell = nullptr;
	if (ActiveCast && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Stop(0.f, ActiveCast);
	}
	if (APlayerController* Player = Cast<APlayerController>(GetController()))
	{
		DisableInput(Player);
	}
	StopJumping();
	ConsumeMovementInputVector();
	GetCharacterMovement()->StopMovementImmediately();
	if (DeathAnimation)
	{
		GetMesh()->PlayAnimation(DeathAnimation, false);
	}
}

void AMageVsZombiesCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		if (FireballAction)
		{
			EnhancedInputComponent->BindAction(FireballAction.Get(), ETriggerEvent::Started, this, &AMageVsZombiesCharacter::CastFireball);
		}
		else
		{
			PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AMageVsZombiesCharacter::CastFireball);
		}
		if (FrostAction)
		{
			EnhancedInputComponent->BindAction(FrostAction.Get(), ETriggerEvent::Started, this, &AMageVsZombiesCharacter::CastFrost);
		}
		else
		{
			PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AMageVsZombiesCharacter::CastFrost);
		}
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AMageVsZombiesCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AMageVsZombiesCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMageVsZombiesCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AMageVsZombiesCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMageVsZombiesCharacter::Look);
	}
	else
	{
		UE_LOG(LogMageVsZombies, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AMageVsZombiesCharacter::CastFireball()
{
	BeginCast(FireballAnimation);
}

void AMageVsZombiesCharacter::CastFrost()
{
	BeginCast(FrostAnimation);
}

void AMageVsZombiesCharacter::BeginCast(UAnimSequence* Animation)
{
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (!HealthComponent->IsAlive() || ActiveCast || !GetCharacterMovement()->IsMovingOnGround() || !Animation || !Anim)
	{
		return;
	}
	ActiveCast = Anim->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), 0.1f, 0.15f);
	if (ActiveCast)
	{
		StopJumping();
		ConsumeMovementInputVector();
		GetCharacterMovement()->StopMovementImmediately();
		PendingSpell = Animation;
		FOnMontageEnded OnEnded;
		OnEnded.BindUObject(this, &AMageVsZombiesCharacter::CastEnded);
		Anim->Montage_SetEndDelegate(OnEnded, ActiveCast);
	}
}

void AMageVsZombiesCharacter::CastEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage == ActiveCast)
	{
		ActiveCast = nullptr;
		PendingSpell = nullptr;
	}
}

void AMageVsZombiesCharacter::ReleaseSpell(UAnimSequenceBase* SourceAnimation)
{
	if (!HealthComponent->IsAlive() || !PendingSpell || PendingSpell != SourceAnimation)
	{
		return;
	}
	const bool bFire = PendingSpell == FireballAnimation;
	PendingSpell = nullptr;
	FVector Origin = GetActorLocation();
	if (bFire && GetMesh()->DoesSocketExist(TEXT("RightHand")))
	{
		const FVector Hand = GetMesh()->GetSocketLocation(TEXT("RightHand"));
		FHitResult Obstruction;
		const FCollisionQueryParams PathQuery(SCENE_QUERY_STAT(SpellMuzzle), false, this);
		const bool bBlocked = GetWorld()->SweepSingleByChannel(Obstruction, Origin, Hand, FQuat::Identity,
			ECC_Visibility, FCollisionShape::MakeSphere(14.f), PathQuery);
		Origin = bBlocked ? Obstruction.Location : Hand;
	}
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	AMageSpellEffect* Spell = GetWorld()->SpawnActor<AMageSpellEffect>(Origin, FRotator::ZeroRotator, Params);
	if (!Spell)
	{
		return;
	}
	if (!bFire)
	{
		Spell->ReleaseFrost(FrostRadius, FreezeDuration);
		return;
	}
	const FVector CameraStart = FollowCamera->GetComponentLocation();
	const FVector CameraEnd = CameraStart + FollowCamera->GetForwardVector() * 6000.f;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellAim), false, this);
	FHitResult Hit;
	// Match the projectile's blocking channels, including pawn capsules even when they ignore Visibility.
	FCollisionResponseParams AimResponses(ECR_Ignore);
	AimResponses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Block);
	AimResponses.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
	AimResponses.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, CameraStart, CameraEnd, ECC_WorldDynamic, Query, AimResponses);
	Spell->Launch(((bHit ? Hit.ImpactPoint : CameraEnd) - Origin).GetSafeNormal(), BlastRadius, MaxSplashDamage);
}

void AMageVsZombiesCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AMageVsZombiesCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AMageVsZombiesCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr && HealthComponent->IsAlive() && !ActiveCast)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AMageVsZombiesCharacter::FaceRotation(FRotator NewControlRotation, float DeltaTime)
{
	if (bUseControllerRotationYaw && IsPlayerControlled())
	{
		const bool bMoving = !GetPendingMovementInputVector().IsNearlyZero() ||
			!GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero();
		if (!HealthComponent->IsAlive() || (!ActiveCast && !bMoving))
		{
			return;
		}
		NewControlRotation.Yaw = FMath::FixedTurn(GetActorRotation().Yaw, NewControlRotation.Yaw,
			GetCharacterMovement()->RotationRate.Yaw * DeltaTime);
	}
	Super::FaceRotation(NewControlRotation, DeltaTime);
}

void AMageVsZombiesCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AMageVsZombiesCharacter::DoJumpStart()
{
	if (HealthComponent->IsAlive() && !ActiveCast)
	{
		Jump();
	}
}

void AMageVsZombiesCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}
