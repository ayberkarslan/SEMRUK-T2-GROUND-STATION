/**
 * @file yrt_api.h
 * @author Burak Kayaalp
 * @brief This file contains all the function prototypes and macros for yrt_api.c file
 * @version 0.1
 * @date 2024-07-3
 *
 * @copyright Copyright (c) 2024
 *
 */

#ifndef YRT_API_H_
#define YRT_API_H_

/*
 * -------------- YRT COMMON --------------------------
 * ---------------------------------------------------
 */

#include "yrt_def.h"
#include "math.h"


#define YRT_STM_MCU
#define YRT_ENABLED 1
#define YRT_DISABLED 0

#define YRT_IS_RTOS_ENABLED YRT_ENABLED
#define YRT_IS_SD_ENABLED YRT_DISABLED
#define YRT_IS_CAN_ENABLED YRT_DISABLED
#define YRT_IS_BUZZER_ENABLED YRT_DISABLED
#define YRT_IS_RFM98_ENABLED YRT_ENABLED
#define YRT_IS_RFMT_ENABLED YRT_DISABLED
#define YRT_IS_GPS_ENABLED YRT_DISABLED
#define YRT_IS_CRC_ENABLED YRT_ENABLED

#ifdef YRT_STM_MCU
#include "stm32f4xx_hal.h"
#endif

extern YRT_ResultCode_t yrt_rslt;
extern Time_t yrt_time;

/**
 * @brief Get the system Time in milliseconds object
 *
 * @return uint32_t
 */
uint32_t YRT_GetTime_ms();

/**
 * @brief Delay in milliseconds
 *
 * @param ms Time in milliseconds
 */
void YRT_Delay_ms(uint32_t ms);

#if YRT_IS_CAN_ENABLED
/*--------------- YRT CAN BUS -----------------*/
#include "can.h"

extern CAN_TxHeaderTypeDef YRT_CAN_TxHeader;

typedef enum YRT_CAN_FIFONUM_t
{
    YRT_CAN_FIFO0,
    YRT_CAN_FIFO1,
} YRT_CAN_FIFONUM_t;

typedef struct YRT_CAN_DEV
{
    CAN_HandleTypeDef *hcan;
    CAN_FilterTypeDef *CAN_filterconfig;
    CAN_TxHeaderTypeDef *TxHeader;
    CAN_RxHeaderTypeDef *RxHeader;
    YRT_CAN_FIFONUM_t fifoNum;
    uint32_t rxId;
    uint8_t *buffer;
    uint16_t bufferSize;
    uint16_t bytesSent;
    uint8_t bytesReceived;

} YRT_CAN_DEV;

/*!
 * @brief  Initialize the CAN
 * @param  CAN_HandleTypeDef *can
 * @param  CAN_FilterTypeDef *CAN_filterconfig
 * @param  CAN_TxHeaderTypeDef *TxHeader
 * @param  YRT_CAN_FIFONUM_t fifo_num
 * @retval YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_CAN_Init(CAN_HandleTypeDef *can, CAN_FilterTypeDef *CAN_filterconfig, CAN_TxHeaderTypeDef *TxHeader, YRT_CAN_FIFONUM_t fifo_num);

/*!
 * @brief  Re-Configuration the CAN
 * @param  CAN_HandleTypeDef *can
 * @param  CAN_FilterTypeDef *CAN_filterconfig
 * @param  YRT_CAN_FIFONUM_t fifo_num
 * @retval YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_CAN_ReConfiguration(CAN_HandleTypeDef *can, CAN_FilterTypeDef *CAN_filterconfig, YRT_CAN_FIFONUM_t fifo_num);

/*!
 * @brief  Send the 8 byte CAN message
 * @param  CAN_HandleTypeDef *can
 * @param  uint8_t *TxData
 * @retval YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_CAN_SendMessage(YRT_CAN_DEV *can_dev, uint8_t *data);

/**
 * @brief Send the buffer (can be more than 8 bytes) over CAN
 *
 * @param device
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_sendBufferOverCAN(YRT_CAN_DEV *can_dev);

/**
 * @brief Send the next chunk of the buffer over CAN
 *
 * @param device
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_CAN_sendNextChunk(YRT_CAN_DEV *can_dev);

/**
 * @brief Process the received data
 *
 * @param can_dev
 * @param data
 * @param length
 * @return uint8_t
 */
uint8_t YRT_CAN_processReceivedData(YRT_CAN_DEV *can_dev, uint8_t *data, uint8_t length);

