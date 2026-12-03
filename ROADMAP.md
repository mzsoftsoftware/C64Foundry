# Roadmap — C64Foundry

C64Foundry is a Qt 6 / C++ Commodore 64 emulator with the long-term goal of becoming an integrated C64 development environment.

This roadmap describes the larger development direction. It is not a release schedule. Priorities may change when concrete software requirements or implementation findings justify it.

## Current foundation

The repository provides the following integrated foundations:

- MOS 6510 CPU execution and C64 memory handling.
- Initial CIA and VIC-II implementations.
- Physical and virtual keyboard input.
- Threaded emulator runtime and Qt-based user interface.
- Persistent application and machine configuration.
- Generic IEC bus, protocol and device architecture.
- ASCII printer device.
- D64-based Foundry Drive with file, directory, sector and DOS operations.

The Foundry Drive and Disk implementation is complete for the currently agreed D64 and DOS command scope. Physical 1541 hardware emulation is not part of that scope.

See [README.md](README.md) for the project overview and [TODO.md](TODO.md) for concrete open work.

## Priority 1 — Validate the emulator with real C64 software

The next important step is to use representative C64 programs and test cases to establish which parts of the machine are sufficiently compatible for practical use.

Focus:

- Load and run real C64 programs reliably.
- Build a small collection of representative test programs.
- Verify keyboard input and normal program execution.
- Identify compatibility problems in the CPU, memory mapping and existing hardware implementations.
- Fix concrete issues found through these programs.

The goal is reliable execution of real software, not merely the presence of hardware classes or registers.

## Priority 2 — Memory expansions

Memory expansions are important for the programs and workflows targeted by the project.

Planned:

- Define a reusable expansion-device interface.
- Implement GeoRAM.
- Implement REU registers, memory transfers and DMA interaction.
- Add persistent configuration for supported expansions.
- Provide appropriate UI configuration.

GeoRAM and REU should be treated as concrete compatibility features rather than speculative hardware additions.

## Priority 3 — C64 hardware compatibility

Continue improving the emulated C64 hardware based on observed software requirements.

### VIC-II

- Complete bitmap and multicolor display modes.
- Improve sprite rendering and behavior.
- Refine raster timing, scrolling and border behavior.
- Improve memory-fetch contention and badline handling.
- Verify PAL timing and relevant raster behavior.

### CIA

- Complete Timer A and Timer B behavior.
- Implement TOD clock and alarm behavior.
- Improve serial shift register behavior.
- Complete interrupt and port integration.

### CPU and memory

- Fix compatibility issues found by real programs.
- Verify memory banking and I/O visibility.
- Improve timing-sensitive behavior where required.

## Priority 4 — Additional devices and audio

Potential extensions:

- SID audio synthesis and host audio output.
- Additional IEC devices where they serve a concrete use case.
- Further peripheral support based on actual software requirements.

Audio is intentionally lower priority than reliable program execution, memory expansions and core hardware compatibility.

## Priority 5 — Development tools

The long-term goal is to provide a useful development workflow around the emulator.

Planned:

- Synchronized machine-state access.
- Safe memory and CPU-register inspection.
- Controlled pause, resume and stepping.
- Breakpoints and conditional execution.
- Memory, register and disassembly views.
- Symbol and address mapping support.
- Program loading and execution-control interfaces.

## Priority 6 — Integrated development environment

Build on the emulator and development interfaces to provide:

- Project and workspace management.
- Source editor and file navigation.
- Assembler/compiler integration.
- Build diagnostics and PRG generation.
- One-step build and run.
- Symbol-aware and source-level debugging.

The intended workflow is:

**Edit → Build → Run → Inspect → Debug**

## Later — Physical drive compatibility

The current Foundry Drive is a D64-based DOS implementation. It is not a cycle-exact physical 1541 emulator.

Only consider physical drive extensions if concrete software requirements justify them.

Potential extensions:

- G64 and/or P64 image support.
- GCR encoding and decoding.
- Track and half-track representation.
- Drive CPU, RAM and ROM emulation.
- Drive-side VIA behavior.
- Rotational timing and synchronization.
- Copy protection and non-standard disk layouts.
- Fastloaders and software that directly accesses drive hardware.

These features are not prerequisites for the current D64/DOS target.

## Platform and distribution

The currently supported host environment is Linux Wayland.

Future work may include:

- Additional host platforms where maintainable.
- Improved packaging and release automation.
- Configuration and device-management improvements.
- Localization and end-user documentation.

## Guiding principles

1. Validate functionality with real C64 software.
2. Prioritize concrete compatibility requirements.
3. Keep hardware, emulator runtime, devices and GUI responsibilities separate.
4. Do not implement physical hardware merely to imitate a high-level interface that already works.
5. Distinguish implemented behavior from partial or planned functionality.
6. Prefer coherent, buildable implementation steps.
7. Avoid speculative deadlines and unnecessary features.

