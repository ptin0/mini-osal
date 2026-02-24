# mini-osal
A minimal OSAL (Operating System Abstraction Layer) targeting FreeRTOS, RTX and Linux.
Unifies basic threading, mutex and memory management APIs so a single codebase can target all three platforms.

# Background
This is a university project, that aimed at teaching basics of RTOS concepts: threads, mutexes, memory management.
We got the skeleton code with API and devop, our task was to implement OSAL that passed the tests for FreeRTOS, RTX and Linux or Windows.
Our task was to write implementations that pass provided unit tests.

# Limitations
Linux as a fully featured kernel, made for POSIX compatible systems, does not offer as straight forward access to low level features as FreeRTOS or RTX.
Hence, assume these calls may have unresolved edge cases or work in unexpected way.
The project works, but more as didactic task, than anything usable.

# Supported features
- Mutex and recursive mutex
- Basic threading (creation, start, stop, priority, pause etc.)
- Heap management (allocation, deallocation and heap usage)

# Project structure
- `myProject` FreeRTOS implementations - most complete, native FreeRTOS API maps well to the abstraction
- `myProject_rtx` RTX implementations - functional, CMSIS-OS2 API slightly less aligned with the interface
- `myProject_linux` Linux implementations - works, but POSIX threading model does not map cleanly to RTOS abstractions

My code resides in `myProject[_platform]/osapi/<platform>/`.
