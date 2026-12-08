# Work Package: IEC block access U1/U2

**Status:** Completed  
**Result:** Implemented and manually checked  
**Current architecture:** [IEC Subsystem Architecture](../architecture/IEC.md)

## Result

The Foundry Drive supports direct sector access through the IEC DOS commands:

- `U1` and `B-R` for reading a complete 256-byte sector.
- `U2` and `B-W` for writing a complete 256-byte sector.

The Drive parses the DOS command, manages the logical block channel and coordinates IEC data transfer. The Disk validates the track/sector and performs the D64 image access. DOS errors are reported through the status channel.

Direct block access is separate from normal file-sector-chain handling. The implementation also reports actual sector accesses to the GUI.

## Acceptance scope

- Valid sectors can be read and written.
- `U1`/`B-R` and `U2`/`B-W` use equivalent behavior.
- Channel state is maintained by the Drive.
- Invalid addresses, unavailable images and transfer errors are reported through DOS status.
- A failed or incomplete transfer must not leave the IEC protocol permanently waiting.

This document is retained as a short historical completion record. The current responsibilities and broader Foundry Drive behavior are documented in [IEC subsystem architecture](../architecture/IEC.md).
