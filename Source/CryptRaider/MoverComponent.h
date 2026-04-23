#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MoverComponent.generated.h"

/**
 * @class UMoverComponent
 *
 * An UActorComponent that interpolates its owner actor between a start position
 * and an offset position based on an active/inactive state set by UTriggerComponent.
 *
 * Architecture:
 *   UMoverComponent is a pure data-driven component — it has no knowledge of what
 *   triggers it. UTriggerComponent holds a reference to it and calls
 *   ActivateMovement() / DeactivateMovement() to toggle the direction of travel.
 *   This one-way dependency keeps the mover reusable: one mover can be driven by
 *   any trigger type without modification.
 *
 * Movement:
 *   Movement uses VInterpConstantTo for a constant-speed lerp rather than
 *   VInterpTo (exponential ease-out). This gives predictable, game-designer-friendly
 *   timing: the door always takes exactly Time seconds to open or close regardless
 *   of its current position.
 *
 *   Speed is derived from MoveOffset.Length() / Time so that any offset distance
 *   results in the configured travel time.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CRYPTRAIDER_API UMoverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMoverComponent();

	// ~ UActorComponent interface
	virtual void TickComponent(float DeltaTime,
	                           ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	// ~ End UActorComponent interface

	/**
	 * Activates movement toward StartLocation + MoveOffset.
	 * Called by UTriggerComponent when a valid key is detected.
	 */
	void ActivateMovement();

	/**
	 * Deactivates movement, returning the actor toward StartLocation.
	 * Called by UTriggerComponent when the key is removed.
	 */
	void DeactivateMovement();

protected:
	// ~ UActorComponent interface
	virtual void BeginPlay() override;
	// ~ End UActorComponent interface

private:
	/**
	 * Moves the owner actor toward the target location each tick using VInterpConstantTo.
	 * Target is StartLocation + MoveOffset when active, or StartLocation when inactive.
	 *
	 * @param DeltaTime  Frame delta time in seconds.
	 */
	void Move(float DeltaTime);

	/**
	 * World-space offset from the actor's start location when fully open.
	 * Default (0, 0, 600) moves the door straight up by 6 meters.
	 * Configured per-instance in the Blueprint Details panel.
	 */
	UPROPERTY(EditAnywhere, Category = "Settings")
	FVector MoveOffset{ 0.0f, 0.0f, 600.0f };

	/**
	 * Total travel time from closed to open (or open to closed), in seconds.
	 * Speed is automatically derived as MoveOffset.Length() / Time.
	 */
	UPROPERTY(EditAnywhere, Category = "Settings")
	float Time{ 4.0f };

	/**
	 * Initial value for bShouldMove. Can be set in Blueprint defaults to start
	 * the door in the open position for testing.
	 */
	UPROPERTY(EditAnywhere, Category = "Settings")
	bool bShouldMove{ false };

	/** World-space location of the actor at BeginPlay. Used as the closed reference point. */
	FVector StartLocation{ FVector::ZeroVector };
};
