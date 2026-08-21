/**
 * @file yrt_api.c
 * @author Burak Kayaalp
 * @brief This file contains all the api functions for the YRT project
 * @version 0.1
 * @date 2024-07-3
 *
 * @copyright Copyright (c) 2024
 *
 */

#include "yrt_api.h"
#include "telemetry_protocol.h"
#include <string.h>

#include "cmsis_os.h"      // osDelay ve osKernelGetTickCount için
#include "usbd_cdc_if.h"   // CDC_Transmit_FS fonksiyonu için

/*
 * -------------- YRT COMMON --------------------------
 * ---------------------------------------------------
 */
YRT_ResultCode_t yrt_rslt;
Time_t yrt_time = {.interval = 500};

/**
 * @brief Get the system Time in milliseconds object
 *
 * @return uint32_t time in milliseconds
 */
uint32_t YRT_GetTime_ms()
{
#if YRT_IS_RTOS_ENABLED
    return osKernelGetTickCount();
#endif
    return HAL_GetTick();
}

/**
 * @brief Delay in milliseconds
 *
 * @param ms Time in milliseconds
 */
void YRT_Delay_ms(uint32_t ms)
{
#if YRT_IS_RTOS_ENABLED
    osDelay(ms);
    return;
#endif
    HAL_Delay(ms);
}

/*--------------- CAN BUS -----------------*/
#if YRT_IS_CAN_ENABLED

CAN_FilterTypeDef YRT_canfilterconfig;
CAN_TxHeaderTypeDef YRT_CAN_TxHeader;
CAN_RxHeaderTypeDef YRT_CAN_RxHeader;
uint32_t CAN_TxMailbox;

/**
 * @brief  Initialize the CAN
 */
YRT_ResultCode_t YRT_CAN_Init(CAN_HandleTypeDef *can, CAN_FilterTypeDef *CAN_filterconfig, CAN_TxHeaderTypeDef *TxHeader, YRT_CAN_FIFONUM_t fifo_num)
{
    YRT_ResultCode_t rslt = YRT_OK;
    // CAN_filterconfig nll check
    if (CAN_filterconfig == NULL)
    {
        return YRT_CAN_ERROR;
    }

    // Filter Configuration
    YRT_canfilterconfig.FilterActivation = CAN_filterconfig->FilterActivation;
    YRT_canfilterconfig.FilterFIFOAssignment = CAN_filterconfig->FilterFIFOAssignment;
    YRT_canfilterconfig.FilterIdHigh = CAN_filterconfig->FilterIdHigh;
    YRT_canfilterconfig.FilterIdLow = CAN_filterconfig->FilterIdLow;
    YRT_canfilterconfig.FilterMaskIdHigh = CAN_filterconfig->FilterMaskIdHigh;
    YRT_canfilterconfig.FilterMaskIdLow = CAN_filterconfig->FilterMaskIdLow;
    YRT_canfilterconfig.FilterMode = CAN_filterconfig->FilterMode;
    YRT_canfilterconfig.FilterScale = CAN_filterconfig->FilterScale;
    YRT_canfilterconfig.FilterBank = CAN_filterconfig->FilterBank;
    YRT_canfilterconfig.SlaveStartFilterBank = CAN_filterconfig->SlaveStartFilterBank;

    rslt = HAL_CAN_ConfigFilter(can, &YRT_canfilterconfig);

    // Start CAN
    if (HAL_CAN_Start(can) != YRT_OK)
    {
        return YRT_CAN_ERROR;
    }

    uint32_t canIT = fifo_num == YRT_CAN_FIFO0 ? CAN_IT_RX_FIFO0_MSG_PENDING : CAN_IT_RX_FIFO1_MSG_PENDING;
    HAL_CAN_ActivateNotification(can, canIT);

    // CAN_filterconfig nll check
    if (TxHeader == NULL)
    {
        return YRT_CAN_ERROR;
    }
    // TxHeader Configuration
    YRT_CAN_TxHeader.StdId = TxHeader->StdId;
    YRT_CAN_TxHeader.ExtId = TxHeader->ExtId;
    YRT_CAN_TxHeader.RTR = TxHeader->RTR;
    YRT_CAN_TxHeader.IDE = TxHeader->IDE;
    YRT_CAN_TxHeader.DLC = TxHeader->DLC;
    YRT_CAN_TxHeader.TransmitGlobalTime = TxHeader->TransmitGlobalTime;

    return rslt;
}

