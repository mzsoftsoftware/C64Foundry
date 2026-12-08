# C64Foundry

C64Foundry is a Qt 6 / C++ Commodore 64 emulator for Linux. The long-term goal is an integrated C64 development environment, but the current priority is reliable execution of real C64 software and improving hardware compatibility from reproducible findings.

The application combines emulated C64 hardware, a threaded execution environment, host input/output, configurable peripherals and a Qt-based user interface.

## Current implementation

The repository currently includes:

- MOS 6510 CPU emulation with documented and numerous undocumented NMOS 6502 instructions.
- C64 memory mapping with RAM, BASIC/KERNAL/character ROM and Color RAM.
- Initial VIC-II implementation with raster timing, video memory access and frame output.
- CIA1/CIA2 implementation with ports, timers, TOD, interrupts and serial-port functionality.
- Physical and virtual keyboard input.
- Threaded emulator runtime with a central emulation scheduler.
- Persistent application, machine, ROM-set, keyboard, IEC and I/O-device configuration.
- Generic IEC bus, protocol, device factory and device-management architecture.
- ASCII printer device.
- D64-based Foundry Drive with file, directory, sector and DOS operations.
- Central C64 I/O-device registration with conflict detection and reset handling.
- FoundryControl speed register.
- Configurable GeoRAM with 512 KB, 1 MB, 2 MB and 4 MB sizes.
- Dockable Qt Widgets interface for emulator control, video, keyboard, IEC devices and C64 I/O devices.

C64Foundry is under active development. It is not a complete or cycle-exact Commodore 64 emulator. In particular, SID audio and several VIC-II/CIA compatibility details remain incomplete.

## Foundry Drive

The Foundry Drive provides a practical D64-based disk-drive implementation through the C64 IEC interface.

The implemented scope includes:

- D64 image insertion, ejection, validation and persistence.
- Sector reading and writing.
- Directory generation and directory-chain expansion.
- BAM allocation and release.
- PRG file loading, saving and replacement.
- File deletion, rename and copy.
- Disk formatting and validation.
- DOS status and error-channel handling.
- Block and buffer operations.
- Wildcard filename matching using `*` and `?` where supported.

The target is standard D64 and the agreed DOS functionality. Physical 1541 CPU/VIA emulation, GCR formats, rotational timing and copy protection are outside the current target.

## Expansion devices

**FoundryControl** currently provides the directly readable/writable speed register, including WARP mode. Its command-register interface is reserved for later extensions; command execution is not implemented.

**GeoRAM** supports 512 KB, 1 MB, 2 MB and 4 MB configurations. It can be enabled and configured through the I/O device dock. Changing its size clears the expansion memory and resets the running C64.

The REU is intentionally deferred until a concrete software requirement exists.

## Tests

The repository contains Qt Test targets for the MOS6510, MOS6526, C64 bus, C64 memory, C64 machine, VIC-II and IEC bus. The MOS6510 target includes instruction-level tests and the active Klaus Dormann functional test.

Seddon and Blargg test harnesses are present in the source tree but are currently disabled in the MOS6510 test runner. These CPU-focused tests do not replace validation with complete C64 programs.

## Platform

The currently supported host environment is Linux with Wayland. Other platforms may be added later.

## Documentation

- [Documentation overview](docs/README.md)
- [Architecture overview](docs/architecture/ARCHITECTURE.md)
- [IEC subsystem architecture](docs/architecture/IEC.md)
- [Emulator runtime and threading](docs/architecture/EMULATION.md)
- [Development workflow](docs/DEVELOPMENT.md)
- [Roadmap](ROADMAP.md)
- [TODO list](TODO.md)

## Project goal

The longer-term goal is to provide an integrated C64 development workflow:

**Edit → Build → Run → Inspect → Debug**

Development is incremental. The repository is the source of truth for the current implementation; planned and deferred functionality is identified separately in the documentation.
