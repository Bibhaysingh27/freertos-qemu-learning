#include <stdint.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

typedef struct
{
    uint16_t sensor_id;
    uint32_t timestamp;
    int16_t temperature;
} SensorData;

QueueHandle_t sensorQueue;
TaskHandle_t producerHandle;
TaskHandle_t consumerHandle;
uint32_t queueSendFailures = 0;

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();

    while (1)
    {
    }
}

void Producer_Task(void *pvParameters)
{
    (void)pvParameters;
    while(1){
        SensorData sensor;
        sensor.sensor_id = 1;
        sensor.timestamp = 100;
        sensor.temperature = 25;

        if( xQueueSend(sensorQueue, &sensor, pdMS_TO_TICKS(100)) == pdPASS ){
            
        }
        else{
            queueSendFailures++;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void Consumer_Task(void *pvParameters){

    (void)pvParameters;
    while(1){
        
        SensorData receivedsensor;

        if (xQueueReceive(sensorQueue, &receivedsensor, portMAX_DELAY) == pdPASS){
            
            if(receivedsensor.sensor_id == 1){
                receivedsensor.temperature += 2;
            }
            else{
                //Wrong sensor_id_passed.
            }
        }
        
    }
}

int main(void)
{
    sensorQueue = xQueueCreate(10, sizeof(SensorData));

    if(sensorQueue == NULL){
        while(1){

        }
    }

    if( xTaskCreate(Producer_Task, "Producer", 256, NULL, 2, &producerHandle) != pdPASS ){
        while(1);
    }

    if( xTaskCreate(Consumer_Task, "Consumer", 256, NULL, 2, &consumerHandle) != pdPASS){
        while(1);
    }

    vTaskStartScheduler();

    while(1){

    }
}