/**
 * @brief Reconfigure the CAN
 */
YRT_ResultCode_t YRT_CAN_ReConfiguration(CAN_HandleTypeDef *can, CAN_FilterTypeDef *CAN_filterconfig, YRT_CAN_FIFONUM_t fifo_num)
{
    YRT_ResultCode_t rslt = YRT_OK;
    // CAN_filterconfig nll check
    if (CAN_filterconfig == NULL)
    {
        return YRT_CAN_ERROR;
    }

    YRT_canfilterconfig.FilterActivation = CAN_filterconfig->FilterActivation;
    YRT_canfilterconfig.FilterFIFOAssignment = CAN_filterconfig->FilterFIFOAssignment;
    YRT_canfilterconfig.FilterIdHigh = CAN_filterconfig->FilterIdHigh;
    YRT_canfilterconfig.FilterIdLow = CAN_filterconfig->FilterIdLow;
    YRT_canfilterconfig.FilterMaskIdHigh = CAN_filterconfig->FilterMaskIdHigh;
    YRT_canfilterconfig.FilterMaskIdLow = CAN_filterconfig->FilterMaskIdLow;
    YRT_canfilterconfig.FilterMode = CAN_filterconfig->FilterMode;
    YRT_canfilterconfig.FilterScale = CAN_filterconfig->FilterScale;
    YRT_canfilterconfig.FilterBank = CAN_filterconfig->FilterBank;
    YRT_canfilterconfig.SlaveStartFilterBank = CAN_filterconfig->SlaveStartFilterBank;

    rslt = HAL_CAN_Stop(can);
    rslt = HAL_CAN_ConfigFilter(can, CAN_filterconfig);
    if (HAL_CAN_Start(can) != YRT_OK)
    {
        return YRT_CAN_ERROR;
    }
    uint32_t canIT = fifo_num == YRT_CAN_FIFO0 ? CAN_IT_RX_FIFO0_MSG_PENDING : CAN_IT_RX_FIFO1_MSG_PENDING;
    rslt = HAL_CAN_ActivateNotification(can, canIT);
    return rslt;
}

/**
 * @brief  Send the CAN message
 */
YRT_ResultCode_t YRT_CAN_SendMessage(YRT_CAN_DEV *can_dev, uint8_t *data)
{
    uint32_t startTick = HAL_GetTick();
    uint32_t txOkMask;

    while (HAL_CAN_GetTxMailboxesFreeLevel(can_dev->hcan) == 0U)
    {
        if ((HAL_GetTick() - startTick) >= 10U)
        {
            return YRT_CAN_ERROR;
        }
        YRT_Delay_ms(1U);
    }

    if (HAL_CAN_AddTxMessage(can_dev->hcan, can_dev->TxHeader, data, &CAN_TxMailbox) != HAL_OK)
    {
        return YRT_CAN_ERROR;
    }

    startTick = HAL_GetTick();
    while (HAL_CAN_IsTxMessagePending(can_dev->hcan, CAN_TxMailbox) != 0U)
    {
        if ((HAL_GetTick() - startTick) >= 50U)
        {
            HAL_CAN_AbortTxRequest(can_dev->hcan, CAN_TxMailbox);
            return YRT_CAN_ERROR;
        }
        YRT_Delay_ms(1U);
    }

    txOkMask = (CAN_TxMailbox == CAN_TX_MAILBOX0) ? CAN_TSR_TXOK0 :
               (CAN_TxMailbox == CAN_TX_MAILBOX1) ? CAN_TSR_TXOK1 : CAN_TSR_TXOK2;
    if ((can_dev->hcan->Instance->TSR & txOkMask) == 0U)
    {
        return YRT_CAN_ERROR;
    }
    return YRT_OK;
}

YRT_ResultCode_t YRT_sendBufferOverCAN(YRT_CAN_DEV *can_dev)
{
    uint8_t lengthMessage[8] = {0};
    lengthMessage[0] = (can_dev->bufferSize >> 8) & 0xFF; // High byte of bufferSize
    lengthMessage[1] = can_dev->bufferSize & 0xFF;        // Low byte of bufferSize

    YRT_ResultCode_t result = YRT_CAN_SendMessage(can_dev, lengthMessage);
    if (result != YRT_OK)
    {
        return result;
    }

    while (can_dev->bytesSent < can_dev->bufferSize)
    {
        result = YRT_CAN_sendNextChunk(can_dev);
        if (result != YRT_OK)
        {
            return result;
        }
    }
    can_dev->bytesSent = 0;

    return YRT_OK;
}

