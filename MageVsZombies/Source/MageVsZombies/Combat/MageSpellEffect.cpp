#include "Combat/MageSpellEffect.h"
#include "Combat/MageHealthComponent.h"
#include "Zombies/ZombieCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

namespace MageSpellEffectPrivate
{
	constexpr float SpellPulseSeconds = 0.32f;
	/** Eyes for wall checks: above the floor so ground impacts still reach standing zombies. */
	constexpr float VisibilityLift = 100.f;
	/** Treat impact near a capsule as a direct kill even if the sphere hit the floor first. */
	constexpr float DirectHitRadius = 70.f;
	/** Abs(normal.Z) above this means floor/ceiling, not cover. */
	constexpr float WallNormalMaxZ = 0.7f;
	const FLinearColor FireColor(1.f, 0.12f, 0.012f);
	const FLinearColor FrostColor(0.055f, 0.6f, 1.f);
}

AMageSpellEffect::AMageSpellEffect()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("SpellCollision"));
	SetRootComponent(Collision);
	Collision->InitSphereRadius(22.f);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Collision->SetCanEverAffectNavigation(false);

	Orb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpellVisual"));
	Orb->SetupAttachment(Collision);
	Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Orb->SetCanEverAffectNavigation(false);
	Orb->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Orb->SetStaticMesh(Sphere.Object);
	Orb->SetRelativeScale3D(FVector(0.28f));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/Spells/M_SpellGlow.M_SpellGlow"));
	Glow = Material.Object;

	FireFlight = CreateDefaultSubobject<UNiagaraComponent>(TEXT("FireFlight"));
	FireFlight->SetupAttachment(Collision);
	FireFlight->SetAutoActivate(false);
	FireFlight->SetRelativeScale3D(FVector(0.45f));
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> Flight(TEXT("/Game/M5VFXVOL2/Niagara/Fire/NFire_01.NFire_01"));
	if (Flight.Succeeded())
	{
		FireFlight->SetAsset(Flight.Object);
	}
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> Burst(TEXT("/Game/M5VFXVOL2/Niagara/Explosion/NFire_Exp_01.NFire_Exp_01"));
	if (Burst.Succeeded())
	{
		FireBurst = Burst.Object;
	}

	Projectile = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Projectile"));
	Projectile->bAutoActivate = false;
	Projectile->bSweepCollision = true;
	Projectile->ProjectileGravityScale = 0.f;
	Projectile->SetUpdatedComponent(Collision);
}

void AMageSpellEffect::ColorOrb(const FLinearColor& Color)
{
	if (UMaterialInstanceDynamic* Material = Orb->CreateDynamicMaterialInstance(0, Glow))
	{
		Material->SetVectorParameterValue(TEXT("Tint"), Color);
	}
}

void AMageSpellEffect::Launch(const FVector& Direction, float Radius, float Damage)
{
	EffectRadius = Radius;
	SplashDamage = Damage;
	if (FireFlight && FireFlight->GetAsset())
	{
		Orb->SetVisibility(false);
		FireFlight->Activate(true);
	}
	else
	{
		ColorOrb(MageSpellEffectPrivate::FireColor);
	}
	Collision->IgnoreActorWhenMoving(GetOwner(), true);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Projectile->OnProjectileStop.AddDynamic(this, &AMageSpellEffect::Impact);
	Projectile->Velocity = Direction.GetSafeNormal() * 1800.f;
	Projectile->Activate();
	SetLifeSpan(3.f);
}

AZombieCharacter* AMageSpellEffect::FindDirectVictim(const FVector& ImpactPoint, AActor* HitActor) const
{
	if (AZombieCharacter* HitZombie = Cast<AZombieCharacter>(HitActor))
	{
		return HitZombie;
	}

	FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellDirect), false, GetOwner());
	Query.AddIgnoredActor(this);
	TArray<FOverlapResult> Hits;
	GetWorld()->OverlapMultiByObjectType(Hits, ImpactPoint, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(MageSpellEffectPrivate::DirectHitRadius), Query);

	AZombieCharacter* Closest = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (const FOverlapResult& Hit : Hits)
	{
		AZombieCharacter* Zombie = Cast<AZombieCharacter>(Hit.GetActor());
		if (!Zombie || !Zombie->HealthComponent->IsAlive())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared2D(ImpactPoint, Zombie->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Closest = Zombie;
		}
	}
	return Closest;
}

