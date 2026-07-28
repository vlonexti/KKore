# Security model

Kernel code expands the impact of every bug. KKore starts deliberately small.

## Current controls

- `IoCreateDeviceSecure` uses `SDDL_DEVOBJ_SYS_ALL_ADM_ALL`; ordinary users
  cannot open the device.
- Every IOCTL uses `METHOD_BUFFERED`, avoiding direct user pointers.
- Dispatch validates both input and output lengths before touching the buffer.
- The protocol exposes no arbitrary address, process, physical-memory, or MSR
  operations.
- Unknown operations fail closed.
- The client checks returned byte counts, structure sizes, nonces, and ABI.
- Mutable settings accept only known enum values and capability flags.
- The echo path is fixed at 256 bytes and clears the response before copying.

## Development rules

- Test driver changes in a VM with snapshots and kernel debugging.
- Keep IOCTL structures fixed-width and versioned.
- Add capability bits before adding operations.
- Reject arithmetic overflow and validate all sizes before allocation/copy.
- Never trust a user-mode pointer or PID without revalidation in kernel mode.
- Avoid undocumented kernel APIs.
- Require least-privilege device ACLs.

## Non-goals

KKore is not a rootkit framework, vulnerable-driver loader, anti-cheat bypass,
EDR bypass, or unsigned-driver loader. Those capabilities are out of scope.
