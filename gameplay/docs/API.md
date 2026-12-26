# API (skrót)

Przestrzenie nazw: `eage::physics`, `eage::anim`, `eage::ai`, `eage::math`. Jednostki: metry, sekundy, radiany.

**IPhysicsWorld** – `AddStaticBox/AddDynamicBox/RemoveBody/SetEnabled/SetBoxShape/GetBodyPose/Set|GetUserData`, `Step(dt)`, `Raycast`, `SweepCapsule(from,to,radius,halfSegment,mask)`, `ComputePenetration`. Kapsuła: środek, promień, połowa odcinka walcowego; wysokość = 2·(halfSegment+radius). Warstwy: `LayerStatic|Door|Item|Character`; `kWorldMask` = Static|Door.

**FixedStepper(step=1/60, maxSteps=5)** – `Advance(frameDt, tick)`, `Alpha()`.

**CharacterController(world, params, feet)** – `Update(CharacterInput, dt)`, `State()` (`position`=stopy, `velocity`, `grounded`, `crouched`, `justLanded`, `justJumped`, `landingSpeed`), `EyePosition()`, `Teleport()`. `CharacterParams`: promień 0.3, wysokość 1.8/1.2 (kuc.), chód 2.0, bieg 4.5, kucanie 1.2 m/s, `stepHeight` 0.35, `maxSlopeDeg` 50, grawitacja 14, skok 5 m/s (~0.89 m), coyote/jump-buffer 0.1 s. Wartości do strojenia pod grę.

**CameraTPP** – `AddLook(dYaw,dPitch)`, `Zoom`, `Update(world, feet, dt)`, `View()` (`position`, `target`, `forward`). Sonda kulista r=0.25; zbliżanie natychmiastowe, oddalanie wygładzone.

**InteractionSystem** – `AddDoor(DoorDesc)`, `AddItem(type,name,center,half,dynamic)`, `RegisterOccupant`, `Update(dt)`, `FindTarget(eye,dir,reach)`, `Interact(target, inventory)`, `DoorAngle(id)` (rad, obrót Y względem zamkniętego), `TakeEvents()`.

**Animacje** – `Skeleton` (+`Finalize()`), `AnimationClip`, `SampleClip`, `BlendPoses`, `Animator` (`AddState` – pojedynczy klip lub blend 1D, `Play(state, fade)`, `SetParameter`, `Tick(dt, dist, visible)` → czy przeliczono, `SkinMatrices()`), `CharacterAnimDriver` (stany: Idle, Locomotion, CrouchIdle, CrouchMove, Jump, Fall, Land).

**Nawigacja** – `NavGrid(NavParams)`: `Build(world)`, `FindPath(world, from, to, out)`; `NpcAgent`: `SetTarget`, `Update(dt)`, `GetStatus()` (Idle/Moving/Arrived/NoPath/Stuck). `cellSize` musi być mniejszy niż głębokość stopnia schodów.
