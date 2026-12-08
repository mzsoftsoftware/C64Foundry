# Emulator Runtime and Threading

## Purpose

This document describes the responsibilities and ownership of `EmulatorController`, `EmulatorWorker`, `C64Machine`, the C64 I/O system, `IECSystem`, `IECDeviceFactory` and `EmulationScheduler`.

## `EmulatorController`

The controller is the external control boundary for the emulator runtime.

Responsibilities:

- Own and manage the worker and its `QThread`.
- Forward emulator, C64 I/O-device and IEC requests through the queued signal/slot mechanism.
- Receive worker notifications and expose them through controller signals.
- Keep emulator, C64 I/O-device and IEC request/response routing separate.
- Avoid owning or directly managing C64 hardware, IEC infrastructure or concrete devices.
- Avoid exposing the machine or its internal runtime objects.

## `EmulatorWorker`

The worker is the composition root for runtime objects that execute in the emulation thread.

It owns and initializes:

- `C64Machine`
- `FoundryControl`
- `GeoRAM`
- `C64IODeviceSystem`
- `IECDeviceFactory`
- `IECSystem`
- `EmulationScheduler`

The worker processes emulator, C64 I/O-device and IEC requests through one FIFO request queue. Device configuration and lifecycle changes therefore execute in the emulation thread.

The worker does not independently clock the IEC system.

## C64 machine and I/O devices

`C64Machine` owns the C64 hardware, `C64Bus` and `C64IODeviceManager`.

`FoundryControl` and `GeoRAM` are concrete device instances owned by the worker. They are registered with the machine only when enabled through the I/O-device request path.

`C64IODeviceSystem` coordinates configuration, activation, restoration and typed requests. It keeps non-owning pointers to the machine and concrete devices.

The I/O manager keeps non-owning references to registered devices and dispatches memory-mapped reads and writes. It validates complete address sets before registration. A successful registration or deregistration causes `C64Machine` to soft-reset when powered on; changes while powered off take effect during the next power-on initialization.

GeoRAM size changes are applied on the emulation thread. A changed size reallocates and clears the GeoRAM memory and soft-resets the C64 if it is powered on.

## `IECSystem`

`IECSystem` is the central IEC runtime facade.

It owns:

- `IECBus`
- One central `IECProtocol`
- `IECDeviceManager`

It references the C64 machine and `IECDeviceFactory`.

`IECSystem` coordinates protocol processing, generic device routing, configured device lifecycle, reset, event collection and IEC requests.

## `IECDeviceFactory`

The factory is owned by the worker. It creates and owns concrete IEC devices and any shared backend resources required by them.

- Device creation and destruction occur in the emulation thread.
- The factory does not perform IEC protocol routing.
- Devices are unregistered from the manager before the factory destroys them.
- The factory does not participate in the normal per-cycle protocol path.

The Foundry Drive is one factory-owned IEC device. Its internal `IECFoundryDisk` objects are owned by the drive and are not registered with the manager.

## `EmulationScheduler`

The scheduler references the machine and IEC system.

For each emulated cycle, `clock()` advances:

1. `C64Machine::clock()`
2. `IECSystem::clock()`

`runCycles()` repeatedly invokes `clock()`. The worker does not call `IECSystem::clock()` separately.

## Request and event flow

- External callers submit `EmulatorRequest`, `C64IODeviceRequest` or `IECRequest` objects through `EmulatorController`.
- The controller forwards requests to the worker.
- The worker processes requests in the emulation thread and delegates them to the relevant runtime subsystem.
- The worker forwards state changes, I/O activity and IEC events through controller-facing signals.
- The GUI does not receive live pointers to worker-owned runtime objects.

C64 I/O device requests use device identifiers and typed configurations. IEC device requests use the generic IEC request/response interface and configured `DeviceId` values.

## Reset and shutdown

`C64Machine` owns C64 hardware reset behavior. The worker coordinates machine and IEC resets for power-on and explicit reset requests.

Registration and deregistration of C64 I/O devices trigger a machine soft reset only after a successful change and only while powered on. Rejected registrations and idempotent activation requests do not cause a reset.

`EmulatorWorker` stops the machine before destroying runtime objects. Destruction follows the dependency order required by non-owning references: scheduler, IEC system, IEC factory, I/O system, machine, then worker-owned C64 I/O device instances.

## Thread affinity and performance

- Runtime objects are created, configured and destroyed in the emulation thread.
- GUI requests cross the thread boundary through the controller/worker request path.
- No GUI widget or GUI-owned object is accessed directly from the worker.
- No device creation, destruction or registration occurs in the normal emulation-cycle path.
- Avoid dynamic list reconstruction, unnecessary allocations, copies and verbose logging in cycle-sensitive paths.
- Use direct calls for synchronous internal work; do not introduce per-cycle signal/slot traffic.
