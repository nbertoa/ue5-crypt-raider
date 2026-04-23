#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Logging/LogMacros.h"
#include "GrabberComponent.generated.h"

/** Custom log category for all CryptRaider systems. */
DECLARE_LOG_CATEGORY_EXTERN(LogCryptRaider, Log, All);

/**
 * @class UGrabberComponent
 *
 * A USceneComponent that gives its owner the ability to grab and release physics objects.
 *
 * Architecture:
 *   This component is attached to the player's first-person camera so its forward vector
 *   always matches the camera's look direction. It works in tandem with a
 *   UPhysicsHandleComponent that must exist on the same actor — resolved lazily in BeginPlay().
 *
 * Grab flow:
 *   1. Grab() fires a sphere sweep along the camera forward vector.
 *   2. On hit, the component enables physics on the hit primitive, wakes its rigid bodies,
 *      tags the owning actor as "Grabbed" (so UTriggerComponent ignores it while held),
 *      detaches it from any parent, and hands it to UPhysicsHandleComponent.
 *   3. Every tick, UpdatePhysicsHandle() moves the handle target to HoldDistance units
 *      in front of the camera, keeping the held object floating at arm's length.
 *   4. Release() removes the "Grabbed" tag and releases the physics handle.
 *
 * The "Grabbed" tag is the communication contract with UTriggerComponent:
 *   a tagged actor will NOT unlock a door even if it physically overlaps the trigger volume.
 *   This prevents the player from cheating by throwing the key onto the pressure plate
 *   while still holding it.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CRYPTRAIDER_API UGrabberComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UGrabberComponent();

	// ~ UActorComponent interface
	virtual void TickComponent(float DeltaTime,
	                           ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	// ~ End UActorComponent interface

	/**
	 * Attempts to grab the nearest physics object within MaxGrabDistance in front of the component.
	 * If a valid object is found, it is picked up and held at HoldDistance.
	 * Safe to call when nothing is in range — no-ops gracefully.
	 */
	UFUNCTION(BlueprintCallable, Category = "Grabber")
	void Grab();

	/**
	 * Releases the currently held object (if any).
	 * Removes the "Grabbed" tag from the released actor.
	 * Safe to call when nothing is held — no-ops gracefully.
	 */
	UFUNCTION(BlueprintCallable, Category = "Grabber")
	void Release();

protected:
	// ~ UActorComponent interface
	virtual void BeginPlay() override;
	// ~ End UActorComponent interface

private:
	/**
	 * Performs a sphere sweep forward from the component's location.
	 * Uses the custom trace channel ECC_GameTraceChannel2 (must be configured in Project Settings).
	 *
	 * @param HitResult  Output: the closest blocking hit within MaxGrabDistance.
	 * @return           True if a blocking hit was found.
	 */
	bool HasTraceHit(FHitResult& HitResult);

	/**
	 * Finds and caches the UPhysicsHandleComponent on the owning actor.
	 * Called once in BeginPlay(). Asserts that the component exists — it is a hard
	 * dependency: without it, the grabber cannot function at all.
	 */
	void InitPhysicsHandleComponent();

	/**
	 * Called every tick to keep the physics handle target in front of the camera.
	 * Also wakes the grabbed rigid body each frame to prevent it from sleeping
	 * while being held (sleeping bodies ignore handle position updates).
	 */
	void UpdatePhysicsHandle();

	/** Maximum distance from the component at which an object can be grabbed, in cm. */
	UPROPERTY(EditAnywhere, Category = "Settings")
	float MaxGrabDistance{ 400.0f };

	/** Radius of the sphere sweep used to detect grabbable objects, in cm. */
	UPROPERTY(EditAnywhere, Category = "Settings")
	float GrabRadius{ 100.0f };

	/** Distance from the component at which the grabbed object is held, in cm. */
	UPROPERTY(EditAnywhere, Category = "Settings")
	float HoldDistance{ 200.0f };

	/**
	 * Cached reference to the UPhysicsHandleComponent on the owning actor.
	 * Raw pointer is appropriate here — this component does not own the handle,
	 * and both share the same actor lifetime. Not a UPROPERTY because it is
	 * resolved at runtime via FindComponentByClass<> and does not need GC tracking.
	 */
	TObjectPtr<class UPhysicsHandleComponent> PhysicsHandleComponent;

	/**
	 * Tag applied to grabbed actors.
	 * UTriggerComponent checks for this tag to exclude held objects from puzzle triggers —
	 * a key carried in the player's hand must not unlock the door it is physically inside.
	 */
	const FName GrabbedTag{ TEXT("Grabbed") };
};