YRT_ResultCode_t YRT_CAN_sendNextChunk(YRT_CAN_DEV *can_dev)
{
    uint8_t chunk[8] = {0};
    if (can_dev->bytesSent >= can_dev->bufferSize)
    {
        can_dev->bytesSent = 0;
        return YRT_OK; // No more data to send
    }

    uint8_t bytesToSend = (can_dev->bufferSize - can_dev->bytesSent) >= YRT_TM_CAN_CHUNK_DATA_SIZE ?
                              YRT_TM_CAN_CHUNK_DATA_SIZE :
                              (can_dev->bufferSize - can_dev->bytesSent);
    chunk[0] = (uint8_t)(can_dev->bytesSent / YRT_TM_CAN_CHUNK_DATA_SIZE);
    memcpy(&chunk[1], can_dev->buffer + can_dev->bytesSent, bytesToSend);

    YRT_ResultCode_t result = YRT_CAN_SendMessage(can_dev, chunk);
    if (result != YRT_OK)
    {
        return result;
    }

    can_dev->bytesSent += bytesToSend;
    return YRT_OK;
}

#endif

/*---------------- YRT SERIAL COMM--------------*/

void YRT_SERIAL_Send(YRT_SERIAL_DEV *serial, uint8_t *data)
{
    if (serial->protocol == YRT_SERIAL_USB)
    {
        CDC_Transmit_FS(data, (uint16_t)strlen((char *)data)); // + (char *)
    }
    else if (serial->protocol == YRT_SERIAL_UART)
    {
        HAL_UART_Transmit(serial->huart, data, strlen((char *)data), 100); // + (char *)
    }
}

/*---------------- YRT LED & BUZZER --------------*/

void YRT_GPIO_SetState(YRT_GPIO *led_buzzer, YRT_DEVICE_STATE state)
{
    if (led_buzzer->opMode == YRT_MODE_INACTIVE)
        return;

    switch (state)
    {
    case YRT_OFF:
        led_buzzer->state = YRT_OFF;
        HAL_GPIO_WritePin(led_buzzer->port, led_buzzer->pin, state);
        break;
    case YRT_ON:
        led_buzzer->state = YRT_ON;
        HAL_GPIO_WritePin(led_buzzer->port, led_buzzer->pin, state);
        break;
    case YRT_BLINK:
        led_buzzer->state = YRT_BLINK;
        break;
    }
}

void YRT_GPIO_Blink(YRT_LED_BUZZER_DEV led_buzzer_dev)
{
    yrt_time.current_ms = YRT_GetTime_ms();
    if (yrt_time.current_ms - yrt_time.previous_ms > yrt_time.interval)
    {
        if (led_buzzer_dev.usrLed1.state == YRT_BLINK)
        {
            HAL_GPIO_TogglePin(led_buzzer_dev.usrLed1.port, led_buzzer_dev.usrLed1.pin);
            yrt_time.previous_ms = yrt_time.current_ms;
        }
        if (led_buzzer_dev.usrLed2.state == YRT_BLINK)
        {
            HAL_GPIO_TogglePin(led_buzzer_dev.usrLed2.port, led_buzzer_dev.usrLed2.pin);
            yrt_time.previous_ms = yrt_time.current_ms;
        }
        if (led_buzzer_dev.buzzer.state == YRT_BLINK)
        {
            HAL_GPIO_TogglePin(led_buzzer_dev.buzzer.port, led_buzzer_dev.buzzer.pin);
            yrt_time.previous_ms = yrt_time.current_ms;
        }
    }
}

#if YRT_IS_BUZZER_ENABLED
void playDot(YRT_LED_BUZZER_DEV *led_buzzer_dev)
{
    YRT_GPIO_SetState(&led_buzzer_dev->buzzer, YRT_ON);
    YRT_Delay_ms(DOT_DURATION); // Dot duration
    YRT_GPIO_SetState(&led_buzzer_dev->buzzer, YRT_OFF);
    YRT_Delay_ms(SYMBOL_GAP); // Gap between symbols
}

