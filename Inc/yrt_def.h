/*
 * yrt_def.h
 *
 *  Created on: Jun 27, 2024
 *      Author: BurakKAYAALP
 */

#ifndef INC_YRT_DEF_H_
#define INC_YRT_DEF_H_

#include "stdint.h"

#define BARO_BASE_ITER_NUM 30

/// @brief CAN filter tags
#define OBC_CAN_ID 0x101
#define TLC_CAN_ID 0x105
#define PRC_CAN_ID 0x106

#define FLOAT_TO_UINT16(X) (uint16_t)(X * 1000)
#define UINT16_TO_FLOAT(X) (float)(X / 1000.0f)

#define YRT_CAN_START_CMD_LSB 0x55
#define YRT_CAN_START_CMD_MSB 0xAA
#define YRT_CAN_FRAME_SYNC_0 0xA5U
#define YRT_CAN_FRAME_SYNC_1 0x5AU



/**
 * @brief Result code for the system
 *
 */
typedef enum
{
    YRT_OK,
    YRT_COMM_ERROR,
    YRT_IMU_ERROR,
    YRT_IMU_HARD_ERROR,
    YRT_BARO_ERROR,
    YRT_BARO_HARD_ERROR,
    YRT_CAN_ERROR,
    YRT_SD_ERROR,
} YRT_ResultCode_t;

typedef struct Time_t
{
    uint32_t current_ms;
    uint32_t previous_ms;
    uint32_t diff_ms;

    // for blinking etc.
    uint16_t interval;
} Time_t;

typedef struct Accel_t
{
    float x;
    float y;
    float z;
    float prev_x;
    float prev_y;
    float prev_z;
    float offset_x;
    float offset_y;
    float offset_z;
    float absG;
    float prevAbsG;
    float maxG;
    float temp;
} Accel_t;

typedef struct Gyro_t
{
    float x;
    float y;
    float z;
    float prev_x;
    float prev_y;
    float prev_z;
    float offset_x;
    float offset_y;
    float offset_z;
} Gyro_t;

typedef struct Magnetometer_t
{
    float x;
    float y;
    float z;
    float prev_x;
    float prev_y;
    float prev_z;
    float offset_x;
    float offset_y;
    float offset_z;
} Magnetometer_t;

typedef struct Orientation_t
{
    float roll;
    float pitch;
    float yaw;
    float prev_roll;
    float prev_pitch;
    float prev_yaw;
    float offset_roll;
    float offset_pitch;
    float offset_yaw;
} Orientation_t;

typedef struct Velocity_t
{
    float verticalVelocity;
    float prevVerticalVelocity;
    float timeDiffVertical;
    float prevTimeVertical;
    float maxVerticalVelocity;

    float trueVelocity;
    double timeDiffTrue;
    double prevTimeTrue;
    float maxTrueVelocity;

} Velocity_t;

/**
 * @brief GPS structure
 *
 */
typedef struct YRT_Gps_t
{
    float latitude;
    float longtitude;
    float altitude;
    int sat;
    float utc_time;
    float velocity;
} YRT_Gps_t;

/**
 * @brief Altitude structure
 *
 */
typedef struct Altitude_t
{
    float pressure;
    float basePressure;
    float temperature;
    float altitude;
    float prevAltitude;
    float prevAltitudeForVelocity;
    float maxAltitude;
    float diffToMax;
} Altitude_t;

typedef struct YRT_SYSTEM_t
{   
    uint8_t systemMode;
    uint32_t packetTime;
    uint8_t flightState;
    Accel_t accel;
    Gyro_t gyro;
    Magnetometer_t mag;
    Orientation_t angle;
    Velocity_t velocity;
    YRT_Gps_t gps;
    Altitude_t altitude;
    Time_t time;
} YRT_SYSTEM_t;
typedef struct YRT_PRC_t
{   
    uint16_t current;
    uint16_t vbus;
    uint16_t vshunt;
    float temperature;
} YRT_PRC_t;

typedef union
{
    double u64;
    uint8_t u8[8];
} double_to_u8;

typedef union
{
    float f;
    struct {
        uint8_t firstByte  :8;
        uint8_t secondByte :8;
        uint8_t thirdByte  :8;
        uint8_t fourthByte :8;
    }u8;
    
} float_to_u8;

typedef union
{
    uint16_t u16;
    int16_t i16;
    uint8_t u8[2];
} u16_to_u8;

typedef union {
    float u32;
    uint8_t u8[4];
} float_to_u8_2;

typedef union {
    uint16_t u16;
    // degeri alirken cast etmek gerekiyor
    int16_t i16;
    uint8_t u8[2];
} u16_to_u8_2;

typedef union
{
    uint32_t u32;
    int32_t i32;
    uint8_t u8[4];
} u32_to_u8;

#endif /* INC_YRT_DEF_H_ */
