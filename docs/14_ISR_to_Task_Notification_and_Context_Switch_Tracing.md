
# Topic 14: ISR-to-Task Notification and Cortex-M4 Context Switch Tracing

## Objective

Implement and debug an interrupt-driven task notification mechanism using a hardware timer interrupt on a Cortex-M4 platform running FreeRTOS.

The objective was to understand the complete execution flow from a hardware interrupt to waking a blocked task, triggering PendSV, performing a context switch, selecting the next task, and restoring its CPU context.

This exercise involved both firmware implementation and instruction-level debugging using GDB and QEMU.

---

## 1. Hardware and Environment

### Platform

- QEMU: `mps2-an386`
- CPU: ARM Cortex-M4
- FreeRTOS: V10.4.3
- Compiler: ARM GCC
- Debugger: GDB Multiarch
- Clock assumption used for timer calculation: 25 MHz

### Timer

CMSDK APB Timer0 was used as the interrupt-generating peripheral.

| Register | Address | Purpose |
|---|---|---|
| CTRL | `0x40000000` | Timer control |
| VALUE | `0x40000004` | Current timer value |
| RELOAD | `0x40000008` | Timer reload value |
| INTSTATUS | `0x4000000C` | Interrupt status |

### NVIC

| Register | Address | Purpose |
|---|---|---|
| NVIC ISER0 | `0xE000E100` | Enable IRQ |
| Timer0 IRQ | `8` | Timer interrupt number |
| Timer0 Priority | `0xE000E408` | IRQ priority register |

Timer0 interrupt priority was configured as:

```c
#define TIMER0_NVIC_PRIORITY 0x60U
```

FreeRTOS syscall interrupt priority threshold:

```c
configMAX_SYSCALL_INTERRUPT_PRIORITY = 0x50
```

The Timer0 priority was selected to permit calling FreeRTOS ISR-safe APIs.

---

## 2. Timer Configuration

Timer0 was configured to generate periodic interrupts.

The reload value used was:

```c
#define TIMER_INTERVAL_100MS 2500000U
```

Assuming a 25 MHz timer clock:

\[
\frac{2,500,000}{25,000,000} = 0.1\text{ seconds}
\]

Therefore, the timer interval was approximately 100 ms under the clock assumption used for this exercise.

### Timer Initialization

The timer initialization involved:

1. Disabling the timer.
2. Configuring the reload value.
3. Clearing the pending timer interrupt.
4. Configuring the NVIC interrupt priority.
5. Enabling Timer0 IRQ in the NVIC.

The timer was enabled from `SensorTask` before the task entered its notification wait.

---

## 3. ISR-to-Task Notification Implementation

The Timer0 ISR used the FreeRTOS ISR-safe task notification API.

```c
void Timer0_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    TIMER0_INTSTATUS = 1U;

    vTaskNotifyGiveFromISR(
        sensorTaskHandle,
        &xHigherPriorityTaskWoken
    );

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
```

### ISR responsibilities

The ISR performed the following operations:

1. Cleared the timer interrupt status.
2. Notified `SensorTask`.
3. Checked whether the notification caused a higher-priority task to become ready.
4. Requested a context switch if required.

### Why use `vTaskNotifyGiveFromISR()`?

Task notifications provide a lightweight mechanism for signaling a task directly without requiring a separate semaphore object.

The notification is associated with the receiving task.

The ISR-safe API is required because the notification originates from interrupt context.

### Why use `portYIELD_FROM_ISR()`?

When the notification wakes a task that should run immediately because it has a higher priority than the currently running task, the ISR requests a context switch.

The actual context switch is performed through PendSV after the interrupt handling sequence.

---

## 4. SensorTask

The task waits for a notification from Timer0.

```c
void SensorTask(void *pvParameters)
{
    (void)pvParameters;

    TIMER0_CTRL = TIMER_ENABLE | TIMER_INT_ENABLE;

    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        sensorNotificationCount++;
    }
}
```

### Task behavior

1. Timer0 is enabled.
2. The task waits indefinitely for a notification.
3. The timer interrupt generates a notification.
4. The task becomes ready.
5. The task resumes execution.
6. The notification count is consumed.
7. The task increments its counter.

