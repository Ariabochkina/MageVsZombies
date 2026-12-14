#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/MageHealthComponent.h"
#include "Combat/MageSpellEffect.h"
#include "MageVsZombiesCharacter.h"
#include "Zombies/ZombieCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Camera/CameraComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageHealthNumbersTest, "MageVsZombies.Combat.HealthNumbers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMageHealthNumbersTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper Fixture;
	if (!Fixture.CreateTestWorld(EWorldType::Game))
	{
		Fixture.ForwardErrorMessages(this);
		return false;
	}
	UWorld* World = Fixture.GetTestWorld();
	UClass* HeroClass = LoadClass<AMageVsZombiesCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	UClass* ZombieClass = LoadClass<AZombieCharacter>(nullptr,
		TEXT("/Game/Characters/Zombie/BP_Zombie.BP_Zombie_C"));
	if (!HeroClass || !ZombieClass)
	{
		AddError(TEXT("Missing playable character blueprints"));
		return false;
	}
	auto* Hero = World->SpawnActor<AMageVsZombiesCharacter>(HeroClass);
	auto* Zombie = World->SpawnActor<AZombieCharacter>(ZombieClass, FVector(500, 0, 0), FRotator::ZeroRotator);
	auto* Hidden = World->SpawnActor<AZombieCharacter>(ZombieClass, FVector(1000, 0, 0), FRotator::ZeroRotator);
	if (!Hero || !Zombie || !Hidden)
	{
		AddError(TEXT("Could not spawn characters for the health display test"));
		return false;
	}
	Hero->HealthComponent->bShowHPNumbers = true;
	Zombie->HealthComponent->bShowHPNumbers = true;
	Hidden->HealthComponent->bShowHPNumbers = false;
	Hero->HealthComponent->MaxHealth = 100.f;
	Zombie->HealthComponent->MaxHealth = 80.f;
	if (!Fixture.BeginPlayInTestWorld())
	{
		Fixture.ForwardErrorMessages(this);
		return false;
	}
	TestTrue(TEXT("Hidden zombie has no HP number"), Hidden->HealthText->bHiddenInGame);
	TestFalse(TEXT("Visible zombie shows HP number"), Zombie->HealthText->bHiddenInGame);
	TestEqual(TEXT("Zombie starts at max HP text"), Zombie->HealthText->Text.ToString(), FString(TEXT("80")));
	UGameplayStatics::ApplyDamage(Hero, 25.f, nullptr, Zombie, nullptr);
	TestEqual(TEXT("Zombie keeps its own HP"), Zombie->HealthText->Text.ToString(), FString(TEXT("80")));
	UGameplayStatics::ApplyDamage(Zombie, 80.f, nullptr, Hero, nullptr);
	TestTrue(TEXT("Dead zombie hides HP number"), Zombie->HealthText->bHiddenInGame);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombieCombatTest, "MageVsZombies.Combat.FirstEncounter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FZombieCombatTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper Fixture;
	if (!Fixture.CreateTestWorld(EWorldType::Game))
	{
		Fixture.ForwardErrorMessages(this);
		return false;
	}

	UClass* HeroClass = LoadClass<AMageVsZombiesCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	USkeletalMesh* ZombieMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Zombie/Zombie.Zombie"));
	if (!TestNotNull(TEXT("Playable hero blueprint"), HeroClass) || !TestNotNull(TEXT("Imported zombie mesh"), ZombieMesh))
	{
		return false;
	}
	UWorld* World = Fixture.GetTestWorld();
	AMageVsZombiesCharacter* Hero = World->SpawnActor<AMageVsZombiesCharacter>(HeroClass);
	AZombieCharacter* Zombie = World->SpawnActor<AZombieCharacter>(FVector(400.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Hero spawned"), Hero) || !TestNotNull(TEXT("Zombie spawned"), Zombie))
	{
		return false;
	}
	Zombie->GetMesh()->SetSkeletalMeshAsset(ZombieMesh);
	if (!Fixture.BeginPlayInTestWorld())
	{
		Fixture.ForwardErrorMessages(this);
		return false;
	}

	USphereComponent* Hand = Zombie->FindComponentByClass<USphereComponent>();
	if (!TestNotNull(TEXT("Hand collision exists"), Hand))
	{
		return false;
	}
	TestTrue(TEXT("Hitbox attached to a valid bone"), Zombie->GetMesh()->DoesSocketExist(Hand->GetAttachSocketName()));
	Zombie->OpenHitWindow();
	TestTrue(TEXT("Idle zombie cannot enable melee damage"), Hand->GetCollisionEnabled() == ECollisionEnabled::NoCollision);

	int32 HeroDeaths = 0;
	Hero->HealthComponent->OnDeath.AddLambda([&HeroDeaths]() { ++HeroDeaths; });
	const float FullHealth = Hero->HealthComponent->MaxHealth;
	TestEqual(TEXT("HUD starts full"), Hero->HealthComponent->GetHealthFraction(), 1.f);
	UGameplayStatics::ApplyDamage(Hero, FullHealth / 4.f, nullptr, Zombie, nullptr);
	TestEqual(TEXT("One hit removes one quarter of health"), Hero->HealthComponent->Health, FullHealth * 0.75f);
	TestEqual(TEXT("HUD shows remaining health"), Hero->HealthComponent->GetHealthFraction(), 0.75f);
	TestEqual(TEXT("Nonlethal hit keeps hero alive"), HeroDeaths, 0);
	Hero->GetCharacterMovement()->Velocity = FVector(100.f, 0.f, 0.f);
	UGameplayStatics::ApplyDamage(Hero, FullHealth, nullptr, Zombie, nullptr);
	UGameplayStatics::ApplyDamage(Hero, FullHealth, nullptr, Zombie, nullptr);
	TestEqual(TEXT("Health stops at zero"), Hero->HealthComponent->Health, 0.f);
	TestEqual(TEXT("HUD shows empty on death"), Hero->HealthComponent->GetHealthFraction(), 0.f);
	TestEqual(TEXT("Death occurs once"), HeroDeaths, 1);
	TestTrue(TEXT("Lethal hit stops horizontal movement"), Hero->GetVelocity().IsNearlyZero());

	UGameplayStatics::ApplyDamage(Zombie, Zombie->HealthComponent->MaxHealth, nullptr, Hero, nullptr);
	TestFalse(TEXT("Zombie dies from lethal damage"), Zombie->HealthComponent->IsAlive());
	TestFalse(TEXT("Dead zombie cannot attack"), Zombie->StartAttack(Hero));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageSpellTest, "MageVsZombies.Combat.SpellsAndPursuit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMageSpellTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper Fixture;
	if (!Fixture.CreateTestWorld(EWorldType::Game))
	{
		return false;
	}
	UWorld* World = Fixture.GetTestWorld();
	UClass* HeroClass = LoadClass<AMageVsZombiesCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	UClass* ZombieClass = LoadClass<AZombieCharacter>(nullptr, TEXT("/Game/Characters/Zombie/BP_Zombie.BP_Zombie_C"));
	if (!TestNotNull(TEXT("Saved hero"), HeroClass) || !TestNotNull(TEXT("Saved enemy"), ZombieClass))
	{
		return false;
	}
	auto SpawnZombie = [&](const FVector& Location)
	{
		return World->SpawnActor<AZombieCharacter>(ZombieClass, Location, FRotator::ZeroRotator);
	};
	AMageVsZombiesCharacter* Hero = World->SpawnActor<AMageVsZombiesCharacter>(HeroClass, FVector(-3000,0,100), FRotator::ZeroRotator);
	AZombieCharacter* Direct = SpawnZombie(FVector(300,0,100));
	AZombieCharacter* Nearby = SpawnZombie(FVector(300,130,100));
	AZombieCharacter* Farther = SpawnZombie(FVector(300,310,100));
	if (!Hero || !Direct || !Nearby || !Farther || !Fixture.BeginPlayInTestWorld())
	{
		return false;
	}
	for (ACharacter* Character : TArray<ACharacter*>{Hero, Direct, Nearby, Farther})
	{
		Character->GetCharacterMovement()->GravityScale = 0.f;
	}
	const float WalkSpeed = Nearby->GetCharacterMovement()->MaxWalkSpeed;
	TestFalse(TEXT("Undisturbed distant zombie waits"), Nearby->UpdatePursuit(Hero));
	FActorSpawnParameters Params;
	Params.Owner = Hero;
	Params.Instigator = Hero;
	auto SpawnSpell = [&](const FVector& Position)
	{
		return World->SpawnActor<AMageSpellEffect>(Position, FRotator::ZeroRotator, Params);
	};
	AMageSpellEffect* Fire = SpawnSpell(FVector(0,0,100));
	if (!Fire)
	{
		return false;
	}
	Fire->Launch(FVector::ForwardVector, 500.f, 45.f);
	auto Advance = [&](int32 Frames)
	{
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			Fixture.TickTestWorld(1.f / 60.f);
		}
	};
	Advance(18);
	TestFalse(TEXT("Projectile direct hit kills"), Direct->HealthComponent->IsAlive());
	TestTrue(TEXT("Splash falls off with distance"), Nearby->HealthComponent->Health < Farther->HealthComponent->Health &&
		Farther->HealthComponent->Health < Farther->HealthComponent->MaxHealth);
	TestEqual(TEXT("Blast pauses chase"), Nearby->GetCharacterMovement()->MaxWalkSpeed, 0.f);
	// A wall impact has no direct victim. Use the actual stopping point for falloff.
	AActor* Wall = World->SpawnActor<AActor>();
	if (!Wall)
	{
		return false;
	}
	UBoxComponent* WallCollision = NewObject<UBoxComponent>(Wall);
	Wall->SetRootComponent(WallCollision);
	WallCollision->InitBoxExtent(FVector(20, 500, 300));
	WallCollision->SetCollisionProfileName(TEXT("BlockAll"));
	WallCollision->SetWorldLocation(FVector(5000, 0, 100));
	WallCollision->RegisterComponent();
	AZombieCharacter* Exposed = SpawnZombie(FVector(4920, 140, 100));
	AZombieCharacter* Wounded = SpawnZombie(FVector(4920, -170, 100));
	AZombieCharacter* Outside = SpawnZombie(FVector(4966, 370, 100));
	AZombieCharacter* Sheltered = SpawnZombie(FVector(5100, 0, 100));
	AMageSpellEffect* WallShot = SpawnSpell(FVector(4700, 0, 100));
	if (!Exposed || !Wounded || !Outside || !Sheltered || !WallShot)
	{
		return false;
	}
	for (AZombieCharacter* Enemy : {Exposed, Wounded, Outside, Sheltered})
	{
		Enemy->GetCharacterMovement()->GravityScale = 0.f;
	}
	UGameplayStatics::ApplyDamage(Wounded, Wounded->HealthComponent->Health - 2.f, nullptr, Hero, nullptr);
	WallShot->Launch(FVector::ForwardVector, 500.f, 45.f);
	Advance(14);
	const float BlastDistance = FVector::Dist2D(WallShot->GetActorLocation(), Exposed->GetActorLocation());
	TestEqual(TEXT("Wall blast applies linear distance falloff"), Exposed->HealthComponent->Health,
		Exposed->HealthComponent->MaxHealth - 45.f * (1.f - BlastDistance / 500.f), 0.05f);
	TestEqual(TEXT("Wall splash leaves wounded neighbor alive"), Wounded->HealthComponent->Health, 1.f);
	TestEqual(TEXT("No splash beyond radius"), Outside->HealthComponent->Health, Outside->HealthComponent->MaxHealth);
	TestEqual(TEXT("Solid wall shields enemies behind it"), Sheltered->HealthComponent->Health, Sheltered->HealthComponent->MaxHealth);
	Advance(60);
	TestTrue(TEXT("Blast starts chase outside detection"), Nearby->UpdatePursuit(Hero));
	TestEqual(TEXT("Blast starts run"), Nearby->GetCharacterMovement()->MaxWalkSpeed, Nearby->RunSpeed);
	Nearby->ReceiveBlast(10000.f, Hero);
	TestEqual(TEXT("Splash alone cannot kill"), Nearby->HealthComponent->Health, 1.f);
	AMageSpellEffect* Frost = SpawnSpell(Nearby->GetActorLocation());
	if (!Frost)
	{
		return false;
	}
	const float FartherHealth = Farther->HealthComponent->Health;
	Frost->ReleaseFrost(450.f, 1.5f);
	TestEqual(TEXT("Frost does not change HP"), Farther->HealthComponent->Health, FartherHealth);
	TestEqual(TEXT("Wounded zombie survives the control spell"), Nearby->HealthComponent->Health, 1.f);
	Advance(65);
	TestEqual(TEXT("Frost cancels pending blast sprint"), Nearby->GetCharacterMovement()->MaxWalkSpeed, 0.f);
	TestFalse(TEXT("Frozen zombie pauses pursuit"), Nearby->UpdatePursuit(Hero));
	Advance(35);
	TestTrue(TEXT("Thawed zombie remembers distant hero"), Nearby->UpdatePursuit(Hero));
	TestEqual(TEXT("Thaw restores configured walking speed"), Nearby->GetCharacterMovement()->MaxWalkSpeed, WalkSpeed);
	AZombieCharacter* Roarer = SpawnZombie(Hero->GetActorLocation() + FVector(400,0,0));
	if (!TestNotNull(TEXT("Roaring enemy spawned"), Roarer) || !TestNotNull(TEXT("Roar clip assigned"), Roarer->RoarAnimation.Get()))
	{
		return false;
	}
	Roarer->GetCharacterMovement()->GravityScale = 0.f;
	TestFalse(TEXT("Roar pauses approach"), Roarer->UpdatePursuit(Hero));
	TestEqual(TEXT("Roar holds movement"), Roarer->GetCharacterMovement()->MaxWalkSpeed, 0.f);
	Advance(200);
	TestEqual(TEXT("Completed roar starts run"), Roarer->GetCharacterMovement()->MaxWalkSpeed, Roarer->RunSpeed);
	Roarer->Freeze(0.1f);
	Advance(15);
	TestTrue(TEXT("Thawed enemy resumes chase inside roar radius"), Roarer->UpdatePursuit(Hero));
	TestEqual(TEXT("Thawed enemy cannot instantly re-roar"), Roarer->GetCharacterMovement()->MaxWalkSpeed, WalkSpeed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageCastMovementTest, "MageVsZombies.Combat.CastMovement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMageCastMovementTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper Fixture;
	if (!Fixture.CreateTestWorld(EWorldType::Game))
	{
		return false;
	}
	UWorld* World = Fixture.GetTestWorld();
	UClass* HeroClass = LoadClass<AMageVsZombiesCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	AMageVsZombiesCharacter* Hero = World->SpawnActor<AMageVsZombiesCharacter>(HeroClass);
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	if (!Hero || !Controller || !Fixture.BeginPlayInTestWorld())
	{
		return false;
	}
	Controller->Possess(Hero);
	APawn* Pawn = Hero;
	const FRotator SideView(0.f, 90.f, 0.f);
	const double InitialYaw = Hero->GetActorRotation().Yaw;
	Pawn->FaceRotation(SideView, 0.1f);
	TestEqual(TEXT("Idle camera orbit holds hero facing"), Hero->GetActorRotation().Yaw, InitialYaw);

	UCharacterMovementComponent* Movement = Hero->GetCharacterMovement();
	UAnimInstance* Anim = Hero->GetMesh()->GetAnimInstance();
	if (!TestNotNull(TEXT("Hero AnimBP loaded"), Anim))
	{
		return false;
	}
	for (const bool bFire : {true, false})
	{
		Movement->SetMovementMode(MOVE_Walking);
		Movement->Velocity = FVector(300.f, 0.f, 0.f);
		Hero->DoMove(0.f, 1.f);
		if (bFire)
		{
			Hero->CastFireball();
		}
		else
		{
			Hero->CastFrost();
		}
		TestTrue(TEXT("Cast montage started"), Anim->IsAnyMontagePlaying());
		TestTrue(TEXT("Cast stops existing velocity"), Hero->GetVelocity().IsNearlyZero());
		Hero->DoMove(0.f, 1.f);
		TestTrue(TEXT("Cast clears and blocks movement input"), Hero->GetPendingMovementInputVector().IsNearlyZero());
		Hero->DoJumpStart();
		TestFalse(TEXT("Cast blocks jumping"), Hero->bPressedJump);
		Anim->Montage_Stop(0.f);
		Fixture.TickTestWorld(1.f / 30.f);
		Hero->DoMove(0.f, 1.f);
		TestFalse(TEXT("Interrupted cast releases movement"), Hero->GetPendingMovementInputVector().IsNearlyZero());
		Hero->ConsumeMovementInputVector();
	}
	// Drive the actual montage and its notify, with a third-person camera offset from the hand.
	UClass* ZombieClass = LoadClass<AZombieCharacter>(nullptr, TEXT("/Game/Characters/Zombie/BP_Zombie.BP_Zombie_C"));
	const FVector Origin = Hero->GetActorLocation();
	auto* Target = World->SpawnActor<AZombieCharacter>(ZombieClass, Origin + FVector(650, 0, 0), FRotator::ZeroRotator);
	auto* Neighbor = World->SpawnActor<AZombieCharacter>(ZombieClass, Origin + FVector(650, 170, 0), FRotator::ZeroRotator);
	if (!Target || !Neighbor)
	{
		return false;
	}
	for (AZombieCharacter* Enemy : {Target, Neighbor})
	{
		Enemy->DetachFromControllerPendingDestroy();
		Enemy->GetCharacterMovement()->DisableMovement();
	}
	Hero->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	UCameraComponent* Camera = Hero->GetFollowCamera();
	Camera->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	Camera->SetWorldLocation(Origin + FVector(-200, 125, 80));
	Camera->SetWorldRotation((Target->GetActorLocation() - Camera->GetComponentLocation()).Rotation());
	Movement->GravityScale = 0.f;
	Movement->Velocity = FVector::ZeroVector;
	Movement->SetMovementMode(MOVE_Walking);
	Hero->CastFireball();
	for (int32 Frame = 0; Frame < 240; ++Frame)
	{
		Fixture.TickTestWorld(1.f / 60.f);
	}
	TestFalse(TEXT("Camera aimed cast kills through the real release notify"), Target->HealthComponent->IsAlive());
	TestTrue(TEXT("Same cast wounds the neighbor"), Neighbor->HealthComponent->IsAlive()
		&& Neighbor->HealthComponent->Health < Neighbor->HealthComponent->MaxHealth);
	return true;
}

#endif
