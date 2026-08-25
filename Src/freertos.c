/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
    #include "def.h"
    #include "telemetry.h"
    #include "yrt_api.h"
    #include "usbd_cdc_if.h"
    #include <string.h>
   #include "ebyte_e22.h" 

    extern SPI_HandleTypeDef hspi1;
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
   char live_tlc_buffer[300];  // TLC verisini izlemek için
   char live_fyuk_buffer[300]; // FYUK verisini izlemek için
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TelemetryTask */
osThreadId_t TelemetryTaskHandle;
const osThreadAttr_t TelemetryTask_attributes = {
  .name = "TelemetryTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal7,
};
/* Definitions for EbyteTask */
osThreadId_t EbyteTaskHandle;
const osThreadAttr_t EbyteTask_attributes = {
  .name = "EbyteTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for usbMutex */
osMutexId_t usbMutexHandle;
const osMutexAttr_t usbMutex_attributes = {
  .name = "usbMutex"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTelemetryTask(void *argument);
void StartEbyteTask(void *argument);

extern void MX_USB_DEVICE_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* creation of usbMutex */
  usbMutexHandle = osMutexNew(&usbMutex_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of TelemetryTask */
  TelemetryTaskHandle = osThreadNew(StartTelemetryTask, NULL, &TelemetryTask_attributes);

  /* creation of EbyteTask */
  EbyteTaskHandle = osThreadNew(StartEbyteTask, NULL, &EbyteTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* init code for USB_DEVICE */
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTelemetryTask */
/**
* @brief Function implementing the TelemetryTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTelemetryTask */
void StartTelemetryTask(void *argument)
{
  /* USER CODE BEGIN StartTelemetryTask */
     Config_Init();
    
      
      YRT_RFM98_DEV rfm98_dev;
      rfm98_dev.hspi = &hspi1;
      
      
      rfm98_dev.nss_port = SPI1_NSS_GPIO_Port;
      rfm98_dev.nss_pin = SPI1_NSS_Pin;
      rfm98_dev.rst_port = RESET_RFM98W_GPIO_Port;
      rfm98_dev.rst_pin = RESET_RFM98W_Pin;
      rfm98_dev.dio0_port = GPIOC; 
      rfm98_dev.dio0_pin = GPIO_PIN_4;
      
      // sysConfigden gelen ayarlar
      rfm98_dev.frequency = (float)sysConfig.lora_frequency;
      rfm98_dev.spreading_factor = sysConfig.lora_spreading_factor;
      rfm98_dev.bandwidth = sysConfig.lora_bandwidth;
      rfm98_dev.power = sysConfig.lora_power;
      rfm98_dev.mode = YRT_TM_MODE_RX; //dinleme modu alıyoruz
      
      // modülü başlat
      YRT_RFM98_Init(&rfm98_dev);
      YRT_RFM98_Config(&rfm98_dev);
  uint32_t last_usb_heartbeat = osKernelGetTickCount();
  /* Infinite loop */
  for(;;)
  {

        // PC4 pini veya doğrudan SPI üzerinden bayrak sorgulama:
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_4) == GPIO_PIN_SET || (LoRa_read(&myLoRa, RegIrqFlags) & 0x40) != 0) 
        {
            uint8_t rxBuffer[56] = {0};
            char usbBuffer[1024] = {0};

            // spiden veriyi çekiyoruz 56bytelik
            if (YRT_RFM98_ReceivePacket(rxBuffer, 56) == YRT_OK) 
            {
                // verileri alıp crc hesaplayacak ve usbBuffer içine ascii olarak yazacak
                if (Telemetry_ProcessPacket(rxBuffer, usbBuffer)) 
                {
                    osMutexAcquire(usbMutexHandle, osWaitForever); // kilitle
                    // usbyte ascii string'i fırlat
                    CDC_Transmit_FS((uint8_t*)usbBuffer, strlen(usbBuffer));
                    osDelay(1);
                    osMutexRelease(usbMutexHandle); // kilidi aç
                }
                else
                {
                    char errMsg[] = "hata: crc uyusmuyor ya da nan inf veri var\n";
                    osMutexAcquire(usbMutexHandle, osWaitForever);
                    CDC_Transmit_FS((uint8_t*)errMsg, strlen(errMsg));
                    osMutexRelease(usbMutexHandle);
                }
                last_usb_heartbeat = osKernelGetTickCount();
            }
        }
        
          //baglanti testi
        if (osKernelGetTickCount() - last_usb_heartbeat >= 1000)
        {
            char testMsg[] = "usb aktif ama loradan veri yok\n";
            osMutexAcquire(usbMutexHandle, osWaitForever);
            CDC_Transmit_FS((uint8_t*)testMsg, strlen(testMsg));
            osMutexRelease(usbMutexHandle);
            last_usb_heartbeat = osKernelGetTickCount();
        }

        osDelay(1); 

  }
  /* USER CODE END StartTelemetryTask */
}

/* USER CODE BEGIN Header_StartEbyteTask */
/**
* @brief Function implementing the EbyteTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartEbyteTask */
void StartEbyteTask(void *argument)
{
  /* USER CODE BEGIN StartEbyteTask */

       
      E22_HandleTypeDef ebyte_dev;
      ebyte_dev.hspi = &hspi2; // spi2deydi ebyte
      
      // pin tanımlamaları
      ebyte_dev.nss_port  = SPI2_NSS_GPIO_Port;
      ebyte_dev.nss_pin   = SPI2_NSS_Pin;
      ebyte_dev.busy_port = E22_BUSY_GPIO_Port;
      ebyte_dev.busy_pin  = E22_BUSY_Pin;
      ebyte_dev.rst_port  = RST_E22_900_GPIO_Port;
      ebyte_dev.rst_pin   = RST_E22_900_Pin;
      
      // kesme pini
      ebyte_dev.dio1_port = E22_DIO1_GPIO_Port;
      ebyte_dev.dio1_pin  = E22_DIO1_Pin;
      
      // rf wsitch pinleri
      ebyte_dev.rxen_port = E22_RXEN_GPIO_Port;
      ebyte_dev.rxen_pin  = E22_RXEN_Pin;
      ebyte_dev.txen_port = E22_TXEN_GPIO_Port;
      ebyte_dev.txen_pin  = E22_TXEN_Pin;
      
      // configler
      ebyte_dev.frequency = 868000000; // 868 MHz 
      ebyte_dev.tx_power  = 22;        // 22 dBm Maksimum Güç
      ebyte_dev.sf        = 9;         // Spreading Factor (Menzil için)
      ebyte_dev.bw        = 4;         // Bandwidth (125 kHz)
      
      // dinleme modunda
      E22_Init(&ebyte_dev);
      E22_SetModeRX(&ebyte_dev);

        

    /* Infinite loop */
      for(;;)
      {
           
      if (HAL_GPIO_ReadPin(E22_DIO1_GPIO_Port, E22_DIO1_Pin) == GPIO_PIN_SET) {   
              
              
                uint8_t rxBuffer[256] = {0};
	            	uint8_t length = 0;
		
                if (E22_Receive(&ebyte_dev, rxBuffer, &length)) {
                     // usb bufferi
                    char usbBuffer[300] = {0};

                  if (FYUK_ProcessPacket(rxBuffer, length, usbBuffer))
                  {
                    strcpy(live_fyuk_buffer, usbBuffer);

                    osMutexAcquire(usbMutexHandle, osWaitForever); // kilitle
                    CDC_Transmit_FS((uint8_t*)usbBuffer,(uint16_t)strlen(usbBuffer));
                    osDelay(1);
                    osMutexRelease(usbMutexHandle); // kilidi aç
                    
                    }

                    E22_SetModeRX(&ebyte_dev);
		                
                  }
            }
             
            osDelay(1);
            
      }
  
  /* USER CODE END StartEbyteTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

