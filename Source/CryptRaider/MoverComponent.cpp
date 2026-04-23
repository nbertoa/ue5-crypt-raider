#include "MoverComponent.h"

UMoverComponent::UMoverComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UMoverComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!ensureMsgf(IsValid(Owner),
	                TEXT("UMoverComponent::BeginPlay — Owner is null.")))
	{
		return;
	}

	// Capture the world-space position at spawn as the "closed" reference point.
	// All movement is expressed as an offset from this location.
	StartLocation = Owner->GetActorLocation();
}

void UMoverComponent::TickComponent(float DeltaTime,
                                     ELevelTick TickType,
                                     FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	Move(DeltaTime);
}

void UMoverComponent::ActivateMovement()
{
	bShouldMove = true;
}

void UMoverComponent::DeactivateMovement()
{
	bShouldMove = false;
}

void UMoverComponent::Move(const float DeltaTime)
{
	AActor* Owner = GetOwner();
	if (!ensureMsgf(IsValid(Owner),
	                TEXT("UMoverComponent::Move — Owner is null.")))
	{
		return;
	}

	const FVector CurrentLocation = Owner->GetActorLocation();
	const FVector TargetLocation  = bShouldMove ? StartLocation + MoveOffset : StartLocation;

	// Derive a constant speed so travel always takes exactly Time seconds.
	// VInterpConstantTo moves at a fixed rate regardless of remaining distance,
	// unlike VInterpTo which eases out. This makes door timing designer-predictable.
	const float Speed = MoveOffset.Length() / Time;

	const FVector NewLocation = FMath::VInterpConstantTo(CurrentLocation,
	                                                      TargetLocation,
	                                                      DeltaTime,
	                                                      Speed);
	Owner->SetActorLocation(NewLocation);
}
