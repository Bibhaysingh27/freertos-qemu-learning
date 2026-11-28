#include"FreeRTOS.h"
#include"task.h"
#include"semphr.h"
#include<stdint.h>


SemaphoreHandle_t binarySem;
TaskHandle_t taskAHandle;
TaskHandle_t taskBHandle;
TaskHandle_t taskCHandle;
uint32_t sharedCounter = 0;
uint32_t taskBexecutioncounter = 0;
uint32_t debugHold = 0;
uint32_t taskAEffectivePriority = 0;


void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();

    while (1) {}
}

void Task_A(void *pvParameters){
    (void)pvParameters;

    if(xSemaphoreTake(binarySem,portMAX_DELAY) == pdTRUE){
        sharedCounter++;
        xTaskNotifyGive(taskCHandle);
        xTaskNotifyGive(taskBHandle);
        taskAEffectivePriority = uxTaskPriorityGet(NULL);
        debugHold = 1;
        while (debugHold == 1)
        {
            /* Keep in Task A for debug */
        }
        xSemaphoreGive(binarySem);
    }
    for (;;) 
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    
}

void Task_B(void *pvParameters){
    (void)pvParameters;

    for(;;){
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        taskBexecutioncounter++;
        for(volatile uint32_t i = 0; i < 1000000; i++){

        }
    }
    
}

void Task_C(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (xSemaphoreTake(binarySem, portMAX_DELAY) == pdTRUE)
        {
            sharedCounter++;

            xSemaphoreGive(binarySem);
        }
    }
}



int main(void){
    binarySem = xSemaphoreCreateBinary();

    if(binarySem == NULL){
        while (1)
        {
            /* code */
        }
    }

    xSemaphoreGive(binarySem);

    if(xTaskCreate(Task_A,"taskA",256,NULL,1,&taskAHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(Task_B,"taskB",256,NULL,2,&taskBHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(Task_C,"taskC",256,NULL,3,&taskCHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    vTaskStartScheduler();

    while (1)
    {
        /* scheduler didnot start correctly */
    }
    

}