#ifndef INC_TELEMETRY_PROTOCOL_H_
#define INC_TELEMETRY_PROTOCOL_H_

#include <stdint.h>

/* All multi-byte fields use little-endian byte order. Measurements are sent
 * as fixed-point integers. Most fields use two decimal places (x100); GPS
 * latitude/longitude use x1000000 to preserve useful positioning accuracy. */
#define YRT_TM_HEADER_BYTE_0          0xAAU
#define YRT_TM_HEADER_BYTE_1          0x55U

#define YRT_TM_OFFSET_HEADER          0U
#define YRT_TM_OFFSET_SYSTEM_MODE     2U
#define YRT_TM_OFFSET_TIME_MS         3U
#define YRT_TM_OFFSET_FLIGHT_STATE    7U
#define YRT_TM_OFFSET_PRESSURE_HPA    8U
#define YRT_TM_OFFSET_ALTITUDE_M      12U
#define YRT_TM_OFFSET_MAX_ALTITUDE_M  16U
#define YRT_TM_OFFSET_VERTICAL_MS     20U
#define YRT_TM_OFFSET_ACCEL_X_G       24U
#define YRT_TM_OFFSET_ACCEL_Y_G       26U
#define YRT_TM_OFFSET_ACCEL_Z_G       28U
#define YRT_TM_OFFSET_ACCEL_ABS_G     30U
#define YRT_TM_OFFSET_ROLL_DEG        32U
#define YRT_TM_OFFSET_PITCH_DEG       34U
#define YRT_TM_OFFSET_YAW_DEG         36U
#define YRT_TM_OFFSET_GPS_LAT_DEG     38U
#define YRT_TM_OFFSET_GPS_LON_DEG     42U
#define YRT_TM_OFFSET_GPS_ALT_M       46U
#define YRT_TM_OFFSET_GPS_TIME        50U
#define YRT_TM_OFFSET_CRC16           54U
#define YRT_TM_PACKET_SIZE            56U
#define YRT_TM_CAN_STORAGE_SIZE       56U
#define YRT_TM_CAN_CHUNK_DATA_SIZE    7U
#define YRT_TM_CAN_CHUNK_COUNT        8U

#define YRT_TM_SCALE_2DP              100.0f
#define YRT_TM_SCALE_GPS_COORD        1000000.0f

_Static_assert((YRT_TM_OFFSET_CRC16 + 2U) == YRT_TM_PACKET_SIZE,
               "Telemetry offsets do not match packet size");
_Static_assert((YRT_TM_CAN_CHUNK_DATA_SIZE * YRT_TM_CAN_CHUNK_COUNT) == YRT_TM_PACKET_SIZE,
               "CAN chunks must cover the telemetry packet exactly");

#endif /* INC_TELEMETRY_PROTOCOL_H_ */