void AMageSpellEffect::Impact(const FHitResult& Hit)
{
	if (bResolved)
	{
		return;
	}
	bResolved = true;

	const FVector Origin = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : GetActorLocation();
	AZombieCharacter* Victim = FindDirectVictim(Origin, Hit.GetActor());
	if (Victim && Victim->HealthComponent->IsAlive())
	{
		// Assignment: a direct fireball hit kills instantly.
		UGameplayStatics::ApplyDamage(Victim, Victim->HealthComponent->Health, GetInstigatorController(), GetOwner(), nullptr);
	}
	AffectNearby(Origin, 0.f, Victim);
	if (FireFlight)
	{
		FireFlight->Deactivate();
	}
	if (FireBurst)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FireBurst, Origin);
		Orb->SetVisibility(false);
	}
	BeginPulse(MageSpellEffectPrivate::FireColor);
}

void AMageSpellEffect::ReleaseFrost(float Radius, float Duration)
{
	EffectRadius = Radius;
	SplashDamage = 0.f;
	AffectNearby(GetActorLocation(), Duration, nullptr);
	BeginPulse(MageSpellEffectPrivate::FrostColor);
}

bool AMageSpellEffect::IsBlockedByWall(const FVector& From, const FVector& To, const FCollisionQueryParams& Query) const
{
	using namespace MageSpellEffectPrivate;
	const FVector Start = From + FVector(0.f, 0.f, VisibilityLift);
	const FVector End = To;

	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Query))
	{
		return false;
	}
	// Floor/ceiling normals point mostly up/down — they are not cover for splash/frost.
	return FMath::Abs(Hit.ImpactNormal.Z) < WallNormalMaxZ;
}

void AMageSpellEffect::AffectNearby(const FVector& Origin, float FreezeDuration, AActor* DirectHit)
{
	FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellArea), false, GetOwner());
	Query.AddIgnoredActor(this);
	Query.AddIgnoredActor(DirectHit);
	TArray<FOverlapResult> Hits;
	GetWorld()->OverlapMultiByObjectType(Hits, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(EffectRadius), Query);
	TSet<AZombieCharacter*> Affected;
	for (const FOverlapResult& Hit : Hits)
	{
		AZombieCharacter* Zombie = Cast<AZombieCharacter>(Hit.GetActor());
		if (!Zombie || !Zombie->HealthComponent->IsAlive() || Affected.Contains(Zombie))
		{
			continue;
		}
		Affected.Add(Zombie);
		FCollisionQueryParams Visibility = Query;
		Visibility.AddIgnoredActor(Zombie);
		if (IsBlockedByWall(Origin, Zombie->GetActorLocation(), Visibility))
		{
			continue;
		}
		if (FreezeDuration > 0.f)
		{
			Zombie->Freeze(FreezeDuration);
		}
		else
		{
			// Horizontal falloff: floor impact height must not erase splash on standing zombies.
			const float Distance = FVector::Dist2D(Origin, Zombie->GetActorLocation());
			const float Strength = 1.f - FMath::Clamp(Distance / EffectRadius, 0.f, 1.f);
			if (Strength > 0.f)
			{
				Zombie->ReceiveBlast(SplashDamage * Strength, GetOwner());
			}
		}
	}
}

void AMageSpellEffect::BeginPulse(const FLinearColor& Color)
{
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ColorOrb(Color);
	SetActorTickEnabled(true);
	SetLifeSpan(MageSpellEffectPrivate::SpellPulseSeconds);
}

void AMageSpellEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PulseAge += DeltaSeconds;
	const float Alpha = FMath::Clamp(PulseAge / MageSpellEffectPrivate::SpellPulseSeconds, 0.f, 1.f);
	Orb->SetRelativeScale3D(FVector(FMath::Lerp(0.28f, EffectRadius / 50.f, FMath::Sqrt(Alpha))));
	if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Orb->GetMaterial(0)))
	{
		Material->SetScalarParameterValue(TEXT("Intensity"), 4.f * (1.f - Alpha));
	}
}
