# Work Package: GeoRAM

**Status:** Completed  
**Result:** Implemented, integrated and manually memory-tested  
**Current architecture:** [C64 I/O System](C64-IO-SYSTEM.md)

## Supported configurations

GeoRAM supports:

- 512 KB
- 1 MB
- 2 MB
- 4 MB

The selected size is stored in the C64 I/O-device configuration and can be changed through the I/O device GUI.

## Address decoding

| Address | Function |
|---|---|
| `$DE00–$DEFF` | 256-byte memory window |
| `$DF80–$DFFF` | Mirrored page/block register area |

The register area is fully registered so all decoded mirrors are protected against address conflicts.

- Even addresses select the page; the stored page value is masked to six bits.
- Odd addresses select the 16 KB block.
- `$DFFE` is the nominal page-register address.
- `$DFFF` is the nominal block-register address.
- Reads from the register area return `$FF`.

The selected block/page and the low byte of the CPU address determine the 256-byte window offset.

## Reset and configuration behavior

- `initialize()` and `reset()` clear the page and block registers.
- Normal reset does not clear GeoRAM contents.
- Changing the configured memory size reallocates and clears the GeoRAM memory and resets its registers.
- A size change while the C64 is powered on triggers a machine soft reset.
- A size change while powered off is applied immediately; the next power-on initializes the device registers for the configured size.

The settings dialog is available whether GeoRAM is enabled or disabled. A size change preserves the current enabled state.

## GUI and activity

GeoRAM is disabled by default and is activated through the I/O device dock. Its row displays read, write and page/block-register activity. The settings dialog exposes the supported memory sizes.

## Non-goals

- REU functionality or DMA.
- IEC functionality.
- NeoRAM-specific behavior beyond the agreed GeoRAM compatibility target.
- A general-purpose expansion-device plugin framework.

The implementation and initial memory access have been manually checked. No separate GeoRAM test suite is currently part of the project.