/**
 * @brief Handle the complete message
 *
 */
uint8_t YRT_CAN_handleCompleteMessage(YRT_CAN_DEV *can_dev);

#endif

/*---------------- YRT SERIAL COMM--------------*/

typedef enum YRT_SERIAL_PROTOCOL
{
    YRT_SERIAL_UART,
    YRT_SERIAL_USB,
} YRT_SERIAL_PROTOCOL;

typedef struct YRT_SERIAL_DEV
{
    YRT_SERIAL_PROTOCOL protocol;
    UART_HandleTypeDef *huart;
} YRT_SERIAL_DEV;

/**
 * @brief Create a Serial Tx Buffer
 *
 * @param serialTxBuffer
 */
void createSerialTxBuffer(uint8_t *serialTxBuffer);

/**
 * @brief Send the data over serial
 *
 * @param serial
 * @param data
 */
void YRT_SERIAL_Send(YRT_SERIAL_DEV *serial, uint8_t *data);

/*---------------- YRT LED & BUZZER --------------*/
/**
 * @brief Set the State objec
 *
 */
typedef enum YRT_OPERATION_MODE
{
    YRT_MODE_ACTIVE,
    YRT_MODE_INACTIVE,
} YRT_OPERATION_MODE;

typedef enum YRT_DEVICE_STATE
{
    YRT_OFF,
    YRT_ON,
    YRT_BLINK,
} YRT_DEVICE_STATE;

typedef struct YRT_GPIO
{
    GPIO_TypeDef *port;
    uint16_t pin;
    YRT_DEVICE_STATE state;
    YRT_OPERATION_MODE opMode;
} YRT_GPIO;

typedef struct YRT_LED_BUZZER_DEV
{
    YRT_GPIO usrLed1;
    YRT_GPIO usrLed2;
    YRT_GPIO buzzer;
} YRT_LED_BUZZER_DEV;

void YRT_GPIO_SetState(YRT_GPIO *led_buzzer, YRT_DEVICE_STATE state);
void YRT_GPIO_Blink(YRT_LED_BUZZER_DEV led_buzzer_dev);

#if YRT_IS_BUZZER_ENABLED
#include "yrt_buzzer_morse.h"
void playDot(YRT_LED_BUZZER_DEV *led_buzzer_dev);
void playDash(YRT_LED_BUZZER_DEV *led_buzzer_dev);
void playMorseCode(YRT_LED_BUZZER_DEV *led_buzzer_dev, const char *pattern);
void YRT_ErrorHandler(YRT_LED_BUZZER_DEV *led_buzzer_dev);
#endif

/*-------------- YRT PYRO ---------------*/
typedef struct YRT_PYRO_DEV
{
    YRT_GPIO mainPyro;
    YRT_GPIO pyro2;
} YRT_PYRO_DEV;

#ifdef HAL_I2C_ERROR_NONE
/*-------------- YRT I2C & FMPI2C--------------------- */
typedef struct YRT_I2C_DEV
{
    uint8_t device_count;
    uint8_t devices[2];
} YRT_I2C_DEV;

/*!
 * @brief  Scan I2C devices
 * @param  I2C_HandleTypeDef *hi2c
 * @param  uint8_t *devices
 * @retval device count
 */
uint8_t YRT_ScanI2CDevices(I2C_HandleTypeDef *hi2c, uint8_t *devices);
#endif

// @todo FMPI2C için kullanabilceğin bir define bul
///*!
// * @brief  Scan FMPI2C devices
// * @param  I2C_HandleTypeDef *hi2c
// * @param  uint8_t *devices
// * @retval device count
// */
// uint8_t YRT_ScanFMPI2CDevices(FMPI2C_HandleTypeDef *fmphi2c, uint8_t *devices);

#if YRT_IS_SD_ENABLED
#include "fatfs.h"
#include "ff.h"

/*-------------- YRT SD------------------*/
extern FATFS fs; // file system
extern FIL fil;  // File
extern FILINFO fno;
extern FRESULT fresult; // result

extern uint8_t sdInitBuffer[];
extern uint8_t sdLogBuffer[200];
extern UINT br, bw;
/*!
 * @brief Function for initialize sd card
 * @param  void
 * @retval YRT_ResultCode_t
 */
FRESULT YRT_SD_Init(void);

/*!
 * @brief Function for writing data to sd card
 *
 * @param  void
 * @retval YRT_ResultCode_t
 */
