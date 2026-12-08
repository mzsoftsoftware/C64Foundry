# C64Foundry Architecture

## Purpose

C64Foundry is a Qt 6/C++ Commodore 64 emulator. The application combines emulated C64 hardware, an execution environment, host input/output, configurable peripherals and a Qt Widgets user interface.

This document describes the current architectural boundaries and ownership. It does not imply that every C64 hardware feature is complete.

## Main areas

| Area | Responsibility |
|---|---|
| `C64` | Emulated C64 hardware, memory, CPU, IEC and C64 I/O-device interfaces |
| `Emulator` | Worker thread, execution scheduling, request routing and runtime coordination |
| `Input` | Host and virtual keyboard input |
| `Output` | Host-side video output and presentation |
| `Gui` | Qt Widgets user interface and user interaction |
| `Configuration` | Persistent application and machine configuration |
| `App` | Application startup and top-level GUI composition |
| `Resources` | Embedded resources such as ROMs and licenses |
| `Tests` | Qt Test targets for core components and CPU behavior |

The exact source-directory structure is defined by the repository.

## Layering principles

1. The GUI expresses user intent and presents state. It does not directly create or manipulate objects that belong to the emulation thread.
2. `EmulatorController` is the GUI-facing control boundary for the emulator worker and its thread.
3. `EmulatorWorker` owns and coordinates runtime components that belong to the emulation thread.
4. Hardware and peripheral subsystems expose narrow interfaces and do not depend on GUI classes.
5. Ownership must be explicit. A component that merely references another component must not destroy it.
6. Registration, configuration and object creation belong to setup or controlled reconfiguration paths, not to the per-cycle hot path.
7. The emulation hot path uses direct calls and compact data structures. Avoid unnecessary allocations, copies, container reconstruction, logging and cross-thread signaling in cycle-sensitive code.

## Runtime ownership

`EmulatorController` owns/manages the worker and its `QThread`. It forwards requests and exposes worker notifications to the GUI.

`EmulatorWorker` is the runtime composition root. It owns:

- `C64Machine`
- `FoundryControl` and `GeoRAM` device instances
- `C64IODeviceSystem`
- `IECDeviceFactory`
- `IECSystem`
- `EmulationScheduler`

`C64Machine` owns its C64 hardware objects, `C64Bus` and `C64IODeviceManager`. The I/O manager stores non-owning references to registered C64 I/O devices. `C64IODeviceSystem` coordinates device configurations and activation; it does not own the device instances.

`IECDeviceFactory` owns concrete IEC devices. `IECSystem` owns the central IEC infrastructure: `IECBus`, one `IECProtocol` and `IECDeviceManager`. The IEC manager stores non-owning references to factory-owned devices.

The scheduler references the machine and IEC system and advances both through one clock path.

## Ownership versus coordination

Keep these concepts separate:

- **Ownership:** determines which component destroys an object.
- **Registration:** makes an object available through a defined address or device interface.
- **Coordination:** determines when work is performed and in what order.
- **Lookup/dispatch:** routes an access or event to the relevant object.

The C64 I/O system and IEC subsystem are separate systems. C64 I/O expansions are addressed through the C64 memory-mapped I/O area. IEC peripherals communicate over the IEC bus.

## C64 I/O devices

`C64IODevice` is the common interface for memory-mapped expansion devices.

- Each device supplies its complete decoded address set.
- Registration is atomic and rejects invalid, duplicate or conflicting addresses.
- Successful registration or deregistration triggers a soft reset while the machine is powered on.
- A rejected registration leaves the existing mappings unchanged.
- Device activation and configuration changes are processed on the emulation thread through typed requests.
- The GUI does not hold direct pointers to runtime device instances.

The currently integrated devices are FoundryControl and GeoRAM. Both are independently configurable and may be active simultaneously.

## IEC devices

The IEC subsystem uses a separate device interface and factory:

- `IECDeviceFactory` creates and owns concrete IEC devices.
- `IECDeviceManager` registers non-owning device references under IEC addresses.
- `IECSystem` coordinates the bus, protocol, manager, requests and events.
- `IECFoundryDrive` owns its internal disk objects.

See [IEC subsystem architecture](IEC.md) for the detailed responsibilities.

## Performance

Correctness and clear ownership come first, but runtime design must avoid avoidable overhead:

- Do not allocate memory in the normal emulation-cycle path unless required by the operation.
- Do not rebuild device lists or address maps during normal operation.
- Prefer fixed-size/direct lookup structures when the domain is small and bounded.
- Avoid Qt signal/slot dispatch for synchronous internal operations that happen on every emulation cycle.
- Keep logging out of timing-sensitive paths or make it explicitly controllable.
- Measure before applying low-level optimizations; retain readable code where performance is not affected.
