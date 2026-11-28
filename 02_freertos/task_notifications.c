#include"FreeRTOS.h"
#include"task.h"
#include<stdint.h>

TaskHandle_t consumerTaskHandle;
TaskHandle_t producerTaskHandle;
uint32_t receivedCount = 0;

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

void ProducerTask(void *pvParameters){
    (void)pvParameters;

    for(;;)
    {
        xTaskNotifyGive(consumerTaskHandle);
        xTaskNotifyGive(consumerTaskHandle);
        xTaskNotifyGive(consumerTaskHandle);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }

}

void ConsumerTask(void *pvParameters){
    (void)pvParameters;

    for(;;)
    {
        receivedCount = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
}


int main(void){

    if(xTaskCreate(ConsumerTask,"consumerTask",256,NULL,2,&consumerTaskHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
    }

    if(xTaskCreate(ProducerTask,"producerTask",256,NULL,2,&producerTaskHandle) != pdPASS){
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