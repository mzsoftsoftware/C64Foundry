# Emulator Runtime and Threading

## Purpose

This document describes the responsibilities and ownership of `EmulatorController`, `EmulatorWorker`, `IECSystem`, `IECDeviceFactory` and `EmulationScheduler`.

It records the integrated runtime architecture and its lifecycle rules.

## `EmulatorController`

The controller is the external control boundary for the emulator runtime.

Responsibilities:

- Own and manage the worker and its `QThread`.
- Forward emulator and IEC requests to the worker through the established queued signal/slot mechanism.
- Receive worker notifications and expose them through controller signals.
- Keep emulator request/response routing separate from IEC request/response routing.
- Avoid owning or directly managing IEC infrastructure.
- Avoid constructing concrete IEC devices.
- Avoid exposing the machine or its internal runtime objects.

The controller does not need to know about `IECBus`, `IECProtocol`, `IECDeviceManager`, `IECDeviceFactory` or individual IEC device classes.

## `EmulatorWorker`

The worker is the composition root for runtime objects that execute in the emulation thread.

It owns and initializes:

- `C64Machine`
- `IECDeviceFactory`
- `IECSystem`
- `EmulationScheduler`

The construction order is:

1. `C64Machine`
2. `IECDeviceFactory`
3. `IECSystem`
4. `EmulationScheduler`

The destruction order is the reverse:

1. `EmulationScheduler`
2. `IECSystem`
3. `IECDeviceFactory`
4. `C64Machine`

This order matters: `IECSystem` must be destroyed while factory-owned devices still exist, so manager registrations and non-owning references can be removed safely before the factory destroys those devices.

The worker:

- Runs the emulation loop and controls timing.
- Processes queued emulator and IEC requests.
- Delegates cycle advancement to `EmulationScheduler`.
- Uses `IECSystem` for IEC reset, requests and event collection.
- Forwards generic IEC system/device event batches to the controller.
- Does not depend on concrete IEC device or disk-image classes.

## `IECSystem`

`IECSystem` is the central IEC runtime facade.

It owns:

- `IECBus`
- One central `IECProtocol`
- `IECDeviceManager`

It coordinates the protocol, generic device routing, configured device lifecycle, reset and event collection.

`IECSystem` does not own `IECDeviceFactory` or concrete IEC devices. It uses the factory to create and destroy devices and the manager to register and route them.

## `IECDeviceFactory`

The factory is owned by the worker. It creates and owns concrete IEC devices and any shared backend resources required by them.

- Device creation and destruction occur in the emulation thread.
- The factory does not perform IEC protocol routing.
- The factory does not participate in the per-cycle hot path.
- Devices are unregistered from the manager before the factory destroys them.

The Foundry Drive is one factory-owned IEC device. Its internal `IECFoundryDisk` objects are owned by the drive and are not registered with the manager.

## `EmulationScheduler`

The scheduler is constructed with the machine and IEC system:

```cpp
explicit EmulationScheduler(C64Machine* ptrMachine, IECSystem* ptrIECSystem);
```

Its public execution operations are `clock()` and `runCycles(quint64 cycles)`.

For each emulated cycle, `clock()` advances:

1. `C64Machine::clock()`
2. `IECSystem::clock()`

`runCycles()` repeatedly invokes `clock()`.

The worker does not call `IECSystem::clock()` separately. This avoids duplicate IEC advancement and keeps machine/IEC ordering in one place.

## Request and event flow

- External callers submit `EmulatorRequest` or `IECRequest` objects through `EmulatorController`.
- The controller forwards requests to the worker through signals/slots.
- The worker processes requests in the emulation thread and delegates IEC-specific operations to `IECSystem`.
- `IECSystem` returns generic events to the worker.
- The worker forwards event batches through controller-facing signals.
- The GUI and other clients do not receive live pointers to worker-owned runtime objects.

Device-specific GUI operations use the generic IEC request mechanism and `DeviceId`. The worker and controller do not need concrete device dependencies.

## Reset and shutdown

`EmulatorWorker` delegates IEC reset semantics to `IECSystem::reset()` for power-on and hard-reset operations.

The worker's run loop owns final machine shutdown. Object destruction then follows the dependency order described above.

Resetting the IEC runtime must reset transient protocol and device state without unintentionally changing persistent device configuration or disk-image assignments.

## Thread affinity and lifecycle

- Runtime objects are created and destroyed in the worker's controlled lifecycle.
- GUI/external requests cross the thread boundary through the controller/worker request path.
- No GUI widget or GUI-owned object is accessed directly from the worker.
- Factory operations and device lifecycle changes execute in the emulation thread.
- The manager must never retain pointers to destroyed devices.
- The system is destroyed before the factory so registrations can be removed while devices remain alive.

## Performance rules

The hot path is the repeated execution path used while the emulator is running.

- No device creation or destruction.
- No registration or unregistration.
- No dynamic list reconstruction.
- No unnecessary signal/slot dispatch for synchronous per-cycle work.
- No avoidable temporary allocations or data copies.
- No verbose logging.
- Use direct calls and compact, predictable data structures for bounded domains.
- Optimize based on profiling and measurements; do not sacrifice correctness for speculative micro-optimizations.

## Implementation status

The runtime architecture is integrated:

- `EmulatorController` provides the external request and notification boundary.
- `EmulatorWorker` owns the runtime components and controls their lifecycle.
- `EmulationScheduler` provides the central machine/IEC clock path.
- `IECSystem` owns the central IEC infrastructure.
- `IECDeviceFactory` owns concrete IEC devices.
- `IECDeviceManager` provides generic multi-address registration and event routing.

The Foundry Drive and Disk implementation is also integrated for the currently agreed D64 and DOS command scope. Its responsibilities and limitations are documented in [IEC Subsystem Architecture](IEC.md).

This document describes runtime ownership and threading. It is not a feature roadmap for individual IEC devices.

## Performance and architectural non-goals

- No concrete IEC device dependencies in `EmulatorController` or `EmulatorWorker`.
- No device creation or destruction in the normal emulation-cycle path.
- No per-device protocol instances.
- No direct GUI access to worker-owned runtime objects.
- No second owner for factory-owned devices.