### `ulTaskNotifyTake()`

```c
ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
```

- `pdTRUE` clears the notification count to zero when the notification is taken.
- `portMAX_DELAY` allows the task to wait indefinitely when configured to support indefinite blocking.
- The task blocks until a notification becomes available.

---

## 5. ISR Notification and Task State Transition

During GDB tracing, the notification API was examined.

The receiving task's notification state was observed transitioning from:

```text
taskWAITING_NOTIFICATION
```

to:

```text
taskNOTIFICATION_RECEIVED
```

The task was removed from the blocked state and placed into the ready state.

The ISR notification API evaluated whether the awakened task should preempt the currently running task.

The variable:

```c
xHigherPriorityTaskWoken
```

was observed becoming `pdTRUE` during the trace.

This indicated that a context switch should be requested after the ISR completes.

---

## 6. PendSV Request

The ISR requested a context switch through the PendSV mechanism.

PendSV is a software-pended exception commonly used by FreeRTOS on Cortex-M processors to perform context switching.

The PendSV request involves the System Control Block Interrupt Control and State Register:

```text
SCB ICSR = 0xE000ED04
```

The PendSV set-pending bit is:

```text
PENDSVSET = bit 28
```

During GDB tracing, the following assembly sequence was examined:

```asm
ldr r3, [pc, #28]
mov.w r2, #268435456
str r2, [r3, #0]
dsb sy
isb sy
```

The value:

```text
0x10000000
```

corresponds to bit 28 of the SCB ICSR register.

This requests PendSV.

### DSB and ISB

- `DSB` — Data Synchronization Barrier.
- `ISB` — Instruction Synchronization Barrier.

These instructions provide processor synchronization around system-level operations.

---

## 7. PendSV Handler

The Cortex-M4 FreeRTOS port implements context switching in:

```text
FreeRTOS-Kernel/portable/GCC/ARM_CM4F/port.c
```

The handler examined during debugging was:

```c
xPortPendSVHandler
```

The handler performs the following high-level operations:

1. Capture the outgoing task's PSP.
2. Save software-managed registers.
3. Store the updated stack pointer into the outgoing task's TCB.
4. Mask kernel-aware interrupts using BASEPRI.
5. Call `vTaskSwitchContext()`.
6. Restore BASEPRI.
7. Retrieve the incoming task's saved stack pointer.
8. Restore registers.
9. Restore PSP.
10. Return from the exception.

---

## 8. Process Stack Pointer (PSP)

At the beginning of the PendSV handler, the PSP was captured using:

```asm
mrs r0, psp
```

The PSP contains the current stack pointer for the task context.

During the trace, the captured PSP was:

```text
0x20000738
```

This address represented the outgoing task's stack position at that point in execution.

The Cortex-M exception mechanism automatically saves part of the exception context, while FreeRTOS saves the additional software-managed registers.

---

## 9. Saving the Outgoing Task Context

The following instruction was examined:

```asm
stmdb r0!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
```

### STMDB

`STMDB` means:

- Store Multiple
- Decrement Before

The `!` indicates write-back of the updated address into `r0`.

The instruction saved:

- `r4`
- `r5`
- `r6`
- `r7`
- `r8`
- `r9`
- `r10`
- `r11`
- `lr`

Total registers:

\[
9 \times 4 = 36\text{ bytes}
\]

During the trace:

| Stage | r0 |
|---|---|
| Before register save | `0x20000738` |
| After register save | `0x20000714` |

The pointer was decremented by:

```text
0x24 bytes
```

The updated pointer represented the new saved stack position.

---

## 10. Task Control Block (TCB)

The current task pointer is maintained by FreeRTOS through:

```c
pxCurrentTCB
```

During GDB tracing:

```gdb
info address pxCurrentTCB
```

The symbol was found at:

```text
0x2000000c
```

The pointer stored at this location was examined.

During the trace, the selected/current TCB address was:

```text
0x20000778
```

The TCB's first field in the examined FreeRTOS implementation was:

```c
pxTopOfStack
```

The TCB's saved stack pointer is used by FreeRTOS to restore the task's context when the task is selected to run.

### Saving the outgoing stack pointer

The following assembly instruction was examined:

```asm
str r0, [r2, #0]
```

