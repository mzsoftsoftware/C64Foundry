# Work Package: FoundryControl

**Status:** Planned  
**Priority:** High  
**Dependencies:** C64 I/O System

## 1. Goal

Implement a Foundry-specific C64 I/O device that allows C64 programs to interact with the emulator and selected host functionality.

FoundryControl is an interface between a running C64 program and the outside world.

It is not a debugger and not a general-purpose GUI control interface.

## 2. I/O Address Range

FoundryControl uses:

`$DF10–$DF1F`

The complete address range is reserved for FoundryControl.

## 3. Speed Register

The speed register is directly readable and writable.

Writing a value changes the emulator speed. Reading the register returns the currently selected value.

| Value | Speed |
|---|---:|
| `$01` | 0.5× |
| `$02` | 1× |
| `$03` | 2× |
| `$04` | 3× |
| `$05` | 4× |
| `$06` | 5× |
| `$07` | 6× |
| `$08` | 7× |
| `$09` | 8× |
| `$0A` | 9× |
| `$0B` | 10× |
| `$0C` | 11× |
| `$0D` | 12× |
| `$0E` | 13× |
| `$0F` | WARP |

All values from `$01` through `$0F` are assigned.

`$0F` means unlimited emulation speed, limited only by available host performance.

Invalid values must be handled deterministically and must not leave the emulator in an undefined state.

The upper nibble remains reserved for future extensions.

## 4. Command Interface

Functions other than direct speed control use a common command interface.

The protocol follows this sequence:

1. Write all command parameters into the parameter registers.
2. Write the command ID into the command register.
3. The command is started by writing the command register.
4. Read the status register until the command has completed.
5. Read the result registers.

The interface must support multiple parameter bytes and multiple result bytes.

The exact register allocation and bit definitions must be documented before implementation.

## 5. Status

The command interface must distinguish at least:

- Ready
- Busy
- Done
- Error

Unknown commands and invalid parameters must produce a defined error result.

The result buffer must contain the response associated with the completed command.

## 6. Device Identification and Version

FoundryControl must provide:

- Device identification.
- Protocol version.

C64 programs must be able to determine whether FoundryControl is available and which protocol version it supports.

Existing command IDs and their meanings must never be changed incompatibly.

## 7. Commands for Version 1.0

### 7.1 Query IEC Device

The C64 program supplies an IEC address.

The response must contain:

- Whether a device exists at this address.
- The device type.
- Whether the device is active or inactive.

A device that exists but is switched off must be distinguishable from an address without a device.

A device list is not required. Programs can query the relevant IEC addresses in a loop.

The device type identifiers must be documented and remain stable.

### 7.2 Query Host Date and Time

Provide the current host date and time.

The response contains:

- Year
- Month
- Day
- Hour
- Minute
- Second

Values are transferred in binary form.

All fields must belong to the same time snapshot.

The year representation and time zone behaviour must be defined before implementation.

## 8. Future Extensions

The interface must leave room for additional commands.

Potential future functionality may include:

- Additional host information.
- Further IEC-related queries.
- Other controlled interactions with the emulator or host.

New commands must use unused command IDs and must not change existing command behaviour.

The parameter and result buffers must be large enough for reasonable future extensions.

## 9. Explicit Non-Goals

The following functions are not part of FoundryControl:

- Pause and resume.
- Debugger functionality.
- Keyboard or input control.
- Direct disk image insertion or ejection.
- Direct GUI manipulation.

Disk operations belong to FoundryDrive and may be extended through its IEC command channel 15.

## 10. Acceptance Criteria

- FoundryControl registers successfully with the C64 I/O system.
- Its complete address range is registered.
- Speed can be written and read.
- All speed values `$01–$0F` work as specified.
- WARP can be enabled and read back.
- Device identification and protocol version are readable.
- IEC device queries return existence, type and active state.
- Host date and time can be queried.
- Command status and errors work reliably.
- FoundryControl can operate alongside GeoRAM and REU.

