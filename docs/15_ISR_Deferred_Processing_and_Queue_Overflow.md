# Topic 15: Interrupt Design Patterns & Deferred Processing

## 1. Objective

Understand how to design interrupt-driven firmware using the deferred processing pattern.

The main objectives are:

- Keep Interrupt Service Routines (ISRs) short and predictable.
- Defer time-consuming processing from ISR context to task context.
- Understand ISR-to-task communication using FreeRTOS queues.
- Understand `xQueueSendFromISR()` and `xQueueReceive()`.
- Understand task unblocking and context switching from an ISR.
- Handle queue-full conditions without blocking the ISR.
- Understand producer-consumer rate mismatch and dropped data.

## 2. Why Deferred Processing?

An ISR executes in interrupt context and should complete as quickly as possible.

Performing lengthy operations inside an ISR can increase interrupt latency and delay other time-critical interrupts.

Examples of operations that should generally be deferred:

- Processing sensor data.
- Parsing received packets.
- Performing complex calculations.
- Updating application state.
- Logging and formatting data.

A better design is:

1. Hardware generates an interrupt.
2. ISR acknowledges the interrupt.
3. ISR captures the necessary information.
4. ISR sends the information to a queue.
5. A task receives the information.
6. The task performs the actual processing.

## 3. Deferred Processing Architecture

Hardware Timer → Timer ISR → FreeRTOS Queue → Sensor Task → Data Processing

The ISR is responsible only for capturing and forwarding the data.

The task performs the remaining processing outside interrupt context.

## 4. ISR-to-Task Communication Using FreeRTOS Queue

FreeRTOS provides separate APIs for task and ISR contexts.

| Task Context | ISR Context |
|---|---|
| `xQueueSend()` | `xQueueSendFromISR()` |
| `xQueueReceive()` | Not used to block inside an ISR |
| `xSemaphoreGive()` | `xSemaphoreGiveFromISR()` |
| `xTaskNotifyGive()` | `vTaskNotifyGiveFromISR()` |

Important points:

- Never use blocking FreeRTOS APIs inside an ISR.
- Use ISR-safe APIs such as `xQueueSendFromISR()`.
- An ISR must not wait for queue space.
- Queue operations from ISR context must respect interrupt priority restrictions.

## 5. Implementation

### Queue Creation

```c
QueueHandle_t sensorQueue = NULL;

void sensor_queue_init(void)
{
    sensorQueue = xQueueCreate(5, sizeof(uint32_t));

    if (sensorQueue == NULL)
    {
        while (1)
        {
            // Queue initialization failed
        }
    }
}
```

The queue has:

- Capacity: 5 elements.
- Element size: 4 bytes (`uint32_t`).
- Total data storage: 20 bytes, excluding queue control structures and allocation overhead.

### Sensor Task

```c
void SensorTask(void *pvParameters)
{
    uint32_t receivedData;

    (void)pvParameters;

    TIMER0_CTRL = TIMER_ENABLE |
                  TIMER_INT_ENABLE |
                  TIMER_PERIODIC_MODE;

    while (1)
    {
        if (xQueueReceive(sensorQueue,
                          &receivedData,
                          portMAX_DELAY) == pdTRUE)
        {
            // Process received data
        }
    }
}
```

`xQueueReceive()` blocks the task when the queue is empty.

`portMAX_DELAY` specifies the maximum blocking time supported by the FreeRTOS configuration.

The task becomes ready when data arrives in the queue.

### Timer ISR

```c
void Timer0_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    uint32_t sensorData = 100;

    TIMER0_INTSTATUS = 1U;

    if (xQueueSendFromISR(sensorQueue,
                          &sensorData,
                          &xHigherPriorityTaskWoken) != pdPASS)
    {
        droppedSensorReadings++;
    }

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
```

Important operations:

1. Clear the hardware interrupt status.
2. Capture the sensor data.
3. Send the data to the queue using `xQueueSendFromISR()`.
4. Check whether the queue operation succeeded.
5. Request a context switch if a higher-priority task was unblocked.

## 6. Understanding xHigherPriorityTaskWoken

The third parameter of `xQueueSendFromISR()` is used to determine whether a higher-priority task was unblocked by the queue operation.

Initially:

```c
BaseType_t xHigherPriorityTaskWoken = pdFALSE;
```

When a task is waiting to receive data from an empty queue, sending data can unblock that task.

If the unblocked task has a higher priority than the currently running task, FreeRTOS sets:

```c
xHigherPriorityTaskWoken = pdTRUE;
```

After sending the data:

```c
portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
```

This requests a context switch when necessary.

Important distinction:

`portYIELD_FROM_ISR()` does not directly perform the task context switch. It requests a switch, which is performed through PendSV in the Cortex-M FreeRTOS port.

## 7. PendSV Context Switching

On Cortex-M, FreeRTOS uses PendSV to perform task context switching.

The PendSV handler:

1. Saves the current task context.
2. Calls `vTaskSwitchContext()`.
3. Selects the next task.
4. Restores the selected task's context.
5. Returns execution to the selected task.

The Cortex-M hardware automatically stacks part of the exception context, including:

- R0-R3
- R12
- LR
- PC
- xPSR

The FreeRTOS Cortex-M port saves and restores the additional task context, including R4-R11 and EXC_RETURN.

## 8. Queue Full Condition

A queue has a fixed capacity.

For our implementation:

```c
sensorQueue = xQueueCreate(5, sizeof(uint32_t));
```

The queue can store a maximum of five elements.