Conceptually:

```c
*(uint32_t *)r2 = r0;
```

The updated stack pointer was written into the TCB.

The relationship was:

```text
TCB address
    |
    +--> pxTopOfStack
             |
             +--> Saved task stack pointer
```

---

## 11. BASEPRI and Critical Section

During PendSV, FreeRTOS uses BASEPRI to mask interrupts at or below the configured kernel interrupt masking threshold.

The assembly sequence examined was:

```asm
mov.w r0, #0x50
msr BASEPRI, r0
dsb sy
isb sy
```

The value:

```text
BASEPRI = 0x50
```

was observed during the scheduler's critical section.

This prevents interrupts that could interfere with kernel-critical operations, while permitting higher-urgency interrupts according to the Cortex-M priority configuration.

After task selection, BASEPRI was restored:

```asm
mov.w r0, #0
msr BASEPRI, r0
```

During GDB tracing, BASEPRI was confirmed to return to:

```text
0x00000000
```

---

## 12. vTaskSwitchContext()

The scheduler function examined was:

```c
vTaskSwitchContext()
```

Source:

```text
FreeRTOS-Kernel/tasks.c
```

### Scheduler suspended check

The variable was inspected:

```gdb
p uxSchedulerSuspended
```

Observed value:

```text
0
```

Therefore, the scheduler was not suspended and proceeded with normal task selection.

### Scheduler task-selection process

The scheduler proceeded through:

1. Scheduler-suspended check.
2. Pending-yield handling.
3. Stack-overflow checking.
4. Ready-task selection.
5. Updating the current task pointer.
6. Returning to the PendSV handler.

The task-selection macro examined was:

```c
taskSELECT_HIGHEST_PRIORITY_TASK();
```

This macro selects the next task from the ready lists according to FreeRTOS scheduling rules.

### Selected TCB

The current task pointer was inspected:

```gdb
p pxCurrentTCB
```

Observed:

```text
0x20000778
```

The selected task's TCB was located at that address during this execution.

---

## 13. Returning from vTaskSwitchContext()

The scheduler function returned through its compiler-generated epilogue.

The instructions examined included:

```asm
adds r7, #24
mov sp, r7
pop {r7, pc}
```

The epilogue restored the function's stack frame and returned to the PendSV handler.

The return address was associated with the PendSV handler's continuation after the call to `vTaskSwitchContext()`.

---

## 14. Restoring the Incoming Task's Context

After `vTaskSwitchContext()` returned, PendSV continued the context restoration sequence.

The following instructions were examined:

```asm
ldr r1, [r3, #0]
ldr r0, [r1, #0]
```

The first instruction retrieved the current TCB pointer.

The second instruction retrieved the saved stack pointer from the TCB's first field.

During the trace:

```text
r1 = 0x20000778
r0 = 0x20000724
```

The saved stack pointer was:

```text
0x20000724
```

This was the incoming task's saved stack pointer during the observed execution.

---

## 15. Restoring Registers

The following instruction was examined:

```asm
ldmia.w r0!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
```

### LDMIA

`LDMIA` means:

- Load Multiple
- Increment After

The `!` indicates write-back of the updated pointer.

The instruction restored:

- `r4`
- `r5`
- `r6`
- `r7`
- `r8`
- `r9`
- `r10`
- `r11`
- `lr`

After the restore:

```text
r0 = 0x20000748
```

The pointer advanced by:

\[
9 \times 4 = 36\text{ bytes}
\]

This was the inverse of the earlier software register-save operation.

---

## 16. Floating-Point Context Check

The instruction examined was:

```asm
tst.w lr, #16
```

This tests bit 4 of LR.

The result determines whether the additional floating-point context restoration path is needed in this Cortex-M4F FreeRTOS port.

The conditional instruction was:

```asm
vldmiaeq r0!, {s16-s31}
```

The `EQ` condition means the instruction executes only if the Zero flag is set.

During our trace, the conditional floating-point restoration instruction was skipped.

This was specific to the context and exception-return state observed during this execution.

---

## 17. MSP and PSP

Cortex-M processors use two stack pointers:

| Stack | Purpose |
|---|---|
| MSP | Main Stack Pointer |
| PSP | Process Stack Pointer |

