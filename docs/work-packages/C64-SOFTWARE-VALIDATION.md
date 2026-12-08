# Work Package: Real C64 Software Validation

**Status:** Ready to begin  
**Priority:** Current  
**Related:** [Roadmap](../../ROADMAP.md), [TODO](../../TODO.md)

## 1. Goal

Establish a repeatable way to validate C64Foundry with real C64 software. The purpose is to discover whole-machine compatibility problems that are not exposed by isolated CPU or hardware-component tests.

The work should use representative programs and concrete observations. It is not a general benchmark project and does not aim to implement missing hardware speculatively.

## 2. Existing test foundation

The repository already contains Qt Test targets for:

- MOS6510
- MOS6526
- C64 bus
- C64 memory
- C64 machine
- VIC-II
- IEC bus

The MOS6510 target contains instruction-focused tests and the Klaus Dormann functional test. Seddon and Blargg test harnesses are present but their execution is currently disabled in the MOS6510 test runner.

These tests remain useful for regression testing. They do not prove that complete C64 programs load, interact with peripherals and run correctly.

## 3. Scope

### Included

1. Select a small initial set of legally available C64 test programs.
2. Record each program's source, format, load method and expected behavior.
3. Load programs through the emulator's supported PRG/IEC paths.
4. Verify startup, normal execution, keyboard input and visible output.
5. Exercise the Foundry Drive where a program uses disk access.
6. Compare behavior with VICE or real hardware when practical.
7. Record failures with exact reproduction steps.
8. Fix issues only after identifying the responsible subsystem as far as practical.

### Excluded

- Implementing new hardware solely because a program might use it.
- Cycle-exact compatibility as an initial acceptance requirement.
- REU implementation.
- SID audio implementation.
- Physical 1541 CPU/VIA/GCR emulation.
- A large, uncurated software archive.

## 4. Initial test categories

The initial collection should cover a few distinct behaviors rather than many similar programs:

- BASIC program loading and execution.
- A small machine-language PRG.
- Keyboard input and key-state handling.
- Screen output and ordinary VIC-II text display.
- A program that accesses the disk drive through IEC.
- A program that exercises timing or interrupts, if a suitable small example is available.

The exact programs and their sources are to be selected before the first validation run.

## 5. Test record

For each program, record:

- Program name and source URL or provenance.
- File name and format.
- Load procedure and required emulator configuration.
- Expected behavior.
- Actual behavior.
- Whether the same behavior was observed in VICE or on real hardware.
- Reproduction steps and relevant logs/screenshots.
- Suspected subsystem, clearly marked as a hypothesis until verified.

Do not label an implementation bug based only on a difference from an undocumented expectation.

## 6. Implementation sequence

1. Agree on the first small set of programs.
2. Verify that each program can be loaded using the intended user workflow.
3. Run each program and record baseline behavior.
4. Reproduce failures consistently.
5. Inspect the relevant CPU, memory, VIC-II, CIA, keyboard or IEC path.
6. Implement one focused correction at a time.
7. Re-run the affected program and existing relevant tests.
8. Keep the program collection and results updated as regression references.

## 7. Acceptance criteria

- The initial collection is documented and reproducible.
- Each selected program has a recorded expected result and observed result.
- At least one BASIC program and one machine-language program have been loaded and exercised.
- Keyboard input is checked during normal execution.
- IEC behavior is checked with at least one representative disk-using program when a suitable program is selected.
- Compatibility findings are actionable and reproducible.
- Fixes are validated against the original failure and relevant existing tests.

## 8. Open decisions

- Which exact programs should form the initial collection?
- Which program licenses/provenance permit redistribution in the repository?
- Which tests should be external downloads versus checked-in fixtures?
- Which comparison environment/version of VICE should be used?
