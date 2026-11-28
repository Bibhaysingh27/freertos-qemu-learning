#include"FreeRTOS.h"
#include"task.h"
#include<stdint.h>

//memory-mapped register definitions
#define TIMER0_BASE       0x40000000UL
#define TIMER0_CTRL       (*(volatile uint32_t *)(TIMER0_BASE + 0x00))
#define TIMER0_VALUE      (*(volatile uint32_t *)(TIMER0_BASE + 0x04))
#define TIMER0_RELOAD     (*(volatile uint32_t *)(TIMER0_BASE + 0x08))
#define TIMER0_INTSTATUS  (*(volatile uint32_t *)(TIMER0_BASE + 0x0C))

//NVIC definitions
#define NVIC_ISER0        (*(volatile uint32_t *)0xE000E100UL)             //From ARM M4 Documentation
#define TIMER0_IRQ        8U                                              //From QEMU documentation
#define NVIC_IPR_TIMER0         (*(volatile uint8_t *)0xE000E408UL)        //NVIC IPR Base 0xE000E400
#define TIMER0_NVIC_PRIORITY    0x60U                                      //TIMER 0 IRQ 8

#define TIMER_ENABLE        (1U << 0)
#define TIMER_INT_ENABLE    (1U << 3)

#define TIMER_INTERVAL_100MS 2500000U

//Priority Bits
//volatile uint8_t originalPriority;
//volatile uint8_t implementedPriorityMask;

TaskHandle_t sensorTaskHandle = NULL;
volatile uint32_t sensorNotificationCount = 0;

void vApplicationStackOverflowHook(
    TaskHandle_t xTask,
    char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();

    while (1)
    {
    }
}

void timer0_init(void)
{
    // Disable Timer 0 before configuring its registers.
    TIMER0_CTRL = 0U;

    // Configure reload value.
    TIMER0_RELOAD = TIMER_INTERVAL_100MS;

    // Clear pending timer interrupt status.
    TIMER0_INTSTATUS = 1U;

    // Save current NVIC priority.
    //originalPriority = NVIC_IPR_TIMER0;

    // Test implemented priority bits.
    //NVIC_IPR_TIMER0 = 0xFFU;
    //implementedPriorityMask = NVIC_IPR_TIMER0;

    // Restore original priority.
    //NVIC_IPR_TIMER0 = originalPriority;

    // Configure Timer 0 interrupt priority.
    NVIC_IPR_TIMER0 = TIMER0_NVIC_PRIORITY;

    // Enable Timer 0 interrupt in NVIC.
    NVIC_ISER0 = (1U << TIMER0_IRQ);
}

void Timer0_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    //Acknowledge the interrupt(write 1 to clear)
    TIMER0_INTSTATUS = 1U;

    //Notify the sensor processing task
    vTaskNotifyGiveFromISR(sensorTaskHandle,&xHigherPriorityTaskWoken);

    //request context switch
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void SensorTask(void *pvParameters){
    (void)pvParameters;

    TIMER0_CTRL = TIMER_ENABLE | TIMER_INT_ENABLE;

    while (1)
    {
        //Wait Until Timer 0 sends a notification
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        sensorNotificationCount++;
    }
    
}

int main(void){

    if(xTaskCreate(SensorTask,"SensorTask",256,NULL,2,&sensorTaskHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }
    timer0_init();

    vTaskStartScheduler();

    while (1)
    {
        /* code */
    }
    
}