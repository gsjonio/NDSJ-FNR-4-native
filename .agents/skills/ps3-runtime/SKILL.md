---
name: ps3-runtime
description: Implement and validate a guest-visible PS3 system service in a native C++ runtime.
---

# PS3 runtime

Start at the first unsupported import or syscall in the native trace. Cross-check its library, ID and argument widths against an audited interface. Use src/startup.cpp to find the dispatch boundary and existing native memory or process services before adding state.

Specify observable success, errors, side effects and lifetime. For pointer outputs, document guest alignment, range and byte order. For asynchronous services, establish ownership, waiting and completion. A module load requires usable services behind it. Propagate unsupported paths as controlled stops.

Implement the service in C++20. Exercise success and an invalid transition using synthetic guest memory, including adjacent bytes and error returns. Then repeat the real trace and distinguish reaching a call from returning through it. References: specs/002-playable-prototype/validation.md and the scoped headers in docs/ps3recomp-audit.md.