When the queue is full, another call to:

```c
xQueueSendFromISR()
```

cannot insert additional data.

It returns `errQUEUE_FULL`, which is not equal to `pdPASS`.

The ISR must not wait for queue space.

Instead, the implementation handles the failure:

```c
if (xQueueSendFromISR(sensorQueue,
                      &sensorData,
                      &xHigherPriorityTaskWoken) != pdPASS)
{
    droppedSensorReadings++;
}
```

This keeps the ISR non-blocking.

## 9. Producer-Consumer Rate Mismatch

A producer-consumer rate mismatch occurs when data is generated faster than it is consumed.

For example:

- Producer: Timer ISR.
- Consumer: SensorTask.
- Queue capacity: 5 elements.

If the producer continuously generates data faster than the consumer processes it, the queue eventually becomes full.

The relationship is:

Producer rate > Consumer rate

When this condition persists, a finite queue eventually fills up and data may be dropped.

Possible solutions:

1. Increase queue capacity.
2. Improve consumer task processing speed.
3. Reduce producer frequency.
4. Use an appropriate buffering strategy.
5. Define an explicit data-loss policy.

Increasing queue capacity alone does not solve a sustained producer-consumer rate mismatch.

## 10. Practical Implementation: Queue Overflow Experiment

To reproduce queue overflow, the consumer task was deliberately slowed down.

```c
if (xQueueReceive(sensorQueue,
                  &receivedData,
                  portMAX_DELAY) == pdTRUE)
{
    // Process received data

    vTaskDelay(pdMS_TO_TICKS(1000));
}
```

The task delays for 1000 ms after receiving an item.

During this delay, Timer0 continues generating interrupts and the ISR continues attempting to insert readings into the queue.

The timer reload was changed from:

```c
#define TIMER_INTERVAL_100MS 2500000U
```

to:

```c
#define TIMER_INTERVAL_100MS 250000U
```

This was done to accelerate the experiment.

The exact interrupt interval depends on the actual timer clock frequency.

## 11. QEMU and GDB Validation

### Environment

- Target: Cortex-M4
- QEMU machine: `mps2-an386`
- RTOS: FreeRTOS
- Debugger: GDB Multiarch

### Build

```bash
make clean && make
```

### Start QEMU

```bash
qemu-system-arm -M mps2-an386 \
-kernel firmware.elf \
-nographic -monitor none \
-S -gdb tcp::1234
```

### Connect GDB

```bash
gdb-multiarch firmware.elf
```

```gdb
target remote :1234
```

### Inspect Queue State

```gdb
p sensorQueue->uxMessagesWaiting
p sensorQueue->uxLength
p droppedSensorReadings
```

### Verify Timer Reload

```gdb
x/wx 0x40000008
```

The updated reload register value was:

```text
0x0003d090
```

This corresponds to 250,000 decimal.

### Final Queue Overflow Observation

After allowing QEMU to execute freely and interrupting execution using Ctrl+C, GDB showed:

```text
p sensorQueue->uxMessagesWaiting
$4 = 5

p droppedSensorReadings
$5 = 1180
```

This confirms:

- Queue occupancy reached its maximum capacity of five.
- Additional queue insertion attempts failed.
- The ISR continued executing without waiting.
- Failed insertions were counted using `droppedSensorReadings`.

The observed dropped count is specific to that QEMU execution session.

## 12. Important Debugging Observations

During GDB debugging, the following behaviour was observed:

1. SensorTask initially blocked on `xQueueReceive()` because the queue was empty.
2. Timer0 generated an interrupt.
3. The ISR inserted sensor data into the queue.
4. FreeRTOS detected the waiting task and unblocked it.
5. `xHigherPriorityTaskWoken` became `pdTRUE`.
6. `portYIELD_FROM_ISR()` requested a context switch.
7. PendSV performed the task context switch.
8. SensorTask resumed and successfully received the queued value.

The successful receive was verified using:

```gdb
p receivedData
$9 = 100

p $r0
$10 = 1
```

At the instruction immediately after the `xQueueReceive()` call:

- `receivedData = 100`
- R0 = 1 (`pdTRUE`)

## 13. Key Takeaways

- ISRs should be short and predictable.
- Time-consuming processing should be deferred to tasks.
- Use `xQueueSendFromISR()` for ISR-to-task queue communication.
- Use `xQueueReceive()` in task context.
- `xHigherPriorityTaskWoken` indicates whether a higher-priority task was unblocked.
- `portYIELD_FROM_ISR()` requests a context switch.
- PendSV performs the Cortex-M task context switch.
- An ISR must never block waiting for queue space.
- Queue overflow should be handled explicitly.
- Producer-consumer rate mismatch can cause data loss.
- Queue capacity and task processing speed must be considered during firmware design.

## 14. Interview Questions

1. Why should an ISR be short?
2. What is deferred interrupt processing?
3. Why do we use `xQueueSendFromISR()` instead of `xQueueSend()`?
4. What is the purpose of `xHigherPriorityTaskWoken`?
5. What does `portYIELD_FROM_ISR()` do?
6. What is the role of PendSV in FreeRTOS?
7. What happens when an ISR sends data to a full queue?
8. Why should an ISR never wait for queue space?
9. What is producer-consumer rate mismatch?
10. How can we prevent or handle queue overflow?
11. What is the difference between task context and interrupt context?
12. Why is deferred processing useful in embedded firmware?

---

**Topic 15 completed: Interrupt Design Patterns & Deferred Processing.**