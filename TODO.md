# TODO — C64Foundry

This file tracks concrete implementation work that is still open.

The larger project direction is documented in [ROADMAP.md](ROADMAP.md).

Status meanings:

- **Done:** Implemented and integrated for the described scope.
- **Partial:** Some functionality exists, but the intended behavior is incomplete.
- **Open:** Not implemented yet.
- **Deferred:** Intentionally postponed.

## Completed foundations

### Emulator runtime

- [x] **Done:** Threaded emulator runtime.
- [x] **Done:** `EmulatorController` and `EmulatorWorker` separation.
- [x] **Done:** Central `EmulationScheduler`.
- [x] **Done:** Central `IECSystem` runtime boundary.
- [x] **Done:** Generic IEC device factory and manager architecture.

### IEC devices

- [x] **Done:** Generic IEC device interface and event routing.
- [x] **Done:** ASCII printer device.
- [x] **Done:** Foundry Drive with configurable IEC addresses and disk slots.

### Foundry Drive and Disk

The Foundry Drive/Disk work package is complete for the currently agreed D64 and DOS command scope.

- [x] **Done:** D64 image insertion, ejection, validation and persistence.
- [x] **Done:** Sector reading and writing.
- [x] **Done:** Directory generation and directory-sector chain handling.
- [x] **Done:** Directory expansion when all existing directory entries are occupied.
- [x] **Done:** BAM allocation and release.
- [x] **Done:** PRG loading and saving.
- [x] **Done:** File replacement and deletion.
- [x] **Done:** File rename and copy.
- [x] **Done:** Disk formatting and validation.
- [x] **Done:** DOS status and error-channel handling.
- [x] **Done:** Implemented block and buffer operations.
- [x] **Done:** Wildcard matching using `*` and `?` where supported.
- [x] **Done:** `SCRATCH`.
- [x] **Done:** `RENAME`.
- [x] **Done:** `NEW`.
- [x] **Done:** `COPY`.

The implementation has been built and manually checked. Dedicated tests for `IECFoundryDrive` and `IECFoundryDisk` are not planned for the completed scope.

The following are outside the current target:

- Physical 1541 CPU and VIA emulation.
- GCR-based image formats.
- Rotational timing and copy protection.
- Direct drive RAM/ROM access.
- Non-standard fastloaders.

## P1 — Real C64 software validation

- [ ] **Open:** Establish a collection of representative C64 test programs.
- [ ] **Open:** Verify that real programs can be loaded and executed reliably.
- [ ] **Open:** Record compatibility issues with reproducible steps.
- [ ] **Open:** Fix CPU, memory or peripheral problems found through these programs.
- [ ] **Open:** Verify keyboard input during normal program execution.

## P2 — Memory expansions

- [ ] **Open:** Define a reusable expansion-device interface.
- [ ] **Open:** Implement GeoRAM.
- [ ] **Open:** Implement REU registers and memory transfers.
- [ ] **Open:** Implement REU DMA interaction with the C64 memory system.
- [ ] **Open:** Add persistent configuration for supported expansions.
- [ ] **Open:** Add UI configuration for supported expansions.

## P3 — VIC-II and CIA compatibility

### VIC-II

- [ ] **Partial:** Complete bitmap display modes.
- [ ] **Open:** Implement multicolor bitmap mode.
- [ ] **Open:** Complete extended-background and multicolor text modes.
- [ ] **Partial:** Complete sprite rendering and data fetch.
- [ ] **Open:** Implement sprite expansion, multicolor, priority and collisions.
- [ ] **Partial:** Refine raster timing, scrolling, borders and badline behavior.
- [ ] **Open:** Verify PAL timing against representative software.

### CIA

- [ ] **Partial:** Complete Timer A behavior and edge cases.
- [ ] **Open:** Implement Timer B and its operating modes.
- [ ] **Open:** Implement TOD clock and alarm behavior.
- [ ] **Open:** Implement serial shift register behavior.
- [ ] **Partial:** Complete interrupt and port integration.

## P4 — Configuration and input

- [ ] **Partial:** Complete machine-configuration management in the UI.
- [ ] **Partial:** Improve ROM-set selection and validation.
- [ ] **Partial:** Complete PAL/NTSC selection and persistence.
- [ ] **Partial:** Complete keyboard mapping editor workflows.
- [ ] **Partial:** Verify input-state reset when focus or mappings change.
- [ ] **Open:** Improve actionable startup feedback for configuration and ROM errors.

## P5 — Development-facing emulator interfaces

- [ ] **Partial:** Provide synchronized machine-state access.
- [ ] **Partial:** Expose safe memory and CPU-register inspection.
- [ ] **Open:** Add instruction stepping.
- [ ] **Open:** Add controlled execution until a specified condition.
- [ ] **Open:** Add breakpoints.
- [ ] **Open:** Add memory, register and disassembly views.
- [ ] **Open:** Define symbol and address-mapping interfaces.

## P6 — Integrated development environment

- [ ] **Open:** Implement project and workspace management.
- [ ] **Open:** Add source editor and file navigation.
- [ ] **Open:** Integrate assembler/compiler execution.
- [ ] **Open:** Collect and display build diagnostics.
- [ ] **Open:** Generate PRG artifacts.
- [ ] **Open:** Implement build-and-run integration.
- [ ] **Open:** Add symbol-aware and source-level debugging.

## Deferred — Audio and additional compatibility

- [ ] **Deferred:** Implement SID audio synthesis and host audio output.
- [ ] **Deferred:** Add further IEC devices when required by concrete use cases.
- [ ] **Deferred:** Evaluate physical 1541 hardware compatibility only if required by target software.
- [ ] **Deferred:** Evaluate G64/P64, GCR, rotational timing and copy-protection support.

## Deferred — Platform and distribution

- [ ] **Deferred:** Expand beyond the currently supported Linux Wayland environment.
- [ ] **Deferred:** Improve packaging and release automation.
- [ ] **Deferred:** Improve end-user documentation and localization.

## Development rules

1. The current repository is the source of truth.
2. Inspect the actual source before proposing changes.
3. Work only on the agreed scope.
4. Prefer complete, buildable implementation steps.
5. Compile after each coherent change.
6. Use manual compatibility checks where appropriate.
7. Add automated tests for suitable core components; do not introduce a separate test suite for the completed Foundry Drive/Disk implementation.
8. Do not mark a feature complete merely because supporting classes or UI elements exist.
9. Keep the roadmap and this TODO list consistent.