void YRT_SD_Write(uint8_t *data_buffer);

/*!
 * @brief Function for creating package for sd card
 * @param  void
 * @retval void
 */
void YRT_CreateSDBuffer(char *sdLogBuffer);

/*!
 * @brief Function for saving events in sd card
 * @param  void
 * @retval FRESULT
 */
FRESULT YRT_SD_State_Flag();

/*!
 * @brief Function for creating event log texts
 * @param  void
 * @retval void
 */
void YRT_SD_State_Text();

#endif

/*-------------- YRT IMU -----------------*/

/**
 * @brief IMU accelerometer ranges
 *
 */
typedef enum YRT_ACC_RANGE
{
    // config
    YRT_ACC_RANGE_2G,
    YRT_ACC_RANGE_3G,
    YRT_ACC_RANGE_4G,
    YRT_ACC_RANGE_6G,
    YRT_ACC_RANGE_8G,
    YRT_ACC_RANGE_12G,
    YRT_ACC_RANGE_16G,
    YRT_ACC_RANGE_24G,
    YRT_ACC_RANGE_32G,
} YRT_ACC_RANGE;

/**
 * @brief IMU gyroscope ranges
 *
 */
typedef enum YRT_GYR_RANGE
{
    YRT_GYR_RANGE_125DPS,
    YRT_GYR_RANGE_250DPS,
    YRT_GYR_RANGE_500DPS,
    YRT_GYR_RANGE_1000DPS,
    YRT_GYR_RANGE_2000DPS,
} YRT_GYR_RANGE;

/**
 * @brief IMU sample rates
 * @note 1.5625, 3.125, 6.25, 12.5, 25, 50, 100, 200, 400, 800 [Hz] supported
 */
typedef enum YRT_IMU_SR
{
    YRT_IMU_SR_1_5625,
    YRT_IMU_SR_3_125,
    YRT_IMU_SR_6_25,
    YRT_IMU_SR_12_5,
    YRT_IMU_SR_25,
    YRT_IMU_SR_50,
    YRT_IMU_SR_100,
    YRT_IMU_SR_200,
    YRT_IMU_SR_400,
    YRT_IMU_SR_800,
} YRT_IMU_SR;

/**
 * @brief IMU modes
 *
 */
typedef enum YRT_IMU_MODE
{
    // get uncalibrated raw data for test
    IMU_TEST,

    // use only acc and gyr
    IMU_ACC_GYR,

    // use acc, gyr and fusion euler
    IMU_ACC_GYR_EULER,

    // use acc, gyr and fusion quaternion
    IMU_ACC_GYR_QUATERNION,

    // use acc, gyr, quat and fusion euler
    IMU_ACC_GYR_QUAT_EULER,

} YRT_IMU_MODE;

/**
 * @brief IMU device structure
 *
 */
typedef struct YRT_IMU_DEV
{
#ifdef HAL_I2C_ERROR_NONE
    I2C_HandleTypeDef *hi2c;
#endif
    // interrupt pin (for bhi360)
    GPIO_TypeDef *IMU_IRQ_PORT;
    uint16_t IMU_IRQ_PIN;

    // address (for bhi360)
    uint8_t dev_address;

    /*
     * sample rate (for bhi360)
     * 1.5625, 3.125, 6.25, 12.5, 25, 50, 100, 200, 400, 800 [Hz] supported
     * default 100 Hz
     */
    YRT_IMU_SR sample_rate;

    // report latency '0' for immediate report (for bhi360)
    uint32_t report_latency_ms;

    // config (for bhi360)
    YRT_IMU_MODE imu_mode;
    YRT_ACC_RANGE acc_range;
    YRT_GYR_RANGE gyr_range;

    // address (for bmi088)
    uint8_t acc_address;
    uint8_t gyro_address;
    uint8_t mag_address;

} YRT_IMU_DEV;

/*!
 * @brief  Initialize the STARDUSTv2 IMU
 * @param  void
 * @retval YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_IMU_Init();
/*!
 * @brief  Configure the STARDUSTv2 IMU
 * @param  YRT_IMU_DEV *dev
 * @retval YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_IMU_Config(YRT_IMU_DEV *dev);
/*!
 * @brief  Read the STARDUSTv2 IMU
 * @param  void
 * @retval YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_IMU_Read();

/*-------------- YRT BARO ------------------*/
/**
 * @brief Barometer configuration
 *
 */
