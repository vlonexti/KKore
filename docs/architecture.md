# Architecture

KKore separates three concerns:

```text
user application
  -> KKore::Client
     -> versioned METHOD_BUFFERED IOCTL
        -> admin-only \Device\KKore
           -> validated driver dispatch
```

`Protocol.hpp` is compiled by both user mode and kernel mode. Every public
request and response uses Windows fixed-width ABI types and has a compile-time
size assertion.

## Compatibility

Clients call `Version()` before using capabilities. Compatibility requires the
same `kAbiVersion`; semantic versions describe the implementation release.
Capabilities allow future clients to feature-detect additions.

Unknown IOCTLs return `STATUS_INVALID_DEVICE_REQUEST`. Short buffers return
`STATUS_BUFFER_TOO_SMALL`.

## Ownership

`KKore::Client` owns one device handle and closes it through RAII. It is
move-only to prevent double-close bugs.

The driver owns one device object and symbolic link. Its unload callback removes
the link before deleting the device.

