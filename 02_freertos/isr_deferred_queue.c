#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include<stdint.h>


#define TIMER0_BASE 0x40000000UL

#define TIMER0_CTRL         (*(volatile uint32_t *)(TIMER0_BASE + 0x00))
#define TIMER0_VALUE        (*(volatile uint32_t *)(TIMER0_BASE + 0x04))
#define TIMER0_RELOAD       (*(volatile uint32_t *)(TIMER0_BASE + 0x08))
#define TIMER0_INTSTATUS    (*(volatile uint32_t *)(TIMER0_BASE + 0x0C))

#define NVIC_ISER0           (*(volatile uint32_t *)0xE000E100UL)
#define TIMER0_IRQ          8U

#define NVIC_IPR_BASE       0xE000E400UL
#define NVIC_IPR_TIMER0     (*(volatile uint8_t *)(NVIC_IPR_BASE + TIMER0_IRQ))
#define TIMER0_NVIC_PRIORITY    0x60U   

#define TIMER_ENABLE        (1u << 0)
#define TIMER_INT_ENABLE    (1u << 3)
#define TIMER_PERIODIC_MODE (1U << 1)

#define TIMER_INTERVAL_100MS 250000U

QueueHandle_t sensorQueue = NULL;
TaskHandle_t SensorTaskHandle = NULL;
volatile uint32_t droppedSensorReadings = 0;


void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName){
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();
    while (1)
    {
        /* code */
    }   

}

void timer0_init(void){
    
    TIMER0_CTRL = 0U;

    TIMER0_RELOAD = TIMER_INTERVAL_100MS;

    TIMER0_INTSTATUS = 1U;

    NVIC_IPR_TIMER0 = TIMER0_NVIC_PRIORITY;

    NVIC_ISER0 = (1U << TIMER0_IRQ);

}
void sensor_queue_init(void){
    sensorQueue = xQueueCreate(5, sizeof(uint32_t));

    if(sensorQueue == NULL){
        while (1)
        {
            //Failed to init queue
        }
        
    }
}

void SensorTask(void *pvParameters){

    uint32_t receivedData;

    (void)pvParameters;

    TIMER0_CTRL = TIMER_ENABLE | TIMER_INT_ENABLE | TIMER_PERIODIC_MODE;

    while (1)
    {
        if(xQueueReceive(sensorQueue,&receivedData,portMAX_DELAY) == pdTRUE){
            //process received data
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
    
}

void Timer0_IRQHandler(void){
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    uint32_t sensorData = 100;

    TIMER0_INTSTATUS = 1U;

    if( xQueueSendFromISR(sensorQueue,&sensorData,&xHigherPriorityTaskWoken) != pdPASS){

            droppedSensorReadings++;
        
    }

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

}


int main(){
    
    sensor_queue_init();
    
    if(xTaskCreate(SensorTask,"SensorTask",256,NULL,2,&SensorTaskHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    timer0_init();

    vTaskStartScheduler();

    while (1)
    {
        //scheduler didn't start correctly
    }
    

}