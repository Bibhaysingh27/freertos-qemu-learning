# Topic 13 — FreeRTOS Event Groups

## 1. Introduction

FreeRTOS Event Groups provide a mechanism for synchronizing multiple tasks using individual event bits.

Each bit represents an event or condition. Tasks can wait for one or more event bits to become set before proceeding.

**Example:** During wearable device startup, the system may need to wait for:
- Sensor initialization.
- Display initialization.
- Communication initialization.

The system startup task should proceed only after all three subsystems are ready.

## 2. Event Bit Definitions

```c
#define SENSOR_READY   (1 << 0)
#define DISPLAY_READY  (1 << 1)
#define COMM_READY     (1 << 2)
```

Each bit represents an independent event.

| Event | Bit position | Value |
|---|---:|---:|
| SENSOR_READY | 0 | 0x01 |
| DISPLAY_READY | 1 | 0x02 |
| COMM_READY | 2 | 0x04 |

## 3. Event Group Handle

```c
#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"

EventGroupHandle_t systemEvents;
```

Create an event group using:

```c
systemEvents = xEventGroupCreate();

if (systemEvents == NULL)
{
    /* Handle creation failure */
}
```

A newly created event group has all user event bits cleared.

## 4. Important Event Group APIs

### 4.1 xEventGroupCreate()

Creates an event group and returns its handle.

```c
EventGroupHandle_t xEventGroupCreate(void);
```

Returns `NULL` if creation fails.

### 4.2 xEventGroupSetBits()

Sets one or more event bits.

```c
xEventGroupSetBits(systemEvents, SENSOR_READY);
```

Multiple bits can also be set together:

```c
xEventGroupSetBits(
    systemEvents,
    SENSOR_READY | DISPLAY_READY
);
```

### 4.3 xEventGroupClearBits()

Manually clears selected event bits.

```c
xEventGroupClearBits(systemEvents, SENSOR_READY);
```

### 4.4 xEventGroupWaitBits()

Allows a task to wait for one or more event bits.

```c
xEventGroupWaitBits(
    systemEvents,
    SENSOR_READY | DISPLAY_READY | COMM_READY,
    pdTRUE,
    pdTRUE,
    portMAX_DELAY
);
```

Arguments:

1. Event group handle.
2. Event bits to wait for.
3. `xClearOnExit`: Whether to clear the requested bits when the wait condition is satisfied.
4. `xWaitForAllBits`: Whether to wait for all requested bits or any one of them.
5. Maximum wait time.

## 5. Understanding xClearOnExit and xWaitForAllBits

| xClearOnExit | xWaitForAllBits | Behavior |
|---|---|---|
| pdTRUE | pdTRUE | Wait for all bits, then clear requested bits |
| pdFALSE | pdFALSE | Wait for any bit, keep bits set |
| pdTRUE | pdFALSE | Wait for any bit, then clear requested bits |
| pdFALSE | pdTRUE | Wait for all bits, keep bits set |

Important: When `xClearOnExit` is `pdTRUE`, FreeRTOS clears the entire requested event-bit mask after the wait condition is satisfied, not just the bit that triggered the unblock.

### Example 1: Wait for any event

```c
xEventGroupWaitBits(
    systemEvents,
    SENSOR_READY | DISPLAY_READY,
    pdTRUE,
    pdFALSE,
    portMAX_DELAY
);
```

If only `SENSOR_READY` is set, the waiting task unblocks. The requested bits are cleared on exit.

### Example 2: Wait for all events

```c
xEventGroupWaitBits(
    systemEvents,
    SENSOR_READY | DISPLAY_READY,
    pdFALSE,
    pdTRUE,
    portMAX_DELAY
);
```

The task remains blocked until both bits are set. Neither bit is cleared after unblocking.

## 6. Practical Implementation — Wearable Device Startup

### Scenario

Three independent tasks initialize different subsystems:

- Sensor Task: 1-second initialization delay.
- Display Task: 2-second initialization delay.
- Communication Task: 3-second initialization delay.

A fourth task waits until all three subsystems are initialized.

### Sensor Task

```c
void Sensor(void *pvParameters)
{
    (void)pvParameters;

    vTaskDelay(pdMS_TO_TICKS(1000));

    xEventGroupSetBits(systemEvents, SENSOR_READY);

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
```

### Display Task

```c
void Display(void *pvParameters)
{
    (void)pvParameters;

    vTaskDelay(pdMS_TO_TICKS(2000));

    xEventGroupSetBits(systemEvents, DISPLAY_READY);

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
```

### Communication Task

