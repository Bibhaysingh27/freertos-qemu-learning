#include"FreeRTOS.h"
#include"task.h"
#include<stdint.h>
#include "event_groups.h"

#define SENSOR_READY   (1<<0)
#define DISPLAY_READY  (1<<1)
#define COMM_READY     (1<<2)

EventGroupHandle_t systemEvents;
TaskHandle_t sensorHandle;
TaskHandle_t displayHandle;
TaskHandle_t commHandle;
TaskHandle_t systemHandle;
volatile uint32_t systemReady = 0;
volatile EventBits_t remainingEvents;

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

void Sensor(void *pvParameters)
{
    (void)pvParameters;

    /* Simulate sensor initialization */
    vTaskDelay(pdMS_TO_TICKS(1000));

    /* Sensor initialization completed */
    xEventGroupSetBits(systemEvents, SENSOR_READY);

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void Display(void *pvParameters){
    (void)pvParameters;

    //Simulate display initialization
    vTaskDelay(pdMS_TO_TICKS(2000));

    //display initialization completed
    xEventGroupSetBits(systemEvents,DISPLAY_READY);

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    
}


void Comm(void *pvParameters){
    (void)pvParameters;

    vTaskDelay(pdMS_TO_TICKS(3000));

    xEventGroupSetBits(systemEvents,COMM_READY);

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    
}

void System_startup(void *pvParameters){
    (void)pvParameters;

    while (1)
    {
        xEventGroupWaitBits(
            systemEvents,
            SENSOR_READY | DISPLAY_READY | COMM_READY,
            pdTRUE,
            pdTRUE,
            portMAX_DELAY
        );

        remainingEvents = xEventGroupGetBits(systemEvents);
        systemReady = 1;

        vTaskSuspend(NULL);
    }
    
}


int main(void){
    systemEvents = xEventGroupCreate();

    if(systemEvents == NULL){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(Sensor,"Sensor Task",256,NULL,2,&sensorHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(Display,"Display Task",256,NULL,2,&displayHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(Comm,"Comm Task",256,NULL,2,&commHandle) != pdPASS){
        while (1)
        {
            /* code */
        }
        
    }

    if(xTaskCreate(System_startup,"System Startup Task",256,NULL,3,&systemHandle) != pdPASS){
        while (1)
        {

        }
        
    }

    vTaskStartScheduler();

    while (1)
    {
        /* Scheduler start not succesfull*/
    }
    

}