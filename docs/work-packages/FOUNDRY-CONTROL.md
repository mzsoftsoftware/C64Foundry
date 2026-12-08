# Work Package: FoundryControl

**Status:** Completed for the currently agreed scope  
**Deferred:** Command execution  
**Address range:** `$DF10–$DF1F`  
**Current architecture:** [C64 I/O System](C64-IO-SYSTEM.md)

## Implemented scope

FoundryControl is a Foundry-specific memory-mapped C64 I/O device. It is owned by `EmulatorWorker` and is registered only when enabled through the I/O-device GUI.

The directly readable/writable speed register at `$DF10` is functional. It supports:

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

Writes with values outside `$01–$0F` are ignored by the device. Changes made by a C64 program are detected by the worker and reflected in the emulator speed state and GUI.

## Register allocation

| Address | Function | Current behavior |
|---|---|---|
| `$DF10` | Speed | Functional read/write |
| `$DF11` | Command | Stores the last written value; does not execute commands |
| `$DF12` | Status | Reset state is READY; no command engine |
| `$DF13–$DF17` | Parameters | Passive storage |
| `$DF18–$DF1F` | Results | Readable storage; writes ignored |

The command/status/parameter/result register allocation is a compatibility reservation, not an implemented command protocol.

## Reserved command IDs

The following IDs remain reserved for a future command implementation:

| ID | Intended command |
|---|---|
| `$00` | Device identification and protocol version |
| `$01` | Query IEC device by address |
| `$02` | Query host date and time |

Command execution, BUSY/DONE/ERROR transitions and result generation are intentionally deferred. Existing IDs and meanings must remain stable if the protocol is implemented later.

## Non-goals

- Pause/resume or debugger control.
- Keyboard/input control.
- Direct disk image insertion or ejection.
- Direct GUI manipulation.
- IEC command execution inside FoundryControl; disk operations remain the responsibility of FoundryDrive.

This work package is complete for the currently agreed speed-control scope. The deferred command interface is not a blocker for current emulator development.