```c
void Comm(void *pvParameters)
{
    (void)pvParameters;

    vTaskDelay(pdMS_TO_TICKS(3000));

    xEventGroupSetBits(systemEvents, COMM_READY);

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
```

### System Startup Task

```c
volatile uint32_t systemReady = 0;

void System_startup(void *pvParameters)
{
    (void)pvParameters;

    while (1)
    {
        xEventGroupWaitBits(
            systemEvents,
            SENSOR_READY | DISPLAY_READY | COMM_READY,
            pdTRUE,
            pdTRUE,
            portMAX_DELAY
        );

        systemReady = 1;

        vTaskSuspend(NULL);
    }
}
```

The startup task has priority 3, while the three subsystem tasks have priority 2.

When all event bits become set, the startup task becomes Ready and can preempt the lower-priority task.

## 7. Expected Execution Sequence

| Stage | SENSOR | DISPLAY | COMM | Startup task |
|---|---:|---:|---:|---|
| Initial | 0 | 0 | 0 | Blocked |
| Sensor initialized | 1 | 0 | 0 | Blocked |
| Display initialized | 1 | 1 | 0 | Blocked |
| Communication initialized | 1 | 1 | 1 | Unblocked |
| After clearing | 0 | 0 | 0 | Running |

The startup task then sets `systemReady = 1` and suspends itself.

## 8. Event Groups vs Binary Semaphore vs Mutex

| Feature | Event Group | Binary Semaphore | Mutex |
|---|---|---|---|
| Main purpose | Multiple-event synchronization | Event signaling | Resource protection |
| Multiple event bits | Yes | No | No |
| Wait for any/all conditions | Yes | No | No |
| ISR signaling | Yes, using ISR API | Yes, using ISR API | No |
| Priority inheritance | No | No | Yes |
| Ownership | No | No | Yes |

### When to use each?

- Event Group: Wait for multiple independent events or conditions.
- Binary Semaphore: Signal that an event has occurred.
- Mutex: Protect shared resources between tasks.

Multiple tasks can wait on the same binary semaphore, but a semaphore is not a mutex and does not provide priority inheritance.

## 9. Makefile Integration

The application requires both its own source file and the FreeRTOS Event Groups implementation.

Add both to the source list:

```makefile
SRC = \
    startup.c \
    event_groups.c \
    $(KERNEL_DIR)/event_groups.c \
    $(KERNEL_DIR)/tasks.c \
    $(KERNEL_DIR)/queue.c \
    $(KERNEL_DIR)/list.c \
    $(KERNEL_DIR)/portable/GCC/ARM_CM4F/port.c \
    $(KERNEL_DIR)/portable/MemMang/heap_4.c
```

The two `event_groups.c` files have different purposes:

- Application `event_groups.c`: Contains our task implementations and main().
- Kernel `event_groups.c`: Implements the FreeRTOS Event Groups APIs.

Also ensure the configuration supports task suspension:

```c
#define INCLUDE_vTaskSuspend 1
```

The application includes the stack overflow hook because stack overflow checking is enabled.

## 10. Build and QEMU Validation

Build:

```bash
make clean && make
```

Run:

```bash
qemu-system-arm -M mps2-an386 -kernel firmware.elf -nographic -monitor none
```

For GDB debugging, start QEMU with:

```bash
qemu-system-arm -M mps2-an386 -kernel firmware.elf -nographic -monitor none -S -gdb tcp::1234
```

Connect:

```bash
gdb-multiarch firmware.elf
```

```gdb
target remote :1234
```

Useful GDB inspection:

```gdb
p systemReady
p/x remainingEvents
```

## 11. Actual Debugging Results

The exercise was successfully built and executed on QEMU using the Cortex-M4 MPS2 AN386 platform.

Observed GDB results:

```text
p systemReady
$1 = 1

p/x remainingEvents
$2 = 0x0
```

These results confirm:

1. All three subsystem tasks set their event bits.
2. The startup task unblocked after all three bits were set.
3. The requested event bits were cleared.
4. `systemReady` became 1.
5. The startup task suspended itself.

The debugger subsequently showed FreeRTOS executing its Idle task. This was expected because the application tasks were delayed or suspended.

## 12. Key Learning Points

1. Event Groups synchronize multiple independent events.
2. Each event is represented by a bit.
3. `xEventGroupSetBits()` sets event bits.
4. `xEventGroupWaitBits()` waits for any or all requested bits.
5. `xClearOnExit` controls whether requested bits are cleared.
6. Event Groups do not provide mutual exclusion or priority inheritance.
7. Event Groups can be used for subsystem initialization and task synchronization.
8. Kernel source files must be included in the Makefile when their APIs are used.

**Topic 13 status: Completed and validated using QEMU and GDB.**