typedef enum YRT_BAROMETER_CONFIG
{
    YRT_BAROMETER_STANDARD,
    YRT_BAROMETER_ULTRA_HIGH_RES,

} YRT_BAROMETER_CONFIG;

typedef enum YRT_BAROMETER_ODR
{
    YRT_BAROMETER_ODR_240_HZ,
    YRT_BAROMETER_ODR_218_5_HZ,
    YRT_BAROMETER_ODR_199_1_HZ,
    YRT_BAROMETER_ODR_179_2_HZ,
    YRT_BAROMETER_ODR_160_HZ,
    YRT_BAROMETER_ODR_149_3_HZ,
    YRT_BAROMETER_ODR_140_HZ,
    YRT_BAROMETER_ODR_129_8_HZ,
    YRT_BAROMETER_ODR_120_HZ,
    YRT_BAROMETER_ODR_110_1_HZ,
    YRT_BAROMETER_ODR_100_2_HZ,
    YRT_BAROMETER_ODR_89_6_HZ,
    YRT_BAROMETER_ODR_80_HZ,
    YRT_BAROMETER_ODR_70_HZ,
    YRT_BAROMETER_ODR_60_HZ,
    YRT_BAROMETER_ODR_50_HZ,
    YRT_BAROMETER_ODR_45_HZ,
    YRT_BAROMETER_ODR_40_HZ,
    YRT_BAROMETER_ODR_35_HZ,
    YRT_BAROMETER_ODR_30_HZ,
    YRT_BAROMETER_ODR_25_HZ,
    YRT_BAROMETER_ODR_20_HZ,
    YRT_BAROMETER_ODR_15_HZ,
    YRT_BAROMETER_ODR_10_HZ,
    YRT_BAROMETER_ODR_05_HZ,
    YRT_BAROMETER_ODR_04_HZ,
    YRT_BAROMETER_ODR_03_HZ,
    YRT_BAROMETER_ODR_02_HZ,
    YRT_BAROMETER_ODR_01_HZ,
    YRT_BAROMETER_ODR_0_5_HZ,
    YRT_BAROMETER_ODR_0_250_HZ,
    YRT_BAROMETER_ODR_0_125_HZ
} YRT_BAROMETER_ODR;

typedef enum YRT_BAROMETER_OSR
{
    YRT_BAROMETER_OSR_1X,
    YRT_BAROMETER_OSR_2X,
    YRT_BAROMETER_OSR_4X,
    YRT_BAROMETER_OSR_8X,
    YRT_BAROMETER_OSR_16X,
    YRT_BAROMETER_OSR_32X,
    YRT_BAROMETER_OSR_64X,
    YRT_BAROMETER_OSR_128X,
    YRT_BAROMETER_OSR_256X,
    YRT_BAROMETER_OSR_512X,
    YRT_BAROMETER_OSR_1024X,
    YRT_BAROMETER_OSR_2048X,
    YRT_BAROMETER_OSR_4096X,
} YRT_BAROMETER_OSR;

typedef enum YRT_BAROMETER_IIR
{
    YRT_BAROMETER_IIR_OFF,
    YRT_BAROMETER_IIR_1,
    YRT_BAROMETER_IIR_3,
    YRT_BAROMETER_IIR_7,
    YRT_BAROMETER_IIR_15,
    YRT_BAROMETER_IIR_31,
    YRT_BAROMETER_IIR_63,
    YRT_BAROMETER_IIR_127
} YRT_BAROMETER_IIR;

/**
 * @brief Barometer device structure
 *
 */
typedef struct YRT_BAROMETER_DEV
{
#ifdef HAL_I2C_ERROR_NONE
    I2C_HandleTypeDef *hi2c;
#endif
    // config
    YRT_BAROMETER_CONFIG mode;
    YRT_BAROMETER_ODR odr;
    YRT_BAROMETER_OSR osr;
    YRT_BAROMETER_IIR iir;

    // address
    uint8_t address;

    // delay function
    void (*delay_ms)(uint32_t ms);

} YRT_BAROMETER_DEV;

/*!
 *  @brief  Initialize the STARDUSTv2 BARO
 *  @param  void
 *  @retval YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_BARO_Init();
/*!
 * @brief  Read the STARDUSTv2 BARO
 * @param  void
 * @retval YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_BARO_Read();

YRT_ResultCode_t YRT_BARO_Config(YRT_BAROMETER_DEV *dev);

YRT_ResultCode_t YRT_BARO_SoftReset();

/**
 * @brief Read the base pressure for altitude calculation
 *
 * @param iterNum
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_BARO_ReadBaseConditions(uint16_t iterNum);

/**
 * @brief Read pressure and calculate the altitude
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_BARO_ReadAltitude();

/**
 * @brief Calculate the altitude
 *
 * @param p
 * @param pi
 * @param ti
 * @return float
 */