void playDash(YRT_LED_BUZZER_DEV *led_buzzer_dev)
{
    YRT_GPIO_SetState(&led_buzzer_dev->buzzer, YRT_ON);
    YRT_Delay_ms(DASH_DURATION); // Dash duration
    YRT_GPIO_SetState(&led_buzzer_dev->buzzer, YRT_OFF);
    YRT_Delay_ms(SYMBOL_GAP); // Gap between symbols
}

void playMorseCode(YRT_LED_BUZZER_DEV *led_buzzer_dev, const char *pattern)
{
    if (led_buzzer_dev->buzzer.opMode == YRT_MODE_INACTIVE)
        return;

    while (*pattern)
    {
        switch (*pattern)
        {
        case '.':
            playDot(led_buzzer_dev);
            break;
        case '-':
            playDash(led_buzzer_dev);
            break;
        default:
            break;
        }
        pattern++;
    }
    YRT_Delay_ms(LETTER_GAP); // Gap between letters
}

// | Error Code           | LED1 State | LED2 State | Buzzer State | Description               |
// |----------------------|------------|------------|--------------|---------------------------|
// | YRT_OK               | Off        | Off        | Off          | No error                  |
// | YRT_COMM_ERROR       | On         | Off        | Off          | Communication error       |
// | YRT_IMU_ERROR        | Off        | On         | Off          | IMU error                 |
// | YRT_IMU_HARD_ERROR   | Blink      | Off        | Off          | IMU hardware error        |
// | YRT_BARO_ERROR       | On         | On         | Off          | Barometer error           |
// | YRT_BARO_HARD_ERROR  | Blink      | On         | Off          | Barometer hardware error  |
// | YRT_CAN_ERROR        | Off        | Blink      | Off          | CAN bus error             |
// | YRT_SD_ERROR         | Blink      | Blink      | Off          | SD card error             |
void YRT_ErrorHandler(YRT_LED_BUZZER_DEV *led_buzzer_dev)
{
    switch (yrt_rslt)
    {
    case YRT_OK:
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed1, YRT_OFF);
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed2, YRT_OFF);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('O')].pattern);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('K')].pattern);
        break;
    case YRT_COMM_ERROR:
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed1, YRT_ON);
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed2, YRT_OFF);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('E')].pattern);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('A')].pattern);
        break;
    case YRT_IMU_ERROR:
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed1, YRT_OFF);
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed2, YRT_ON);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('E')].pattern);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('I')].pattern);
        break;
    case YRT_IMU_HARD_ERROR:
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed1, YRT_BLINK);
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed2, YRT_OFF);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('E')].pattern);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('I')].pattern);
        break;
    case YRT_BARO_ERROR:
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed1, YRT_ON);
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed2, YRT_ON);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('E')].pattern);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('B')].pattern);
        break;
    case YRT_BARO_HARD_ERROR:
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed1, YRT_BLINK);
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed2, YRT_ON);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('E')].pattern);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('B')].pattern);
        break;
    case YRT_CAN_ERROR:
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed1, YRT_OFF);
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed2, YRT_BLINK);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('E')].pattern);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('C')].pattern);
        break;
    case YRT_SD_ERROR:
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed1, YRT_BLINK);
        YRT_GPIO_SetState(&led_buzzer_dev->usrLed2, YRT_BLINK);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('E')].pattern);
        playMorseCode(led_buzzer_dev, morseCodeTable[getLetterIndex('S')].pattern);
        break;
    }
}
#endif
/*-------------- I2C & FMPI2C--------------------- */

#ifdef HAL_I2C_ERROR_NONE
uint8_t YRT_ScanI2CDevices(I2C_HandleTypeDef *hi2c, uint8_t *devices)
{
    uint8_t i = 0;
    uint8_t device_count = 0;
    for (i = 0; i < 0xFF; i++)
    {
        if (HAL_I2C_IsDeviceReady(hi2c, i, 2, 10) == HAL_OK)
        {
            devices[device_count] = i >> 1;
            device_count++;
        }
    }
    return device_count;
}

#endif

// uint8_t YRT_ScanFMPI2CDevices(FMPI2C_HandleTypeDef *fmphi2c, uint8_t *devices)
//{
//     uint8_t i = 0;
//     uint8_t device_count = 0;
//     for (i = 0; i < 0xFF; i++)
//     {
//         if (HAL_FMPI2C_IsDeviceReady(fmphi2c, i, 2, 10) == HAL_OK)
//         {
//             devices[device_count] = i >> 1;
//             device_count++;
//         }
//     }
//     return device_count;
// }

