#include"FreeRTOS.h"
#include"semphr.h"
#include"task.h"
#include"stdint.h"


uint32_t sharedcounter = 0;
SemaphoreHandle_t mutex;
TaskHandle_t taskAhandle;
TaskHandle_t taskBhandle;

void Task_A(void *pvParameters){
    (void)pvParameters;

    while(1){
        if( xSemaphoreTake(mutex,portMAX_DELAY) == pdTRUE){
            sharedcounter++;
            xSemaphoreGive(mutex);
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

void Task_B(void *pvParameters){
    (void)pvParameters;

    while(1){
        if(xSemaphoreTake(mutex, portMAX_DELAY) == pdTRUE){
            sharedcounter++;
            xSemaphoreGive(mutex);
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

int main(void){
    mutex = xSemaphoreCreateMutex();

    if(mutex == NULL){
        while(1){

        }
    }

    if(xTaskCreate(Task_A,"taskA",256,NULL,2,&taskAhandle) == pdFAIL){
        while (1)
        {
            /* code */
        }
        
    }
    if(xTaskCreate(Task_B,"taskB",256,NULL,2,&taskBhandle) == pdFAIL){
        while (1)
        {
            /* code */
        }
        
    }

    vTaskStartScheduler();

    while(1){
        //scheduler failed to start
    }
    
}