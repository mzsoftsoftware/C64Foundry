# Work Package: C64 I/O System

**Status:** Planned  
**Priority:** High  
**Dependencies:** None

## 1. Goal

Introduce a central I/O device management system for external C64 hardware expansions.

The system must allow multiple independent devices to register their I/O address mappings and handle their own read and write accesses.

The following devices are planned to use this system:

- FoundryControl
- GeoRAM / NeoRAM
- REU

All three must be usable simultaneously.

## 2. Fundamental Rules

The following rules are mandatory:

1. Every external I/O device must register with the central I/O system before it can be accessed.
2. Registration must include all addresses decoded by the device.
3. Address mirroring must be included in the registration.
4. Address conflicts between registered devices are not allowed.
5. A registration that would create an address conflict is rejected.
6. A successful registration always triggers a C64 reset.
7. A successful deregistration always triggers a C64 reset.
8. A rejected registration does not change the current configuration and does not trigger a reset.

There is no priority system and no bus collision handling between registered devices. Such conflicts are prevented by the registration system.

## 3. Address Registration

A device must provide its complete address decoding when registering.

This includes:

- Individual register addresses.
- Continuous address ranges.
- Address aliases.
- Mirrored addresses.
- Partially decoded address ranges.

The registration system must check the complete decoded address set against all existing registrations.

A device may internally map multiple addresses to the same register. This is permitted as long as those addresses are registered.

The registration must be atomic: either all addresses are accepted or none are registered.

## 4. Device Interface

Each external I/O device must implement a common interface.

The interface must support:

- Device identification.
- Registration and deregistration.
- I/O read access.
- I/O write access.
- Reset handling.

The exact interface and ownership model must be determined after inspecting the existing C64 memory and I/O implementation.

The interface must remain independent of `IECDevice`.

## 5. Reset Behaviour

A successful registration or deregistration triggers a C64 reset.

The reset must ensure that the new I/O configuration is active and that no stale CPU, memory or device state remains.

The implementation must use the existing reset architecture wherever possible.

Registration and deregistration must not happen from the normal emulation access path.

## 6. Performance

I/O access is part of the emulation hot path.

Therefore:

- No dynamic memory allocation during normal reads or writes.
- No container rebuilding during normal reads or writes.
- No Qt signal processing in the access path.
- No unnecessary virtual or indirect calls beyond what the architecture requires.
- Registration and address lookup structures must be prepared outside the hot path.

The implementation must preserve existing C64 I/O performance as much as reasonably possible.

## 7. Initial Address Planning

The following addresses are reserved for the planned expansions:

| Device | Address range | Purpose |
|---|---|---|
| GeoRAM / NeoRAM | `$DE00–$DEFF` | 256-byte memory window |
| REU | `$DF00–$DF0A` | REU registers |
| FoundryControl | `$DF10–$DF1F` | FoundryControl registers |
| GeoRAM / NeoRAM | `$DF80–$DFFF` | Control register decoding |

The exact GeoRAM/NeoRAM and REU decoding, including all hardware-specific mirrors, must be verified before implementation.

The registration system must be able to represent the complete decoding without requiring the device to claim unrelated addresses.

## 8. Scope

Included:

- Central I/O device management.
- Device registration and deregistration.
- Complete address decoding.
- Conflict detection.
- Reset on successful configuration changes.
- Read and write dispatch.
- Integration with the existing C64 memory architecture.

Not included:

- FoundryControl functionality.
- GeoRAM implementation.
- REU implementation.
- IEC device management.
- A general-purpose hardware plugin framework.

## 9. Implementation Steps

1. Inspect the existing C64 memory and I/O access architecture.
2. Identify the existing reset mechanism and safe points for registration changes.
3. Define the I/O device interface.
4. Define the address decoding representation.
5. Implement atomic registration and conflict detection.
6. Implement deregistration.
7. Integrate read and write dispatch.
8. Verify that existing C64 I/O behaviour remains unchanged.
9. Verify reset behaviour after registration and deregistration.

## 10. Acceptance Criteria

- Multiple I/O devices can be registered simultaneously.
- Complete address mappings, including mirrors, are checked.
- Conflicting registrations are rejected.
- Failed registration leaves the existing configuration unchanged.
- Successful registration triggers exactly one reset.
- Successful deregistration triggers exactly one reset.
- Existing C64 I/O functionality remains unchanged.
- Normal I/O accesses do not allocate memory.
- The system is ready for FoundryControl, GeoRAM and REU.

