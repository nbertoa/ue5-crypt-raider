#include "GrabberComponent.h"

#include "PhysicsEngine/PhysicsHandleComponent.h"

DEFINE_LOG_CATEGORY(LogCryptRaider);

UGrabberComponent::UGrabberComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UGrabberComponent::BeginPlay()
{
	Super::BeginPlay();

	InitPhysicsHandleComponent();
}

void UGrabberComponent::TickComponent(float DeltaTime,
                                       ELevelTick TickType,
                                       FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdatePhysicsHandle();
}

// ─── Grab / Release ───────────────────────────────────────────────────────────

void UGrabberComponent::Grab()
{
	if (!ensureMsgf(IsValid(PhysicsHandleComponent),
	                TEXT("UGrabberComponent [%s]: PhysicsHandleComponent is null in Grab()."),
	                *GetOwner()->GetName()))
	{
		return;
	}

	FHitResult HitResult;
	if (!HasTraceHit(HitResult))
	{
		// Nothing in range — no-op.
		return;
	}

	UPrimitiveComponent* HitPrimitive = HitResult.GetComponent();
	if (!ensureMsgf(IsValid(HitPrimitive),
	                TEXT("UGrabberComponent [%s]: Hit component is null after sweep."),
	                *GetOwner()->GetName()))
	{
		return;
	}

	AActor* HitActor = HitResult.GetActor();
	if (!ensureMsgf(IsValid(HitActor),
	                TEXT("UGrabberComponent [%s]: Hit actor is null after sweep."),
	                *GetOwner()->GetName()))
	{
		return;
	}

	// Enable physics so the handle can move it, then wake it so it doesn't sleep immediately.
	HitPrimitive->SetSimulatePhysics(true);
	HitPrimitive->WakeAllRigidBodies();

	// Tag the actor so UTriggerComponent ignores it while it is being carried.
	// A key must not unlock its door while the player holds it mid-air over the trigger.
	HitActor->Tags.Add(GrabbedTag);

	// Detach from any parent before handing to the physics handle —
	// a still-attached actor would fight the handle's position updates.
	HitActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	PhysicsHandleComponent->GrabComponentAtLocationWithRotation(
		HitPrimitive,
		NAME_None,
		HitResult.ImpactPoint,
		GetComponentRotation());

	UE_LOG(LogCryptRaider, Log,
	       TEXT("UGrabberComponent [%s]: Grabbed actor '%s'."),
	       *GetOwner()->GetName(), *HitActor->GetName());
}

void UGrabberComponent::Release()
{
	if (!ensureMsgf(IsValid(PhysicsHandleComponent),
	                TEXT("UGrabberComponent [%s]: PhysicsHandleComponent is null in Release()."),
	                *GetOwner()->GetName()))
	{
		return;
	}

	UPrimitiveComponent* GrabbedComponent = PhysicsHandleComponent->GetGrabbedComponent();
	if (!IsValid(GrabbedComponent))
	{
		// Nothing held — no-op.
		return;
	}

	AActor* GrabbedActor = GrabbedComponent->GetOwner();
	if (IsValid(GrabbedActor))
	{
		GrabbedActor->Tags.Remove(GrabbedTag);

		UE_LOG(LogCryptRaider, Log,
		       TEXT("UGrabberComponent [%s]: Released actor '%s'."),
		       *GetOwner()->GetName(), *GrabbedActor->GetName());
	}

	PhysicsHandleComponent->ReleaseComponent();
}

// ─── Private helpers ──────────────────────────────────────────────────────────

bool UGrabberComponent::HasTraceHit(FHitResult& HitResult)
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("UGrabberComponent::HasTraceHit — World is null.")))
	{
		return false;
	}

	const FVector Start           = GetComponentLocation();
	const FVector End             = Start + GetForwardVector() * MaxGrabDistance;
	// ECC_GameTraceChannel2 is the custom "Grabber" trace channel configured in Project Settings.
	const ECollisionChannel Channel = ECollisionChannel::ECC_GameTraceChannel2;
	const FCollisionShape Sphere  = FCollisionShape::MakeSphere(GrabRadius);

	return World->SweepSingleByChannel(HitResult, Start, End, FQuat::Identity, Channel, Sphere);
}

void UGrabberComponent::InitPhysicsHandleComponent()
{
	AActor* Owner = GetOwner();
	if (!ensureMsgf(IsValid(Owner),
	                TEXT("UGrabberComponent::InitPhysicsHandleComponent — Owner is null.")))
	{
		return;
	}

	PhysicsHandleComponent = Owner->FindComponentByClass<UPhysicsHandleComponent>();

	// Hard dependency: the grabber is non-functional without the physics handle.
	// check() is appropriate here — this is a setup invariant, not a runtime condition.
	check(IsValid(PhysicsHandleComponent));
}

void UGrabberComponent::UpdatePhysicsHandle()
{
	if (!IsValid(PhysicsHandleComponent))
	{
		return;
	}

	// Keep the handle target at HoldDistance in front of the camera every frame.
	const FVector TargetLocation = GetComponentLocation() + GetForwardVector() * HoldDistance;
	PhysicsHandleComponent->SetTargetLocationAndRotation(TargetLocation, GetComponentRotation());

	// Wake the grabbed body each tick — physics bodies sleep automatically after a short
	// period of low activity. A sleeping body ignores handle position updates entirely,
	// causing the held object to freeze in place.
	UPrimitiveComponent* GrabbedPrimitive = PhysicsHandleComponent->GetGrabbedComponent();
	if (IsValid(GrabbedPrimitive))
	{
		GrabbedPrimitive->WakeAllRigidBodies();
	}
}
