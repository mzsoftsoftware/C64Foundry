# Work Package: IECSystem

**Status:** Completed  
**Purpose:** Historical record of the central IEC runtime implementation  
**Current architecture:** [IEC Subsystem Architecture](../architecture/IEC.md)  
**Runtime and threading:** [Emulator Runtime](../architecture/EMULATION.md)

## Result

This work package introduced `IECSystem` as the central IEC runtime boundary.

The worker creates and owns the runtime components. `IECSystem` owns its internal IEC infrastructure:

- `IECBus`
- One central `IECProtocol`
- `IECDeviceManager`

The worker separately owns `IECDeviceFactory`. The factory creates and owns concrete IEC devices.

`IECSystem` does not own the factory or concrete devices.

## Runtime integration

The worker construction order is:

1. `C64Machine`
2. `IECDeviceFactory`
3. `IECSystem`
4. `EmulationScheduler`

Destruction is in reverse order:

1. `EmulationScheduler`
2. `IECSystem`
3. `IECDeviceFactory`
4. `C64Machine`

The scheduler receives `C64Machine*` and `IECSystem*`. Its `clock()` advances the machine and then the IEC system exactly once per cycle.

The worker does not independently clock the IEC system.

## Responsibilities

`IECSystem` is responsible for:

- Central IEC infrastructure and internal connections.
- Coordinating protocol events and device responses.
- Managing configured device registration and removal.
- Coordinating reset.
- Collecting generic system and device events.
- Processing generic system and device requests.

`IECDeviceFactory` creates and owns concrete devices.

`IECDeviceManager` is a generic, non-owning registry and router. It does not create, own or destroy devices.

## Device model

The agreed device model is:

- `IECFoundryDrive` is one generic `IECDevice`.
- A drive may reserve multiple IEC addresses.
- The drive owns its internal `IECFoundryDisk` objects.
- `IECFoundryDisk` is not an `IECDevice` and has no IEC address.
- The drive maps an addressed IEC number to its corresponding disk slot.

The current details of drive and disk behavior are maintained in the [IEC architecture document](../architecture/IEC.md).

## Historical scope

The original work package covered:

- Centralizing bus, protocol and manager ownership in `IECSystem`.
- Moving IEC runtime composition into the worker.
- Using one scheduler-controlled IEC clock path.
- Keeping concrete device ownership in the factory.
- Forwarding generic device events to the worker.

These architectural goals are implemented and integrated.

This document is retained as a concise implementation record. It is not an API specification or a list of remaining tasks.

