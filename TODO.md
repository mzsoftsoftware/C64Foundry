# TODO — C64Foundry

This file tracks concrete implementation work that remains open. The larger project direction is documented in [ROADMAP.md](ROADMAP.md).

Status meanings:

- **Done:** Implemented and integrated for the described scope.
- **Partial:** Some functionality exists, but the intended behavior is incomplete.
- **Open:** Not implemented yet.
- **Deferred:** Intentionally postponed until a concrete requirement exists.

## Completed foundations

### Emulator runtime

- [x] **Done:** Threaded emulator runtime with `EmulatorController` and `EmulatorWorker`.
- [x] **Done:** Central `EmulationScheduler`.
- [x] **Done:** Central `IECSystem` runtime boundary.
- [x] **Done:** Separate typed request/response paths for emulator, C64 I/O devices and IEC.
- [x] **Done:** Host video output thread and controller.

### C64 hardware and input

- [x] **Done:** MOS6510 instruction/micro-operation execution architecture.
- [x] **Done:** C64 memory mapping, RAM, ROM and Color RAM.
- [x] **Done:** Initial VIC-II implementation and frame output.
- [x] **Done:** CIA1/CIA2 register, timer, TOD, port and interrupt implementation.
- [x] **Done:** Physical and virtual keyboard input architecture.
- [x] **Done:** Linux Wayland host-platform handling.

### IEC devices and Foundry Drive

- [x] **Done:** Generic IEC bus, protocol, device interface, manager and factory.
- [x] **Done:** ASCII printer device and output UI.
- [x] **Done:** Foundry Drive with configurable IEC addresses and disk slots.
- [x] **Done:** D64 image insertion, ejection, validation and persistence.
- [x] **Done:** Sector reading and writing.
- [x] **Done:** Directory generation, directory-sector chain handling and directory expansion.
- [x] **Done:** BAM allocation and release.
- [x] **Done:** PRG loading, saving, replacement and deletion.
- [x] **Done:** File rename and copy.
- [x] **Done:** Disk formatting and validation.
- [x] **Done:** DOS status and error-channel handling.
- [x] **Done:** Implemented block and buffer operations.
- [x] **Done:** Wildcard matching using `*` and `?` where supported.
- [x] **Done:** `SCRATCH`, `RENAME`, `NEW` and `COPY`.

The Foundry Drive/Disk scope is complete for the currently agreed D64 and DOS functionality. It is not a physical 1541 emulator. Dedicated tests for `IECFoundryDrive` and `IECFoundryDisk` are not part of the agreed completed scope.

### C64 I/O expansions

- [x] **Done:** Central `C64IODevice` interface and address manager.
- [x] **Done:** Atomic multi-address registration and conflict detection.
- [x] **Done:** Reset after successful registration/deregistration while powered on.
- [x] **Done:** Typed I/O-device requests and configuration persistence.
- [x] **Done:** I/O device management dock and activity LEDs.
- [x] **Done:** FoundryControl activation and speed register, including WARP.
- [x] **Done:** GeoRAM with 512 KB, 1 MB, 2 MB and 4 MB.
- [x] **Done:** GeoRAM settings dialog, including live size changes with C64 reset.

FoundryControl command execution is intentionally not implemented. Its command, status, parameter and result registers are reserved for later use.

## P1 — Real C64 software validation

- [ ] **Open:** Create and maintain a representative collection of C64 programs.
- [ ] **Open:** Define a repeatable procedure for loading and running each program.
- [ ] **Open:** Verify BASIC and machine-language program execution.
- [ ] **Open:** Verify keyboard input during normal program execution.
- [ ] **Open:** Verify IEC loading, saving and DOS behavior with representative programs.
- [ ] **Open:** Record compatibility issues with exact reproduction steps and expected/actual behavior.
- [ ] **Open:** Fix CPU, memory or peripheral problems found through these programs.

