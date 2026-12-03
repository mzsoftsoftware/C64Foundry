# C64Foundry

C64Foundry is a Qt 6 / C++ Commodore 64 emulator for Linux. The project aims to provide a practical environment for running C64 software and, over time, developing and debugging it.

The application combines emulated C64 hardware, host input and output, configurable peripherals and a Qt-based user interface.

## Current status

C64Foundry is under active development. It is not yet a complete or cycle-exact Commodore 64 emulator.

Implemented foundations include:

- MOS 6510 CPU emulation and C64 memory handling.
- Initial CIA and VIC-II implementations.
- Physical and virtual keyboard input.
- A threaded emulator runtime and dockable Qt interface.
- Persistent application and machine configuration.
- A generic IEC device architecture.
- An ASCII printer device.
- A D64-based Foundry Drive with directory and file operations.

### Foundry Drive

The Foundry Drive provides a practical D64-based disk drive implementation through the C64 IEC interface.

The implemented functionality includes:

- D64 image insertion, ejection and persistence.
- Disk validation and formatting.
- Directory loading and PRG file loading.
- File saving and replacement.
- DOS status and error reporting.
- BAM and directory management, including directory expansion.
- Sector read and write operations.
- The implemented DOS commands, including `SCRATCH`, `RENAME`, `NEW` and `COPY`.
- Wildcard filename matching for supported operations.

The target is standard D64 and DOS functionality. Emulation of the physical 1541 CPU, VIA chips, GCR encoding, rotational timing and copy protection is not part of this target.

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

## Development

C64Foundry is developed incrementally. Architecture and implementation decisions are documented before larger changes are made. The repository is the source of truth for the current implementation.

See [Development Workflow](docs/DEVELOPMENT.md) for the collaboration model, coding conventions and implementation process.

## Project goals

The longer-term goal is to evolve C64Foundry into an integrated C64 development environment:

**Edit → Build → Run → Inspect → Debug**

The emulator core, hardware compatibility and development tools will be extended according to concrete software requirements and implementation priorities.

