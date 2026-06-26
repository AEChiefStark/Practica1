/** @file sys_main.c 
*   @brief Application main file
*   @date 11-Dec-2018
*   @version 04.07.01
*
*   This file contains an empty main function,
*   which can be used for the application.
*/

/* 
* Copyright (C) 2009-2018 Texas Instruments Incorporated - www.ti.com 
* 
* 
*  Redistribution and use in source and binary forms, with or without 
*  modification, are permitted provided that the following conditions 
*  are met:
*
*    Redistributions of source code must retain the above copyright 
*    notice, this list of conditions and the following disclaimer.
*
*    Redistributions in binary form must reproduce the above copyright
*    notice, this list of conditions and the following disclaimer in the 
*    documentation and/or other materials provided with the   
*    distribution.
*
*    Neither the name of Texas Instruments Incorporated nor the names of
*    its contributors may be used to endorse or promote products derived
*    from this software without specific prior written permission.
*
*  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS 
*  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT 
*  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
*  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT 
*  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, 
*  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT 
*  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
*  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
*  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
*  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE 
*  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*
*/


/* USER CODE BEGIN (0) */
/*
 Conclusión
 La asignación de tareas permite, seguir una secuencia de las funciones de acuerdo
 a la prioridad asignada,el scheduler es el planificador que dice cual de estas se ejecuta
 por su prioridad, el entorno de Hercules asigna la prioridad mas alta al numero mas alto.
 Cuando se ejecuta el programa empieza con el LED rapido cuya prioridad es de 4,
 se presiona el boton, pasa a la siguiente tarea, pero en esta misma la suspendo para que pueda
 entrar la lectura de ADC y la impresión, estas se vuelven a suspender
 de acuerdo al orden de prioridad y regresa a terminarse de ejecutar la tarea 2
 */
unsigned char adc[2] = {0};
unsigned char volts[1] = {0};
/* USER CODE END */

/* Include Files */

#include "sys_common.h"

/* USER CODE BEGIN (1) */
// Librerias incluidas de halcogen y FreeRTOS
#include "adc.h"
#include "gio.h"
#include "FreeRTOS.h"
#include "os_task.h"
#include "sci.h"a
#include <stdio.h>  // Necesaria para sprintf
/* USER CODE END */

/** @fn void main(void)
*   @brief Application main function
*   @note This function is empty by default.
*
*   This function is called after startup.
*   The user can use this function to implement the application.
*/

/* USER CODE BEGIN (2) */
// Funciones para tareas
void Led_Rapido(void *pvParameters);
void Led_Lento(void *pvParameters);
void vTaskSensor(void *pvParameters);
void vTaskMonitor(void *pvParameters);

void vApplicationIdleHook(void);

adcData_t adc_Data[1];     // adc_Data[1] es para un canal de ADC

float32 POT = 0;
float32 voltaje = 0;
int x = 0;
int y = 0;
int j = 0;

TaskHandle_t LedRapido;
TaskHandle_t Sensor;
TaskHandle_t Impresion_UART;
TaskHandle_t LedLento;
/* USER CODE END */

int main(void)
{
/* USER CODE BEGIN (3) */
    gioInit();
    adcInit();
    sciInit();
    _enable_IRQ();

    sciEnableNotification(scilinREG, SCI_RX_INT);
    sciReceive(scilinREG, 5, (unsigned char *)&adc[0]);

    // Creación de tareas con sus respectivas prioridades
    if(xTaskCreate(Led_Rapido, "Led_Rapido", configMINIMAL_STACK_SIZE, NULL, 4, &LedRapido) != pdTRUE)
    {
        while(1);
    }

    if(xTaskCreate(Led_Lento, "Led_Lento", configMINIMAL_STACK_SIZE, NULL, 3,&LedLento) != pdTRUE)
    {
        while(1);
    }

    if(xTaskCreate(vTaskSensor, "vTaskSensor", configMINIMAL_STACK_SIZE * 2, NULL, 2, &Sensor) != pdTRUE)
    {
        while(1);
    }

    if(xTaskCreate(vTaskMonitor, "vTaskMonitor", configMINIMAL_STACK_SIZE * 2, NULL, 1, &Impresion_UART) != pdTRUE)
    {
        while(1);
    }

    vTaskStartScheduler();
    while(1);

/* USER CODE END */

    return 0;
}


/* USER CODE BEGIN (4) */
void Led_Rapido(void *pvParameters)
{
    TickType_t xLastWakeTime;
    xLastWakeTime = xTaskGetTickCount();

    while(1)
    {
        x = 1;
        j = 0;

        // Bloqueo de tarea por 100ms reales, liberando el CPU
     if(abs(xLastWakeTime - xTaskGetTickCount())>= pdMS_TO_TICKS(100))
        {

        gioToggleBit(gioPORTA, 0);
        //vTaskDelay(pdMS_TO_TICKS(100));
        xLastWakeTime = xTaskGetTickCount();
        }

        if(gioGetBit(gioPORTA, 7))
            {
            gioSetBit(gioPORTA, 0, 0);
            vTaskSuspend(NULL); // Suspende esta misma tarea

            }

    }
}
void Led_Lento(void *pvParameters)
{
    TickType_t xLastWakeTime;
    xLastWakeTime = xTaskGetTickCount();


    while(1)
    {
        x = 2;

        // Bloqueo de tarea por 500ms reales, liberando el CPU
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(500));

        gioToggleBit(gioPORTA, 0);

        xLastWakeTime = xTaskGetTickCount();
        y++;

        if(y >= 10)
        {
            // Reanudación de todas las tareas del flujo
            vTaskResume(LedRapido);
            vTaskResume(Sensor);
            vTaskResume(Impresion_UART);
            y = 0;
        }

        if((gioGetBit(gioPORTA, 7)))
        {
            j++;
            if(j>1){
            vTaskSuspend(NULL);
            j = 0;
        }
      }
    }
}

void vTaskSensor(void *pvParameters)
{
    while(1)
    {
        x = 3;
        adcStartConversion(adcREG1, adcGROUP1);
        while((adcIsConversionComplete(adcREG1, adcGROUP1)) == 0);
        adcGetData(adcREG1, adcGROUP1, &adc_Data[0]);

        POT = (float32)(adc_Data[0].value);
        voltaje = POT * (3.3f / 4095.0f);
        volts[0] = (unsigned char)voltaje;

        vTaskSuspend(NULL); // Se suspende hasta recibir un nuevo resume de Led_Lento
    }
}

void vTaskMonitor(void *pvParameters)
{
    char txBuffer[32];
    int len;

    while(1)
    {
        x = 4;

        len = sprintf(txBuffer, "Voltaje: %.2f V\r\n", voltaje);
        sciSend(scilinREG, len, (unsigned char *)txBuffer);


        vTaskSuspend(NULL); // Se suspende hasta recibir un nuevo resume de Led_Lento
    }
}

void vApplicationIdleHook(void)
{

    TickType_t xLastWakeTime;
           xLastWakeTime = xTaskGetTickCount();

    while(1)
        {

    x = 5;



    if((abs(xLastWakeTime - xTaskGetTickCount())>= pdMS_TO_TICKS(5000)))
    {
        // Reanudación de todas las tareas del flujo
        vTaskResume(LedLento);

        xLastWakeTime = xTaskGetTickCount();
    }
  }
}
/* USER CODE END */
