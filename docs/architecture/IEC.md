# IEC Subsystem Architecture

## Purpose

The IEC subsystem provides communication between the emulated C64 and configured IEC peripherals, including the ASCII printer and the Foundry Drive.

The current disk-drive target is a practical D64-based implementation of standard IEC and 1541 DOS behavior. Emulation of the physical 1541 CPU and drive electronics is not required.

The architecture separates:

- Electrical bus handling
- IEC protocol handling
- Generic device registration and routing
- Device creation and ownership
- Drive command and channel handling
- Disk-image and filesystem operations
- Device events and GUI communication

Concrete devices must not access the IEC bus or central protocol directly.

## Components and responsibilities

### `IECBus`

`IECBus` represents the electrical IEC bus.

- Provides operations to read and drive IEC signal lines.
- Connects the emulated C64 to the IEC protocol.
- Does not know about concrete devices or DOS commands.
- Does not dispatch protocol events.

### `IECProtocol`

There is exactly one central `IECProtocol` instance in `IECSystem`.

- Observes and drives the IEC bus.
- Implements IEC-level timing and protocol state.
- Emits typed, device-neutral protocol events.
- Receives protocol responses from the device manager.
- Performs the corresponding electrical transfers.

The protocol knows the currently addressed IEC device number, but it does not know concrete device classes and does not own device pointers.

Protocol events preserve the information required by devices, including:

- IEC device number
- Communication mode
- Secondary address
- Received byte
- EOI state, where applicable

The protocol remains the sole owner of electrical handshake and transfer timing.

### `IECDevice`

`IECDevice` is the generic interface for a peripheral visible on the IEC bus.

- Receives typed protocol events.
- Produces a protocol response where required.
- Resets its internal state.
- Exposes device-originated events through generic event types.
- Does not access `IECBus` or `IECProtocol` directly.

`DeviceId` identifies a configured device object. It is not an IEC device number. One device may therefore be registered under multiple IEC addresses.

### `IECDeviceManager`

The manager performs generic address registration and protocol-event routing.

- Stores non-owning references to `IECDevice` objects.
- Maps IEC addresses to registered devices.
- Supports devices registered under more than one address.
- Dispatches protocol events to the matching device.
- Routes device responses back to the central protocol.
- Rejects invalid or conflicting registrations.
- Does not create, own or destroy devices.
- Does not know about disk images, printers or DOS commands.

The manager deduplicates device pointers when resetting devices or collecting events. A device registered under several addresses must only be processed once for these operations.

### `IECDeviceFactory`

The factory creates and owns concrete IEC devices.

- Applies the configuration supplied by `IECSystem`.
- Owns the lifetime of created devices.
- Destroys devices when requested by `IECSystem`.
- Does not implement IEC signaling or protocol timing.
- Does not participate in the normal per-cycle protocol path.

The factory is owned by `EmulatorWorker`. Device creation and destruction take place in the emulation thread.

### `IECSystem`

`IECSystem` is the central runtime boundary of the IEC subsystem.

It owns:

- `IECBus`
- One `IECProtocol`
- One `IECDeviceManager`

It references the C64 machine and the `IECDeviceFactory`.

Responsibilities:

- Connect the IEC bus to the C64 machine.
- Advance the central IEC protocol.
- Route protocol events through the manager.
- Return device responses to the protocol.
- Manage configured devices and their lifecycle.
- Validate device configurations and address reservations.
- Register and unregister device addresses.
- Coordinate IEC reset.
- Collect system and device events.
- Process generic system and device requests.

`IECSystem` does not own concrete devices. Their ownership belongs to `IECDeviceFactory`.

## Foundry Drive and disk ownership

### `IECFoundryDrive`

`IECFoundryDrive` is one generic `IECDevice`. It represents a logical drive system and may expose multiple IEC addresses.

The drive:

- Owns and manages its `IECFoundryDisk` objects.
- Manages the configured disk slots.
- Reserves a contiguous IEC address range for its slots.
- Maps an addressed IEC number to the corresponding disk slot.
- Handles IEC selection, secondary addresses and channels.
- Handles OPEN and CLOSE operations.
- Processes file and DOS commands.
- Manages data transfers between the C64 and the disk.
- Maintains the DOS status and error channel.
- Converts disk/storage errors into DOS status information.
- Collects and forwards disk image and sector-access events.

The drive is the IEC-facing component. It does not implement electrical bus signaling or protocol timing.

Multiple independent Foundry Drive instances are supported. Each instance has its own identity, configuration, disk slots and reserved IEC address range.

### `IECFoundryDisk`

`IECFoundryDisk` is an internal storage component owned by `IECFoundryDrive`. It is not an `IECDevice` and has no independent IEC address.

The disk:

- Manages one configured disk slot and its D64 image.
- Validates supported disk images.
- Keeps the active image data in memory.
- Provides track/sector access.
- Manages the BAM and directory sector chain.
- Reads and writes file data and sector chains.
- Generates the BASIC directory program.
- Supports the implemented file operations and disk commands.
- Tracks image modifications.
- Reports image and sector-access events to the drive.

