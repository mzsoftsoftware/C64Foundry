# Work Package: C64 I/O System

**Status:** Completed  
**Result:** Implemented and integrated  
**Current architecture:** [C64Foundry Architecture](../architecture/ARCHITECTURE.md)  
**Runtime and threading:** [Emulator Runtime](../architecture/EMULATION.md)

## Result

The central C64 I/O-device system is implemented and integrated with `C64Machine`, `C64Bus`, `EmulatorWorker`, `EmulatorController` and the GUI.

The system is separate from the IEC device architecture.

## Implemented responsibilities

- `C64IODevice` defines the common memory-mapped expansion-device interface.
- `C64IODeviceManager` registers complete address sets, performs atomic conflict checking and routes reads/writes.
- `C64Machine` owns the manager and applies reset behavior after successful registration changes.
- `C64IODeviceSystem` manages cloned configurations, activation, restoration and typed requests.
- `EmulatorWorker` owns the concrete device instances and processes requests in the emulation thread.
- `EmulatorController` provides the GUI-facing request and event boundary.
- `IODeviceManagerWidget` presents configured devices and activity state.

## Registration rules

1. Every device supplies all addresses it decodes, including mirrored addresses.
2. Every address must be in the expansion range `$DE00–$DFFF`.
3. Invalid, duplicate or conflicting addresses reject the entire registration.
4. Registration is atomic; a rejected registration changes no mapping.
5. Successful registration and deregistration trigger a soft reset while the C64 is powered on.
6. While powered off, a successful configuration change does not reset the machine; enabled devices are initialized on the next power-on.
7. Idempotent enable/disable requests do not cause an additional reset.

There is no bus-priority or collision-resolution mechanism. Conflicts are rejected before a device becomes active.

## Integrated devices

| Device | Address range | Current state |
|---|---|---|
| FoundryControl | `$DF10–$DF1F` | Integrated; speed register functional |
| GeoRAM | `$DE00–$DEFF`, `$DF80–$DFFF` | Integrated; 512 KB–4 MB |

The proposed REU register area `$DF00–$DF0A` is not currently registered by an REU device. REU implementation is deferred.

FoundryControl and GeoRAM can be enabled simultaneously. Both are disabled by default and are activated through the GUI.

## Performance

Address lookup uses a prepared address table. Device registration, configuration, object creation and destruction stay outside the normal I/O access path. Activity flags are collected and forwarded to the GUI outside the per-access dispatch.

This document is a concise completion record. Current implementation details belong in the source and architecture documents.
