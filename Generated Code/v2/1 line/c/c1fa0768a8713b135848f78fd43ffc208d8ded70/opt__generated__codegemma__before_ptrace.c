**Purpose:**

The code snippet you provided implements the `do_syscall_trace_enter()` and `do_syscall_trace_leave()` functions for kernel-level syscall tracing in a Linux operating system. These functions are responsible for handling syscall entry and exit events, respectively.

**Functionality:**

* **`do_syscall_trace_enter()`:**
    * Checks for seccomp and ptrace tracers and performs their respective actions.
    * Runs seccomp to enforce security policies.
    * Verifies the validity of the syscall number.
    * Logs syscall entry information using audit and tracepoints.
    * Returns the potentially modified syscall number.
* **`do_syscall_trace_leave()`:**
    * Logs syscall exit information using audit.
    * Reports syscall exit events to tracers.
    * Restores user mode.

**Key Points:**

* The code uses the `TIF_SECCOMP`, `TIF_PTREGS`, `TIF_SYSCALL_TRACE`, and `TIF_SYSCALL_TRACEPOINT` flags to control tracing operations.
* It interacts with the `pt_regs` structure to access and modify syscall parameters.
* The `audit_syscall_*()` functions are used for logging syscall events.
* The `tracehook_*()` functions are used for tracing and event reporting.
* The `NR_syscalls` constant defines the total number of supported syscalls.

**Usage:**

These functions are part of the Linux kernel and are invoked automatically during syscall entry and exit events. They handle tracing and security checks as specified in the code.

**Additional Notes:**

* The code is specific to the Linux kernel and may not be directly applicable to other operating systems.
* The tracing and security features can be configured through kernel parameters.
* The `do_syscall_trace_*()` functions are part of the kernel's tracing subsystem.