The disk does not know about IEC channels, secondary addresses, protocol events or bus timing.

### Disk image persistence

The active image is held in memory while inserted.

The `SaveCurrentDiskOnExit` configuration controls whether the currently inserted image filename is restored on the next application start. It does not mean that image contents are automatically saved on application exit.

Modified image contents are saved as part of the relevant image replacement/ejection workflow. A failed save is reported before the operation continues.

### Implemented drive and disk functionality

The current implementation includes:

- D64 image insertion, ejection and validation.
- Sector reading and writing.
- Directory generation and directory-chain management.
- Directory expansion when the existing directory sectors have no free entries.
- BAM allocation and release.
- PRG file loading and saving.
- File replacement and deletion.
- File renaming and copying.
- Disk formatting and validation.
- DOS status and error-channel handling.
- The implemented block and buffer operations.
- Wildcard matching using `*` and `?` where supported.

The implemented DOS command set includes the agreed commands such as initialization, validation, block operations, scratch, rename, format and copy.

The following commands were explicitly selected for the completed command scope:

- `SCRATCH`
- `RENAME`
- `NEW`
- `COPY`

Other physical 1541 DOS commands are not automatically part of the current target.

### Directory management

A D64 directory is stored as a linked sector chain on track 18. Each directory sector contains eight directory entries.

When all entries in the current directory chain are occupied, the disk can allocate another available directory sector on track 18 and append it to the chain.

The BAM must remain consistent with directory and file-sector allocation. Disk validation reconstructs allocation information from the directory and file chains.

The current implementation supports directory expansion within the available directory sectors on track 18.

## Event flow

### C64 to device

1. The IEC bus changes according to C64-side activity.
2. `IECProtocol` observes the bus and advances protocol state.
3. `IECProtocol` emits a typed protocol event.
4. `IECDeviceManager` routes the event using the IEC address mapping.
5. The matching device processes the event and produces a response if required.
6. The manager returns the response to `IECSystem`.
7. `IECSystem` passes the response to `IECProtocol`.
8. `IECProtocol` performs the required bus transfer.

### Device to GUI

Concrete devices collect their own events.

`IECDeviceManager` retrieves events from registered devices. A device registered under multiple addresses is queried only once.

`IECSystem` collects and exposes system and device events. `EmulatorWorker` forwards event batches through its controller-facing signals.

Examples include:

- Printer output events
- Drive image events
- Drive sector-access events
- Device lifecycle events

The GUI does not receive live pointers to concrete devices.

## Requests

Requests from outside the IEC runtime are handled through `EmulatorWorker` and `IECSystem`.

The request hierarchy distinguishes between:

- System requests, which operate on `IECSystem`.
- Device requests, which target a configured device by `DeviceId`.

The GUI uses the generic request/response interface and does not call methods on concrete drive or disk objects.

## Registration and lifetime

- `IECDeviceFactory` owns every concrete device it creates.
- `IECDeviceManager` stores non-owning references.
- Every IEC address reserved by a device is registered with the manager.
- A Foundry Drive is registered under every address in its configured range.
- The complete address range is validated before registration.
- Invalid, duplicate or conflicting addresses must not leave partial mappings.
- `IECSystem` unregisters all addresses belonging to a device before asking the factory to destroy it.
- Device creation, configuration, registration and destruction happen in the emulation thread.
- No registration or destruction occurs in the normal emulation-cycle path.

A Foundry Drive reserves a contiguous IEC address range determined by its configured start address and slot count. The drive itself decides how to respond when the addressed slot is disabled or has no usable image.

## Timing and performance

- One central `IECProtocol`; no per-device protocol instances.
- Direct event dispatch and bounded address lookup.
- No factory work, registration or destruction in the normal emulation-cycle path.
- No avoidable temporary allocations or data copies in cycle-sensitive paths.
- Avoid verbose logging in timing-sensitive paths.
- Internal synchronous calls remain direct calls rather than per-cycle signal/slot traffic.
- Each time-sensitive component is advanced exactly once.
- Preserve established electrical handshake behavior unless a separate protocol change is explicitly agreed.

## Implementation status

The generic IEC architecture and the Foundry Drive/Disk implementation are integrated.

The Foundry Drive and Disk work package is complete for the currently agreed D64 and DOS command scope.

The implementation has been built and manually checked using C64 software and external emulator/disk-image validation where applicable.

The completed scope does not claim cycle-exact physical 1541 emulation or compatibility with GCR-based images, copy protection or software that directly programs the physical drive hardware.

## Explicit non-goals

- Emulating the physical 1541 CPU.
- Emulating the two drive-side VIA chips.
- GCR encoding and decoding.
- Rotational timing and physical disk mechanics.
- Copy protection and non-standard disk layouts.
- Direct drive RAM/ROM access.
- Giving `IECDeviceManager` knowledge of concrete drive, disk or printer types.
- Registering `IECFoundryDisk` as an IEC device.
- Moving disk ownership into `IECDeviceManager` or `IECSystem`.

