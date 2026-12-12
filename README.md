# FreeRTOS on ARM Cortex-M4 using QEMU

A hands-on embedded systems learning project focused on understanding ARM Cortex-M fundamentals, FreeRTOS internals, RTOS synchronization, interrupt handling, memory management, and firmware debugging.

The objective is to understand not just how to use RTOS APIs, but also what happens internally when tasks execute, interrupts occur, and the scheduler switches between tasks.

## Technology Stack

- **Language:** C / Embedded C
- **RTOS:** FreeRTOS V10.4.3
- **Architecture:** ARM Cortex-M4
- **Emulator:** QEMU
- **Compiler:** ARM GCC
- **Debugger:** GDB (GDB Multiarch)
- **Environment:** Ubuntu / GitHub Codespaces

## Implementations Completed

### 1. Bare-metal ARM Cortex-M fundamentals
- Vector table and startup sequence
- Reset handler implementation
- `.data` and `.bss` initialization
- Linker script fundamentals
- GDB-based debugging

### 2. FreeRTOS fundamentals

- FreeRTOS kernel bring-up
- Task creation and scheduling
- Task context switching

#### Producer–Consumer Communication Using FreeRTOS Queues
- Implemented producer and consumer tasks.
- Used a custom `SensorData` structure to transfer multiple sensor parameters through a queue.
- Configured a queue with a capacity of 10 elements.
- Implemented blocking queue send and receive operations.
- Added queue-send failure tracking.
- Explored inter-task communication and synchronization using FreeRTOS queues.

### 3. RTOS synchronization mechanisms
- Binary semaphores
- Counting semaphores
- Mutexes and priority inheritance
- Binary semaphore vs mutex
- Event groups
- Task notifications

### 4. Interrupt handling and deferred processing
- Hardware Timer interrupt integration
- ISR-to-task communication
- Task notifications from ISR
- Queue-based deferred processing
- Queue overflow handling and dropped-data tracking
- PendSV and context-switch debugging

### 5. Kernel-level debugging
- FreeRTOS API and kernel source-code exploration
- CPU register and task-stack inspection
- GDB debugging of interrupt execution
- Understanding scheduler and context-switch behavior

## Currently Working On

### FreeRTOS Memory Management
- Stack vs heap
- FreeRTOS heap management
- `heap_4.c` implementation
- Dynamic vs static memory allocation
- Memory fragmentation
- Block splitting and coalescing

## Development and Debugging Tools

- **GDB Dashboard:** Enhanced GDB interface for inspecting CPU registers, assembly instructions, source code, stack and memory during firmware debugging.
- **GDB Multiarch:** Debugging ARM Cortex-M4 firmware.
- **QEMU:** Emulating the ARM Cortex-M4 target for execution and debugging.

### GDB Dashboard Setup (Optional)

GDB Dashboard is an optional visualization interface for GDB. It helps inspect registers, assembly, stack and memory while debugging.

Installation and setup instructions: https://github.com/cyrus-and/gdb-dashboard

The project can also be debugged using standard GDB without GDB Dashboard.

## Repository Structure

```text
freertos-qemu-learning/
│
├── 01_bare_metal_basics/
│
├── 02_freertos/
│   ├── Makefile
│   ├── main.c
│   └── isr_deferred_queue.c
│
├── docs/
│   ├── 06_Producer_Consumer_Queue.md
│   ├── 07_FreeRTOS_Kernel_Bringup.md
│   ├── 08_FreeRTOS_Scheduler_and_QEMU_Debugging.md
│   ├── 09_FreeRTOS_Binary_Semaphore_and_QEMU_Validation.md
│   ├── 10_FreeRTOS_Counting_Semaphore_and_QEMU_Validation.md
│   ├── 11_FreeRTOS_Mutex_and_Priority_Inheritance.md
│   ├── 12_FreeRTOS_Binary_Semaphore_vs_Mutex.md
│   ├── 13_FreeRTOS_Event_Groups.md
│   └── 14_ISR_Deferred_Processing_and_Queue_Overflow.md
│
└── third_party/
    └── FreeRTOS-Kernel/
```

*The repository structure may evolve as more implementations are added.*

## Build and Run

Build the FreeRTOS application:

```bash
cd 02_freertos
make clean
make
```

Run using QEMU:

```bash
qemu-system-arm -M mps2-an386 \
-kernel firmware.elf \
-nographic -monitor none
```

For GDB debugging, start QEMU with:

```bash
qemu-system-arm -M mps2-an386 \
-kernel firmware.elf \
-nographic -monitor none \
-S -gdb tcp::1234
```

In another terminal:

```bash
cd 02_freertos
gdb-multiarch firmware.elf
```

Inside GDB:

```gdb
target remote :1234
```

## Learning Approach

Each implementation is developed and validated through:

1. Understanding the underlying embedded systems concept.
2. Implementing the functionality in C.
3. Building and executing it using QEMU.
4. Debugging and inspecting execution using GDB.
5. Documenting implementation details and observations.

## Project Status

This is an ongoing personal learning project. New experiments, implementations, debugging sessions, and documentation will be added as the learning progresses.

---

**Focus:** Embedded C | ARM Cortex-M | FreeRTOS | RTOS Internals | Interrupt Handling | Firmware Debugging