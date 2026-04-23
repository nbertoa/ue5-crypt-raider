#include "TriggerComponent.h"

#include "GrabberComponent.h"
#include "MoverComponent.h"

UTriggerComponent::UTriggerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UTriggerComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UTriggerComponent::TickComponent(float DeltaTime,
                                       ELevelTick TickType,
                                       FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateMover();
}

void UTriggerComponent::SetMover(UMoverComponent* Mover)
{
	MoverRef = Mover;
}

AActor* UTriggerComponent::GetOverlappingActorWithTag() const
{
	TArray<AActor*> OverlappingActors;
	GetOverlappingActors(OverlappingActors);

	for (AActor* OverlappingActor : OverlappingActors)
	{
		if (!IsValid(OverlappingActor))
		{
			continue;
		}

		// The actor must carry the configured puzzle key tag...
		if (!OverlappingActor->ActorHasTag(TagName))
		{
			continue;
		}

		// ...AND must NOT be currently held by the grabber.
		// A key hovering above the plate while the player holds it should never activate the door.
		if (OverlappingActor->ActorHasTag(TEXT("Grabbed")))
		{
			continue;
		}

		return OverlappingActor;
	}

	return nullptr;
}

void UTriggerComponent::UpdateMover()
{
	if (!ensureMsgf(IsValid(MoverRef),
	                TEXT("UTriggerComponent [%s]: MoverRef is null — call SetMover() from Blueprint."),
	                *GetOwner()->GetName()))
	{
		return;
	}

	AActor* KeyActor = GetOverlappingActorWithTag();

	if (IsValid(KeyActor))
	{
		// Pin the key in place on the trigger pedestal:
		// disable physics so it doesn't roll off when the door starts moving,
		// then attach it so it moves with the trigger if the trigger itself is ever moved.
		UPrimitiveComponent* ActorRoot = Cast<UPrimitiveComponent>(KeyActor->GetRootComponent());
		if (IsValid(ActorRoot))
		{
			ActorRoot->SetSimulatePhysics(false);
			ActorRoot->AttachToComponent(this, FAttachmentTransformRules::KeepWorldTransform);
		}

		MoverRef->ActivateMovement();

		UE_LOG(LogCryptRaider, Log,
		       TEXT("UTriggerComponent [%s]: Key actor '%s' accepted — activating mover."),
		       *GetOwner()->GetName(), *KeyActor->GetName());
	}
	else
	{
		MoverRef->DeactivateMovement();
	}
}
