# Work Package: REU

**Status:** Planned  
**Priority:** High  
**Dependencies:** C64 I/O System

## 1. Goal

Implement a Commodore 64 RAM Expansion Unit (REU) compatible with established C64 hardware behaviour.

The REU must support up to 16 MB of expansion memory.

## 2. Supported Memory

Maximum memory size:

- 16 MB

The available configuration sizes must be defined before implementation.

## 3. Register Mapping

The initial register mapping is:

| Address | Register |
|---|---|
| `$DF00` | Status |
| `$DF01` | Command |
| `$DF02–$DF03` | C64 address |
| `$DF04–$DF06` | REU address |
| `$DF07–$DF08` | Transfer length |
| `$DF09` | Interrupt mask |
| `$DF0A` | Address control |

The exact register decoding, including hardware-specific mirrors, must be verified against the selected REU compatibility target.

All decoded addresses must be registered with the central C64 I/O system.

## 4. Required Functionality

- REU memory access.
- C64 address registers.
- REU address registers.
- Transfer length.
- Command register.
- Status register.
- Interrupt mask.
- Address control.
- DMA transfers between C64 memory and REU memory.
- Supported transfer modes and special cases.

## 5. DMA Integration

DMA must be integrated into the existing C64 CPU and memory architecture.

The implementation must account for:

- CPU and DMA memory access.
- Correct transfer direction.
- Address incrementing.
- Transfer length handling.
- Register state after transfer.
- Interrupt and status behaviour.
- CPU synchronisation during DMA.

The implementation must preserve existing C64 memory and CPU behaviour.

## 6. Configuration

The REU memory size must be configurable up to 16 MB.

Changing the configuration must follow the C64 I/O registration and reset rules.

## 7. Simultaneous Operation

The REU must operate simultaneously with:

- FoundryControl
- GeoRAM

The REU must not automatically disable or replace another expansion.

## 8. Non-Goals

- GeoRAM functionality.
- IEC functionality.
- FoundryControl functionality.
- Physical cartridge electronics beyond the required emulation behaviour.

## 9. Acceptance Criteria

- REU memory is available in the configured size.
- Register behaviour matches the selected REU compatibility target.
- DMA transfers work in both directions.
- Transfer lengths and address updates are correct.
- Status and interrupt behaviour work correctly.
- The REU can operate simultaneously with GeoRAM and FoundryControl.
- Existing C64 functionality remains unchanged.

