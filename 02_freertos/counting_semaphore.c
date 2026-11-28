#include"FreeRTOS.h"
#include"task.h"
#include"semphr.h"


SemaphoreHandle_t sem;
TaskHandle_t generatorhandle;
TaskHandle_t processorhandle;
uint32_t generatedCount = 0;
uint32_t processedCount = 0;

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();

    while(1)
    {
    }
}

void Generator_Task(void* pvParameters){
    (void)pvParameters;

    while(1){
        vTaskDelay(pdMS_TO_TICKS(500));
        if(xSemaphoreGive(sem) == pdTRUE){
            generatedCount++;
        }
    }
}

void Processing_Task(void* pvParameters){
    (void)pvParameters;

    while(1){
        if(xSemaphoreTake(sem, portMAX_DELAY) == pdTRUE){
            processedCount++;
            vTaskDelay(pdMS_TO_TICKS(1500));
        }
        
    }
}

int main(void){
    sem = xSemaphoreCreateCounting(5,0);

    if(sem == NULL){
        while (1)
        {
            /* code */
        }
        
    }

    if( xTaskCreate(Generator_Task,"Generator",256,NULL,2,&generatorhandle) != pdPASS ){
        while(1){

        }
    }

    if( xTaskCreate(Processing_Task,"Processing",256,NULL,2,&processorhandle) != pdPASS ){
        while(1){

        }
    }

    vTaskStartScheduler();

    while (1)
    {
        /* scheduler fail to start */
    }
    
    return 0;
}