FreeRTOS task execution normally uses PSP.

Exception handlers execute using MSP.

During context switching:

- The outgoing task's PSP is captured.
- Its software-managed registers are saved.
- Its saved PSP is recorded in the TCB.
- The scheduler selects the next task.
- The incoming task's saved PSP is retrieved.
- Its registers are restored.
- PSP is updated.
- Exception return resumes the task.

This allows each FreeRTOS task to maintain its own execution context.

---

## 18. Thumb-State Bit

During the trace, return addresses such as:

```text
0x00001589
```

were observed.

Cortex-M executes Thumb instructions only.

Bit 0 of branch-target representations indicates Thumb state.

The aligned instruction address and the Thumb-state indication must be distinguished when inspecting function pointers, branch targets and exception-return values.

The exception-return value:

```text
0xFFFFFFFD
```

is not an ordinary function return address. It encodes exception-return behavior, including stack selection and return mode.

---

## 19. GDB Commands Used

### Breakpoints

```gdb
break xPortPendSVHandler
break vTaskSwitchContext
```

### Continue execution

```gdb
continue
```

### Single instruction stepping

```gdb
stepi
```

### Source-level stepping

```gdb
step
next
```

### Inspect registers

```gdb
info registers
```

### Inspect individual registers

```gdb
p $r0
p $r1
p $r2
p $lr
p $psp
p $msp
p $basepri
```

### Inspect current task pointer

```gdb
p pxCurrentTCB
```

### Inspect symbol address

```gdb
info address pxCurrentTCB
```

### Inspect memory

```gdb
x/wx 0x20000778
```

### Inspect breakpoints

```gdb
info breakpoints
```

---

## 20. Complete Execution Flow

```text
Timer0 peripheral
       |
       v
Timer0 IRQ
       |
       v
Timer0_IRQHandler()
       |
       v
vTaskNotifyGiveFromISR()
       |
       v
Task notification state updated
       |
       v
SensorTask moved to Ready state
       |
       v
xHigherPriorityTaskWoken = pdTRUE
       |
       v
portYIELD_FROM_ISR()
       |
       v
PendSV requested via SCB ICSR
       |
       v
PendSV exception
       |
       v
Capture outgoing PSP
       |
       v
Save r4-r11 and LR
       |
       v
Save PSP in outgoing TCB
       |
       v
BASEPRI masking
       |
       v
vTaskSwitchContext()
       |
       v
Select next ready task
       |
       v
Update pxCurrentTCB
       |
       v
Restore BASEPRI
       |
       v
Retrieve incoming task's PSP
       |
       v
Restore r4-r11 and LR
       |
       v
Restore PSP
       |
       v
Exception return
       |
       v
Incoming task resumes
```

---

## 21. Key Learnings

- Hardware interrupts can communicate with RTOS tasks using ISR-safe APIs.
- Task notifications provide lightweight signaling between interrupt context and task context.
- `vTaskNotifyGiveFromISR()` can unblock a task.
- `xHigherPriorityTaskWoken` indicates whether the ISR has awakened a higher-priority task requiring a context switch.
- PendSV is commonly used by FreeRTOS on Cortex-M to perform context switching.
- Cortex-M hardware automatically saves part of the exception context.
- FreeRTOS saves the remaining software-managed registers.
- Each task maintains its own stack.
- The TCB stores the saved stack pointer.
- `pxCurrentTCB` identifies the current task's TCB.
- `BASEPRI` is used to protect kernel-critical operations.
- `vTaskSwitchContext()` selects the next ready task.
- PendSV restores the selected task's saved context.
- GDB instruction-level tracing can reveal the actual RTOS context-switch mechanism.

---

## Conclusion

This exercise implemented and traced an interrupt-driven task notification mechanism using a hardware timer on a Cortex-M4 running FreeRTOS.

The complete execution flow was examined using QEMU and GDB, including the Timer0 ISR, task notification, task state transition, PendSV request, outgoing task context save, scheduler task selection, incoming task context restoration, and exception-return path.

The exercise provided hands-on understanding of interrupt-to-task communication, FreeRTOS scheduling, Cortex-M exception handling, stack management, TCB internals, BASEPRI masking, and context switching at the assembly level.