#if YRT_IS_SD_ENABLED
/*-------------- YRT SD------------------*/
FATFS fs; // file system
FIL fil;  // File
FILINFO fno;
FRESULT fresult; // result
UINT br, bw;

uint8_t sdInitBuffer[] = "--SD Card Logging Process Has Been Initiated--\n";
uint8_t sdLogBuffer[200];

/*!
 * @brief Function for initialize sd card
 */
FRESULT YRT_SD_Init(void)
{
    if ((fresult = f_mount(&fs, "", 1)) == FR_OK)
    {
        if ((fresult = f_open(&fil, "obc_log.txt", FA_OPEN_APPEND | FA_WRITE)) == FR_OK)
        {
            if ((fresult = f_write(&fil, sdInitBuffer, strlen(sdInitBuffer), &bw)) == FR_OK)
            {
                f_close(&fil);
            }
            else
                return fresult;
        }
        else
            return fresult;
    }
    else
        return fresult; // There will be a sd_errorHandler() function

    return fresult;
}

/*!
 * @brief Function for writing given data to sd card
 */
void YRT_SD_Write(uint8_t *data_buffer)
{
    f_open(&fil, "obc_log.txt", FA_OPEN_APPEND | FA_WRITE);
    if (fresult != YRT_OK)
    {
        return;
    }
    f_write(&fil, data_buffer, strlen(data_buffer), &bw);
    f_close(&fil);
}
#endif

/*-------------- BARO ------------------*/

float YRT_CalculateAltitude(float p, float pi, float ti)
{
    const float R = 287.05;  // Specific gas constant for dry air (J/(kg*K))
    const float L = 0.0065;  // Temperature lapse rate (K/m)
    const float g = 9.80665; // Acceleration due to gravity (m/s^2)
    // #define p11 214.225  // Standard pressure at 11 km (Pa)

    const float MOLAR_MASS = 0.0289644;             // Molar mass of Earth's air in kg/mol
    const float UNIVERSAL_GAS_CONSTANT = 8.3144598; // Universal gas constant in J/(mol·K)

    float alt = (ti + 273.15) / L * (1 - pow(p / pi, R * L / g));

    // Calculate altitude above 11km
    // temperature set to -56.5c(216.65K) as simulations shows this in 11km
    if (alt > 11000)
    {
        // calculate 11km pressure. It not constant due to ti
        const float exponent = (g * MOLAR_MASS) / (UNIVERSAL_GAS_CONSTANT * L);
        const float p11 = pi * pow((1 - (L * 11000) / (ti + 273.15)), exponent);

        // float T = (ti + 273.15 ) - L * 11000;
        // float p11 = pi * pow((T / (ti + 273.15 )), (-g * M_E / (R * L)));
        alt = 11000 + (R * 216.65 / g) * log(p11 / p);
    }
    return alt;
}

#if YRT_IS_RFM98_ENABLED

LoRa myLoRa;

/*-------------- YRT RFM98 ------------------*/

YRT_ResultCode_t YRT_RFM98_Init(YRT_RFM98_DEV *dev)
{
    myLoRa.CS_port = dev->nss_port;
    myLoRa.CS_pin = dev->nss_pin;

    myLoRa.reset_port = dev->rst_port;
    myLoRa.reset_pin = dev->rst_pin;

    myLoRa.DIO0_port = dev->dio0_port;
    myLoRa.DIO0_pin = dev->dio0_pin;

    myLoRa.hSPIx = dev->hspi;

    myLoRa.frequency = dev->frequency;
    myLoRa.spredingFactor = dev->spreading_factor;
    myLoRa.bandWidth = dev->bandwidth;
    myLoRa.crcRate = CR_4_7;
    myLoRa.power = dev->power;
    myLoRa.overCurrentProtection = 240;
    myLoRa.preamble = 8;

    HAL_GPIO_WritePin(myLoRa.reset_port, myLoRa.reset_pin, GPIO_PIN_RESET);
    YRT_Delay_ms(10);
    HAL_GPIO_WritePin(myLoRa.reset_port, myLoRa.reset_pin, GPIO_PIN_SET);
    YRT_Delay_ms(25);

    HAL_GPIO_WritePin(dev->nss_port, dev->nss_pin, GPIO_PIN_SET);

    if (LoRa_init(&myLoRa) != LORA_OK)
    {
        return YRT_COMM_ERROR;
    }

    if (dev->mode == YRT_TM_MODE_RX)
    {
        LoRa_startReceiving(&myLoRa);
    }

    return YRT_OK;
}

