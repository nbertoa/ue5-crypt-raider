# ue5-crypt-raider

A UE5 C++ first-person puzzle game prototype where the player grabs and places physics objects to solve environmental puzzles. Built on the Unreal first-person template, with three custom actor components implementing the core puzzle loop: grabbing, triggering, and moving.

Based on the Udemy course [Unreal Engine 5: The Ultimate Game Developer Course](https://www.udemy.com/course/unrealcourse/), with architectural improvements, defensive programming patterns, and full Doxygen documentation applied.

📺 [Demo Video](https://www.youtube.com/watch?v=Mwl6rcNtL3c) &nbsp;|&nbsp; 📝 [Blog Post](https://nbertoa.wordpress.com/2023/05/17/unreal-5-c-crypt-rider/) &nbsp;|&nbsp; 📖 [Learning Source](https://www.udemy.com/course/unrealcourse/)

---

## Features

- First-person physics object grabbing via sphere sweep + `UPhysicsHandleComponent`
- Tag-based puzzle trigger system with "Grabbed" exclusion
- Constant-speed door mover with configurable offset and travel time
- Custom `LogCryptRaider` log category throughout

---

## Architecture

```
ACryptRaiderCharacter  (ACharacter)
│
├── UGrabberComponent  (USceneComponent)
│     Attached to the first-person camera
│     Grab()    — sphere sweep → enable physics → tag actor → hand to physics handle
│     Release() — remove tag → release physics handle
│     Tick()    — keep handle target at HoldDistance in front of camera
│                 + wake rigid body each frame to prevent sleep
│
├── UTriggerComponent  (UBoxComponent)
│     Placed in level as a trigger volume
│     Tick()    — scan overlapping actors for TagName AND NOT "Grabbed"
│                 → pin accepted key (disable physics, attach to trigger)
│                 → ActivateMovement() / DeactivateMovement() on MoverRef
│
└── UMoverComponent  (UActorComponent)
      Placed on door/gate actors
      Move()    — VInterpConstantTo between StartLocation and StartLocation + MoveOffset
                  Speed = MoveOffset.Length() / Time (constant, designer-predictable)
```

**Communication contract between components:**

The `"Grabbed"` actor tag is the key interface between `UGrabberComponent` and `UTriggerComponent`. When the player picks up an object, `Grab()` adds the tag. `UTriggerComponent::GetOverlappingActorWithTag()` explicitly excludes actors with this tag — a key hovering above the pressure plate while held in the player's hand must not activate the door. The key must be physically released onto the trigger.

`UMoverComponent` has no knowledge of triggers. `UTriggerComponent` holds a reference to it set at runtime from Blueprint via `SetMover()`. This one-way dependency makes the mover reusable with any trigger type.

---

## Key Design Decisions

**`UGrabberComponent` as a `USceneComponent`** — By extending `USceneComponent` rather than `UActorComponent`, the grabber has a world transform of its own. Attaching it to the first-person camera means `GetComponentLocation()` and `GetForwardVector()` always return the camera's position and look direction — no manual coordinate conversion needed. The sphere sweep start and the physics handle target are both derived directly from the component transform.

**Sphere sweep over line trace** — A line trace for grabbing is too precise and frustrating for a puzzle game: the player has to aim exactly at an object's surface. A sphere sweep with a configurable `GrabRadius` creates a forgiveness zone around the aim point, making picking up irregularly shaped objects (keys, statues) feel natural without requiring pixel-perfect alignment.

**`WakeAllRigidBodies()` every tick** — UE's physics system puts rigid bodies to sleep after a period of low velocity. A sleeping body ignores position updates from `UPhysicsHandleComponent`, causing the held object to freeze mid-air even though the handle target is moving. Calling `WakeAllRigidBodies()` on the grabbed primitive each tick ensures the physics engine always processes the handle constraint.

**`VInterpConstantTo` over `VInterpTo`** — `UMoverComponent` uses `VInterpConstantTo` which moves at a fixed speed regardless of remaining distance. `VInterpTo` would ease out exponentially, meaning the door would slow near the end and never quite reach the target position in a deterministic time. Constant-speed movement gives designers a reliable `Time` parameter: the door always takes exactly that many seconds to open or close.

**Tag-based trigger exclusion** — Rather than storing a reference to the currently grabbed actor in `UTriggerComponent` (which would create a coupling between the two components), the system uses the actor's tag array as a communication channel. `UGrabberComponent` writes `"Grabbed"`, `UTriggerComponent` reads it. The components remain fully independent — swapping one doesn't require touching the other.

**`SetMover()` from Blueprint** — `UMoverComponent` is wired to `UTriggerComponent` at runtime via a Blueprint-callable `SetMover()` call in the level Blueprint or the door actor's `BeginPlay`. This avoids asset-level coupling: a trigger does not need a hard serialized reference to a specific mover. Any trigger can drive any mover by calling `SetMover()` with the right target, making the puzzle system composable.

---

## Improvements vs. Original Course Code

| Location | Change |
|---|---|
| `GrabberComponent.cpp` | Added explanation of why `WakeAllRigidBodies()` is called every tick (physics sleep) |
| `GrabberComponent.h` | Added `LogCryptRaider` custom log category declaration |
| `TriggerComponent.cpp` | Replaced nested `if` chain in `GetOverlappingActorWithTag()` with flat early-return loop |
| `TriggerComponent.cpp` | `ensureMsgf` on `MoverRef` with actionable message: "call SetMover() from Blueprint" |
| `MoverComponent.cpp` | Added comment explaining `VInterpConstantTo` vs `VInterpTo` design choice |
| All files | `LogTemp` replaced with custom `LogCryptRaider` category |
| All files | Raw pointers for cached component references upgraded to `TObjectPtr<T>` |
| All files | `check()` on recoverable conditions replaced with `ensureMsgf()` |

---

## Engine Version

Unreal Engine **5.0**

---

## Repository Structure

```
CryptRaider.uproject
Config/
Source/CryptRaider/
  CryptRaider.Build.cs
  CryptRaider.h / .cpp
  CryptRaiderGameMode.h / .cpp
  CryptRaiderCharacter.h / .cpp
  CryptRaiderProjectile.h / .cpp
  GrabberComponent.h / .cpp
  TriggerComponent.h / .cpp
  MoverComponent.h / .cpp
  TP_PickUpComponent.h / .cpp
  TP_WeaponComponent.h / .cpp
```
