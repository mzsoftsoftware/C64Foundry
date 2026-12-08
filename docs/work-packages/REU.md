# Work Package: REU

**Status:** Deferred  
**Reason:** No current software requirement  
**Dependency:** C64 I/O System (implemented)

## Current decision

The REU is intentionally postponed. The current project focus is reliable execution of real C64 software and compatibility improvements to the existing CPU, memory, VIC-II and CIA implementations.

No REU implementation is currently planned until a concrete C64 program or workflow requires it.

## Earlier address proposal

The following register area was discussed as a possible starting point:

| Address | Proposed function |
|---|---|
| `$DF00` | Status |
| `$DF01` | Command |
| `$DF02–$DF03` | C64 address |
| `$DF04–$DF06` | REU address |
| `$DF07–$DF08` | Transfer length |
| `$DF09` | Interrupt mask |
| `$DF0A` | Address control |

This is a historical proposal only. The addresses are not currently registered by an REU device, and the final compatibility target and register decoding have not been selected.

## Decisions intentionally left open

- Supported REU memory sizes.
- Exact hardware compatibility target and register mirrors.
- DMA integration and CPU/bus arbitration.
- Interrupt and transfer-mode behavior.
- Configuration and persistence requirements.
- Acceptance tests and representative software.

When REU work becomes necessary, create a new implementation work package based on the then-current C64 memory and bus architecture. Do not treat this document as a finalized hardware specification.
