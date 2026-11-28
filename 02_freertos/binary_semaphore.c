#include<stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

SemaphoreHandle_t uartsemaphore;
TaskHandle_t uarthandle;
TaskHandle_t eventhandle;
uint32_t uartEventCount = 0;
uint32_t eventGenerateCount = 0;

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName){
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();

    while (1)
    {
    }
}

void UART_IRQHandler(void){
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(uartsemaphore, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void Uart_task(void *pvParameters){
    (void)pvParameters;

    while(1){
        if(xSemaphoreTake(uartsemaphore, portMAX_DELAY) == pdTRUE){
            uartEventCount++;
            //process the event
        } 
    }
}

void Event_task(void *pvParameters){
    (void)pvParameters;

    while(1){
        vTaskDelay(pdMS_TO_TICKS(2000));
        if(xSemaphoreGive(uartsemaphore) == pdTRUE){
            eventGenerateCount++;
        }
    }
}
int main(void){

    
    uartsemaphore = xSemaphoreCreateBinary();

    if(uartsemaphore == NULL){
        while (1){

        }
    }
    
    if( xTaskCreate(Uart_task,"Uart",256,NULL,2,&uarthandle) != pdPASS){
        while(1){

        }
    }

    if( xTaskCreate(Event_task,"Event",256,NULL,2,&eventhandle) != pdPASS){
        while(1){

        }
    }

    vTaskStartScheduler();

    while(1){
        //scheduler failed to start
    }

}