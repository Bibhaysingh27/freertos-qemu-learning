#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stdint.h>


uint32_t sharedcounter = 0;
uint32_t taskBExecutionCount = 0;
uint32_t taskAEffectivePriority = 0;
volatile uint32_t debugHold = 0;
SemaphoreHandle_t mutex;
TaskHandle_t taskAhandle;
TaskHandle_t taskBhandle;
TaskHandle_t taskChandle;

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();

    while(1)
    {
    }
}

void Task_A(void *pvParameters){
    (void)pvParameters;

        if(xSemaphoreTake(mutex,portMAX_DELAY) == pdPASS){
            sharedcounter++;
            xTaskNotifyGive(taskChandle);
            xTaskNotifyGive(taskBhandle);
            taskAEffectivePriority = uxTaskPriorityGet(NULL);
            debugHold = 1;

            while (debugHold == 1) {
                /* Hold Task_A here for GDB inspection */
            }
        
            xSemaphoreGive(mutex);
        }
        for (;;) 
        {
           vTaskDelay(pdMS_TO_TICKS(1000));
        }
    
}

void Task_B(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        taskBExecutionCount++;
    }
}

void Task_C(void *pvParameters){
    (void)pvParameters;

    while(1){
        if(ulTaskNotifyTake(pdTRUE, portMAX_DELAY) == pdTRUE){
            if(xSemaphoreTake(mutex,portMAX_DELAY) == pdTRUE){
                sharedcounter++;
                xSemaphoreGive(mutex);
            }
        }
        
    }
}



int main(void){
    mutex = xSemaphoreCreateMutex();

    if(mutex == NULL){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(Task_A,"taskA",256,NULL,1,&taskAhandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(Task_B,"taskB",256,NULL,2,&taskBhandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(Task_C,"taskC",256,NULL,3,&taskChandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    vTaskStartScheduler();

    while (1)
    {
        /* code */
    }
    
}