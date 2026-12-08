# Roadmap — C64Foundry

C64Foundry is a Qt 6 / C++ Commodore 64 emulator for Linux. Its long-term goal is an integrated C64 development environment.

This roadmap describes the larger development direction, not a release schedule. Priorities may change when concrete software requirements or implementation findings justify them.

## Current foundation

The repository currently provides:

- MOS 6510 CPU emulation and C64 memory mapping.
- Initial VIC-II and CIA1/CIA2 implementations.
- Physical and virtual keyboard input.
- Threaded emulator runtime and central emulation scheduler.
- Persistent application and machine configuration.
- Generic IEC bus, protocol, device factory and device-management architecture.
- ASCII printer and D64-based Foundry Drive.
- Central C64 I/O-device registration and configuration.
- FoundryControl speed register.
- GeoRAM with 512 KB, 1 MB, 2 MB and 4 MB configurations.
- Dockable Qt Widgets interface for emulator and peripheral control.
- Qt Test targets for core components and CPU instruction behavior.

The emulator is not yet a complete or cycle-exact C64 implementation. SID audio is not implemented, and VIC-II/CIA compatibility is incomplete.

## Priority 1 — Validate with real C64 software

This is the next development focus.

- Establish a small, maintained collection of representative C64 programs.
- Verify reliable PRG loading and execution.
- Exercise BASIC, machine-language programs and keyboard input.
- Exercise IEC loading and saving with the Foundry Drive.
- Compare observable behavior with VICE or real hardware where practical.
- Record reproducible compatibility findings.
- Fix concrete CPU, memory-mapping, VIC-II, CIA or peripheral issues revealed by the programs.

Existing CPU instruction tests are useful but do not establish whole-machine software compatibility.

See [C64 software validation work package](docs/work-packages/C64-SOFTWARE-VALIDATION.md).

## Priority 2 — C64 hardware compatibility

Improve existing hardware implementations based on test-program findings.

### VIC-II

- Complete bitmap display modes.
- Implement multicolor bitmap mode.
- Complete extended-background and multicolor text modes.
- Complete sprite rendering, data fetch, expansion, multicolor, priority and collisions.
- Refine raster timing, scrolling, borders and badline behavior.
- Verify PAL timing against representative software.

### CIA

- Verify Timer A and Timer B behavior and edge cases.
- Complete TOD clock and alarm behavior.
- Improve serial shift-register behavior.
- Complete interrupt and port integration.

### CPU and memory

- Fix compatibility issues found by real programs.
- Verify memory banking and I/O visibility.
- Improve timing-sensitive behavior where required.

## Priority 3 — Memory expansions

- **GeoRAM: implemented.** Supports 512 KB, 1 MB, 2 MB and 4 MB, including configuration and GUI activation.
- **REU: deferred.** Revisit when a concrete program or user workflow requires it. No implementation size or DMA design is currently committed.

## Priority 4 — Additional devices and audio

Potential extensions:

- SID audio synthesis and host audio output.
- Additional IEC devices where they serve a concrete use case.
- Further peripheral support based on actual software requirements.

Audio remains lower priority than reliable program execution and core hardware compatibility.

## Priority 5 — Development tools

The long-term development workflow may include:

- Synchronized machine-state access.
- Safe memory and CPU-register inspection.
- Controlled pause, resume and instruction stepping.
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

The current Foundry Drive is a D64-based DOS implementation, not a cycle-exact physical 1541 emulator.

Only consider physical drive extensions if concrete software requirements justify them. Potential extensions include G64/P64 images, GCR encoding, track and half-track representation, drive CPU/VIA emulation, rotational timing, copy protection and non-standard disk layouts.

These features are not prerequisites for the current D64/DOS target.

## Platform and distribution

The currently supported host environment is Linux Wayland.

Future work may include additional host platforms, improved packaging, release automation, localization and end-user documentation.

## Guiding principles

1. Validate functionality with real C64 software.
2. Prioritize concrete compatibility requirements.
3. Keep hardware, emulator runtime, devices and GUI responsibilities separate.
4. Distinguish implemented behavior from partial and planned functionality.
5. Do not implement physical hardware merely to imitate a high-level interface that already works.
6. Prefer coherent, buildable implementation steps.
7. Avoid speculative deadlines and unnecessary features.
