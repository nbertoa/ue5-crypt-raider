#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "TriggerComponent.generated.h"

/**
 * @class UTriggerComponent
 *
 * A UBoxComponent that monitors its overlap volume and drives a UMoverComponent
 * based on whether a correctly-tagged actor is resting inside it.
 *
 * Architecture:
 *   UTriggerComponent extends UBoxComponent directly so it can be placed in the level
 *   as a visible trigger volume without requiring a separate actor wrapper. It checks
 *   its overlapping actors every tick and delegates movement to a UMoverComponent
 *   that is set from Blueprint via SetMover().
 *
 * Activation logic:
 *   An actor is considered a valid key if it carries TagName AND does NOT carry the
 *   "Grabbed" tag. The "Grabbed" exclusion is the critical safety check — it prevents
 *   the player from hovering the key above the trigger while still holding it with
 *   UGrabberComponent. The key must be physically placed (released) on the trigger plate
 *   for the puzzle to activate.
 *
 *   When a valid key is found, its root UPrimitiveComponent is pinned in place by
 *   disabling physics simulation and attaching it to this trigger — so the key stays
 *   on the pedestal and doesn't roll off when the door opens.
 *
 *   The MoverComponent reference is intentionally set at runtime from Blueprint
 *   (not serialized as a UPROPERTY asset reference) to keep the trigger and mover
 *   decoupled at the asset level — a trigger can be rewired to any mover in the level.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CRYPTRAIDER_API UTriggerComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	UTriggerComponent();

	// ~ UActorComponent interface
	virtual void TickComponent(float DeltaTime,
	                           ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	// ~ End UActorComponent interface

	/**
	 * Sets the mover that this trigger controls.
	 * Must be called from Blueprint before the trigger can activate movement.
	 *
	 * @param Mover  The UMoverComponent to activate/deactivate based on trigger state.
	 */
	UFUNCTION(BlueprintCallable, Category = "Trigger")
	void SetMover(class UMoverComponent* Mover);

protected:
	// ~ UActorComponent interface
	virtual void BeginPlay() override;
	// ~ End UActorComponent interface

private:
	/**
	 * Scans overlapping actors for one that carries TagName but NOT "Grabbed".
	 * Returns the first match, or nullptr if none qualifies.
	 *
	 * The "Grabbed" exclusion means an actor being held by UGrabberComponent
	 * will never count as a valid key — it must be released onto the trigger.
	 */
	AActor* GetOverlappingActorWithTag() const;

	/**
	 * Called every tick. Checks for a valid overlapping key actor and
	 * activates or deactivates MoverRef accordingly.
	 * Also pins the key in place once it is accepted (disables physics, attaches to trigger).
	 */
	void UpdateMover();

	/**
	 * The tag that a grabable object must carry to be accepted as a key by this trigger.
	 * Configured per-instance in the Blueprint Details panel.
	 */
	UPROPERTY(EditAnywhere, Category = "Settings")
	FName TagName;

	/**
	 * The mover driven by this trigger. Set at runtime via SetMover().
	 * Raw pointer is appropriate — the mover lives on another actor in the same level
	 * and both are managed by the world's actor lifetime.
	 */
	TObjectPtr<class UMoverComponent> MoverRef;
};
