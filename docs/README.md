# C64Foundry Documentation

This directory contains the current architecture documentation, development workflow and concise records of completed or deferred work packages.

## Architecture

- [Architecture overview](architecture/ARCHITECTURE.md) — application structure, runtime ownership and layering.
- [IEC subsystem](architecture/IEC.md) — IEC bus, protocol, device management and Foundry Drive/Disk responsibilities.
- [Emulator runtime](architecture/EMULATION.md) — controller, worker, scheduler, request routing and lifecycle.

## Development

- [Development workflow](DEVELOPMENT.md) — collaboration, implementation steps and coding conventions.
- [C64 software validation](work-packages/C64-SOFTWARE-VALIDATION.md) — next validation work package.

## Work-package records

- [C64 I/O system](work-packages/C64-IO-SYSTEM.md) — completed address registration and device-management foundation.
- [FoundryControl](work-packages/FOUNDRY-CONTROL.md) — implemented speed-control scope; command execution deferred.
- [GeoRAM](work-packages/GEORAM.md) — completed GeoRAM implementation and GUI integration.
- [IECSystem](work-packages/IEC-SYSTEM.md) — completed central IEC runtime implementation.
- [IEC block access U1/U2](work-packages/IEC-BLOCKZUGRIFFE-U1U2.md) — completed direct sector access work.
- [REU](work-packages/REU.md) — deferred design notes; no implementation is currently planned.

The detailed Foundry Drive design document was removed because its completed design and implementation responsibilities are now documented in [IEC subsystem architecture](architecture/IEC.md).

## Project planning

The current project priorities and implementation status are maintained in the repository root:

- [Roadmap](../ROADMAP.md)
- [TODO list](../TODO.md)

## Documentation rules

- Architecture documents describe the current implemented architecture.
- The roadmap describes the larger development direction.
- The TODO list describes current implementation status and open work.
- Work-package records distinguish completed, partial and deferred scope.
- Do not keep obsolete implementation plans or duplicate descriptions of the same architecture.
- When implementation or an accepted design decision changes, update the relevant source-of-truth document.