float YRT_CalculateAltitude(float p, float pi, float ti);

/*
 * ------------------- YRT LoRa ----------------------------
 * ------------------------------------------------------
 */

#if YRT_IS_RFM98_ENABLED
/*-------------- YRT LORA ------------------*/
#include "LoRa.h"
#include "spi.h"

typedef enum YRT_RFM98_MODE
{
    YRT_TM_MODE_TX,
    YRT_TM_MODE_RX,
    YRT_TM_MODE_SLEEP,
    YRT_TM_MODE_STANDBY,
} YRT_RFM98_MODE;

typedef enum YRT_RFM98_CONF
{
    YRT_BW_125KHz = 7,
    YRT_BW_250KHz = 8,
    YRT_BW_500KHz = 9,
    YRT_POWER_14db = 0xF9,
    YRT_POWER_17db = 0xFC,
    YRT_POWER_20db = 0xFF

} YRT_RFM98_CONF;

typedef enum YRT_RFM98_PACKET_TYPE
{
    YRT_TM_PACKET_30_BYTE,
    YRT_TM_PACKET_74_BYTE,
} YRT_RFM98_PACKET_TYPE;

typedef struct YRT_RFM98_DEV
{
    SPI_HandleTypeDef *hspi;

    GPIO_TypeDef *nss_port;
    uint16_t nss_pin;

    GPIO_TypeDef *dio0_port;
    uint16_t dio0_pin;

    GPIO_TypeDef *dio1_port;
    uint16_t dio1_pin;

    GPIO_TypeDef *rst_port;
    uint16_t rst_pin;

    // frequency
    float frequency;

    // badnwidth
    uint8_t bandwidth;

    // packet type
    YRT_RFM98_PACKET_TYPE packet_type;

    // spreading factor
    uint8_t spreading_factor;

    // power
    uint8_t power;

    // device mode
    YRT_RFM98_MODE mode;

    int rssi;

    uint8_t isCurrentlyConfiguring;

} YRT_RFM98_DEV;

extern LoRa myLoRa;

YRT_ResultCode_t YRT_RFM98_Init(YRT_RFM98_DEV *dev);
YRT_ResultCode_t YRT_RFM98_SendPacket(uint8_t *data, uint8_t size);
YRT_ResultCode_t YRT_RFM98_ReceivePacket(uint8_t *data, uint8_t size);
YRT_ResultCode_t YRT_RFM98_Config(YRT_RFM98_DEV *dev);
YRT_ResultCode_t YRT_RFM98_UpdateRssi(YRT_RFM98_DEV *dev);
#endif

/*
 * ------------------- YRT CRC ----------------------------
 * ------------------------------------------------------
 */

#if YRT_IS_CRC_ENABLED
/*-------------- YRT CRC ------------------*/
#include "crc.h"

uint16_t YRT_CRC_Calculate(uint8_t *pBuffer, uint8_t BufferLength);

#endif

#if YRT_IS_RFMT_ENABLED
#include "cc1120_intf.h"

/*----------------- YRT RFMT -------------------------- */

/**
 * @brief Initialize the RFMT Modele
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_Init();

/**
 * @brief Send the packet
 *
 * @param packet
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_SendPacket(uint8_t *packet);

/**
 * @brief Start the RFMT  Receive Mode
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_ReceivePacket();

/**
 * @brief Receive the packet
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_StartReceive();

/**
 * @brief Update the RSSI
 *
 * @return YRT_ResultCode_t
 */
YRT_ResultCode_t YRT_RFMT_UpdateRssi();
#endif

#if YRT_IS_GPS_ENABLED

/*--------------- GPS --------------------*/
#include "gps.h"
#include "usart.h"

typedef struct YRT_GPS_DEV
{
    UART_HandleTypeDef *huart;
    YRT_Gps_t data;

} YRT_GPS_DEV;

YRT_ResultCode_t YRT_GPS_Init(YRT_GPS_DEV *dev);
YRT_ResultCode_t YRT_GPS_IT_Handler(YRT_GPS_DEV *dev);

#endif

#endif /* YRT_API_H_ */
