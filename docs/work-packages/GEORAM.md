# Work Package: GeoRAM / NeoRAM

**Status:** Planned  
**Priority:** High  
**Dependencies:** C64 I/O System

## 1. Goal

Implement a GeoRAM-compatible memory expansion for C64Foundry.

The implementation must support multiple memory sizes and the hardware-specific I/O decoding.

## 2. Supported Sizes

The following configurations are required:

- 512 KB
- 1 MB
- 2 MB
- 4 MB

The selected size must be configurable.

## 3. Address Mapping

The initial address planning is:

| Address | Purpose |
|---|---|
| `$DE00–$DEFF` | 256-byte memory window |
| `$DF80–$DFFF` | Control register decoding |

The exact decoding must be verified against the selected GeoRAM/NeoRAM hardware compatibility target.

All address mirrors and partially decoded addresses must be included in the I/O registration.

The device must not register only the nominal register addresses if the real hardware responds to a larger address range.

## 4. Memory Behaviour

The implementation must provide:

- A 256-byte memory window.
- Page selection.
- Bank selection.
- Correct memory addressing for all supported sizes.
- Correct read and write behaviour.
- Hardware-compatible register behaviour.

The exact bit layout for page and bank selection must be documented before implementation.

## 5. Configuration

The user must be able to select one of the supported memory sizes.

Changing the configured size must follow the C64 I/O device registration and reset rules.

The selected size must be reflected consistently in the available memory and register decoding.

## 6. Compatibility

The implementation must define a clear compatibility target.

GeoRAM and NeoRAM variants must not be mixed without documenting their differences.

The selected behaviour must be checked against hardware documentation and established emulator implementations.

## 7. Simultaneous Operation

GeoRAM must be usable at the same time as:

- FoundryControl
- REU

GeoRAM must register its complete decoded address set with the central C64 I/O system.

If registration fails because of an address conflict, the device must not become partially active.

## 8. Non-Goals

- REU functionality.
- IEC functionality.
- FoundryControl functionality.
- General-purpose memory expansion framework.

## 9. Acceptance Criteria

- All four memory sizes are supported.
- Page and bank selection work correctly.
- Register mirrors match the selected compatibility target.
- Memory reads and writes work correctly.
- Configuration changes follow the registration and reset rules.
- GeoRAM can operate simultaneously with FoundryControl and REU.