Existing CPU-focused tests remain useful, but they do not replace whole-machine software validation. The Dormann functional test is currently part of the MOS6510 test runner. Seddon and Blargg harnesses are present but disabled in that runner.

## P2 — VIC-II and CIA compatibility

### VIC-II

- [ ] **Partial:** Complete bitmap display modes.
- [ ] **Open:** Implement multicolor bitmap mode.
- [ ] **Open:** Complete extended-background and multicolor text modes.
- [ ] **Partial:** Complete sprite rendering and data fetch.
- [ ] **Open:** Implement sprite expansion, multicolor, priority and collisions.
- [ ] **Partial:** Refine raster timing, scrolling, borders and badline behavior.
- [ ] **Open:** Verify PAL timing against representative software.

### CIA

- [ ] **Partial:** Verify Timer A and Timer B behavior and edge cases.
- [ ] **Partial:** Verify TOD clock and alarm behavior.
- [ ] **Partial:** Verify serial shift-register behavior.
- [ ] **Partial:** Complete interrupt and port integration.

### CPU and memory

- [ ] **Open:** Fix compatibility issues found by real programs.
- [ ] **Open:** Verify memory banking and I/O visibility under representative software.
- [ ] **Open:** Improve timing-sensitive behavior where required.

## P3 — Configuration and input

- [ ] **Partial:** Complete machine-configuration management in the UI.
- [ ] **Partial:** Improve ROM-set selection and validation.
- [ ] **Partial:** Complete PAL/NTSC selection and persistence.
- [ ] **Partial:** Complete keyboard mapping editor workflows.
- [ ] **Partial:** Verify input-state reset when focus or mappings change.
- [ ] **Open:** Improve actionable startup feedback for configuration and ROM errors.

## P4 — Development-facing emulator interfaces

- [ ] **Partial:** Provide synchronized machine-state access.
- [ ] **Partial:** Expose safe memory and CPU-register inspection.
- [ ] **Open:** Add instruction stepping.
- [ ] **Open:** Add controlled execution until a specified condition.
- [ ] **Open:** Add breakpoints.
- [ ] **Open:** Add memory, register and disassembly views.
- [ ] **Open:** Define symbol and address-mapping interfaces.

## P5 — Integrated development environment

- [ ] **Open:** Implement project and workspace management.
- [ ] **Open:** Add source editor and file navigation.
- [ ] **Open:** Integrate assembler/compiler execution.
- [ ] **Open:** Collect and display build diagnostics.
- [ ] **Open:** Generate PRG artifacts.
- [ ] **Open:** Implement build-and-run integration.
- [ ] **Open:** Add symbol-aware and source-level debugging.

## Deferred

- [ ] **Deferred:** REU implementation, including register behavior and DMA, until required by concrete software.
- [ ] **Deferred:** FoundryControl commands `$00` (identification/version), `$01` (IEC device query) and `$02` (host date/time). Their IDs remain reserved; command execution is not implemented.
- [ ] **Deferred:** SID audio synthesis and host audio output.
- [ ] **Deferred:** Additional IEC devices when required by concrete use cases.
- [ ] **Deferred:** Physical 1541 compatibility, G64/P64, GCR, rotational timing and copy protection.
- [ ] **Deferred:** Platforms beyond the currently supported Linux Wayland environment.
- [ ] **Deferred:** Further packaging, release automation, end-user documentation and localization improvements.

## Development rules

1. The current repository is the source of truth.
2. Inspect actual source files before proposing changes.
3. Work only on the agreed scope.
4. Prefer complete, buildable implementation steps.
5. Compile after each coherent change.
6. Run existing relevant tests where available; use manual compatibility checks where appropriate.
7. Do not introduce a separate test suite for the completed Foundry Drive/Disk scope.
8. Do not mark a feature complete merely because supporting classes or UI elements exist.
9. Keep the roadmap and this TODO list consistent.