YRT_ResultCode_t YRT_RFM98_SendPacket(uint8_t *data, uint8_t size)
{
    if (LoRa_transmit(&myLoRa, data, size, 100) != 1)
    {
        return YRT_COMM_ERROR;
    }
    return YRT_OK;
}
YRT_ResultCode_t YRT_RFM98_ReceivePacket(uint8_t *data, uint8_t size)
{
    uint8_t receivedSize = LoRa_receive(&myLoRa, data, size);
    LoRa_getRSSI(&myLoRa);
    return (receivedSize == size) ? YRT_OK : YRT_COMM_ERROR;
}

YRT_ResultCode_t YRT_RFM98_Config(YRT_RFM98_DEV *dev)
{
    LoRa_reset(&myLoRa);

    myLoRa.frequency = dev->frequency;             // default = 433 MHz
    myLoRa.spredingFactor = dev->spreading_factor; // default = SF_7
    myLoRa.bandWidth = dev->bandwidth;             // default = BW_125KHz
    myLoRa.crcRate = CR_4_5;                       // default = CR_4_5
    myLoRa.power = dev->power;                     // default = 20db
    myLoRa.overCurrentProtection = 240;            // default = 100 mA
    myLoRa.preamble = 8;                           // default = 8;

    if (LoRa_init(&myLoRa) != LORA_OK)
    {
        return YRT_COMM_ERROR;
    }

    if (dev->mode == YRT_TM_MODE_RX)
    {
        LoRa_startReceiving(&myLoRa);
    }

    return YRT_OK;
}
YRT_ResultCode_t YRT_RFM98_UpdateRssi(YRT_RFM98_DEV *dev)
{
    dev->rssi = LoRa_getRSSI(&myLoRa);
    return YRT_OK;
}

#endif

#if YRT_IS_CRC_ENABLED

uint16_t YRT_CRC_Calculate(uint8_t *pBuffer, uint8_t BufferLength)
{
   // return HAL_CRC_Calculate(&hcrc, pBuffer, BufferLength);
    return HAL_CRC_Calculate(&hcrc, (uint32_t *)pBuffer, BufferLength);
}
#endif

#if YRT_IS_GPS_ENABLED

/*--------------- YRT GPS --------------------*/
YRT_ResultCode_t YRT_GPS_Init(YRT_GPS_DEV *dev)
{
    GPS_Init(dev->huart);
}
YRT_ResultCode_t YRT_GPS_IT_Handler(YRT_GPS_DEV *dev)
{
    float gps_data[5];
    GPS_CallBack(gps_data);
    dev->data.latitude = gps_data[0];
    dev->data.longtitude = gps_data[1];
    dev->data.altitude = gps_data[2];
    dev->data.sat = (int)gps_data[3];
    dev->data.utc_time = gps_data[4];
}
#endif

#if YRT_IS_RFMT_ENABLED

/*----------------- YRT RFMT -------------------------- */

/**
 * @brief Initialize the RFMT Modele
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_Init()
{

    if (rfinit() != YRT_OK)
    {
        return YRT_COMM_ERROR;
    }
    return YRT_OK;
}

/**
 * @brief Send the packet
 *
 * @param data
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_SendPacket(uint8_t *packet)
{
    if (rfSendTxPacket(packet) != YRT_OK)
    {
        return YRT_COMM_ERROR;
    }
    return YRT_OK;
}

/**
 * @brief Start the RFMT  Receive Mode
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_StartReceive()
{
    if (rfRunRx() != YRT_OK)
    {
        return YRT_COMM_ERROR;
    }
    return YRT_OK;
}

/**
 * @brief Receive the packet
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_ReceivePacket()
{
    if (rfRecieveRxPacket() != YRT_OK)
    {
        return YRT_COMM_ERROR;
    }
    return YRT_OK;
}

/**
 * @brief Update the RSSI
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_UpdateRssi()
{
    updateRssi();
    return YRT_OK;
}

#endif
