# Extending the driver

KKore is compiled as normal WDM kernel code with the Windows Driver Kit. Code
inside `kernel/` can use documented `ntddk.h` and WDK APIs available to a
driver targeting the selected Windows version. KKore does not need a wrapper
for every kernel API.

Custom driver code belongs in `kernel/Extension.cpp`. The core dispatcher calls
three narrow extension hooks:

- `Initialize` after the secure device exists but before it is published
- `DeviceControl` for non-core IOCTL codes
- `Unload` before core device teardown

This keeps custom behavior separate from KKore's validated protocol, security
descriptor, telemetry, and cleanup path.

## Add an operation

1. Assign the next function number in `Protocol.hpp`.
2. Define fixed-width request and response structures.
3. Use `METHOD_BUFFERED` unless a measured data-transfer requirement justifies
   a different method.
4. Add a capability bit so clients can feature-detect the operation.
5. Validate every size, enum, flag, count, and arithmetic result in
   `Extension::DeviceControl`.
6. Add a typed `KKore::Client` method.
7. Add ABI and failure-path tests before changing the driver project.

## Common documented WDK facilities

A KKore-based driver can use the same supported facilities as another WDM
driver, including:

- device and symbolic-link lifecycle management
- IRP dispatch and cancellation
- nonpaged pool allocation with explicit tags
- spin locks, push locks, events, mutexes, and rundown protection
- work items, timers, DPCs, and system threads
- registry configuration under the driver service key
- PnP and power dispatch for an actual hardware device
- ETW/WPP tracing and Driver Verifier

Add only the facilities the driver needs. PnP, power, DMA, interrupts, and
hardware resources require a real device contract and cannot be implemented
correctly as generic “access everything” switches.

## Windows 10 and 11 compatibility

- Compile against the oldest Windows 10 API level you intend to support.
- Use documented availability guards before calling newer APIs.
- Keep the shared protocol ABI independent from the OS build number.
- Feature-detect KKore operations through capability bits.
- Test each supported Windows release and architecture in a VM.
- Run Static Driver Verifier, Code Analysis for Drivers, and Driver Verifier.
- Treat every IRQL, buffer ownership, lifetime, and cancellation rule as part
  of the public contract.

## Security boundary

Do not add arbitrary virtual/physical memory reads or writes, token
manipulation, callback removal, unsigned loading, or concealment. Those
operations are not normal reusable infrastructure and would make every bug or
caller compromise a complete kernel compromise.

