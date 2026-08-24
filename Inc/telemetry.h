#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include <stdbool.h>
#include "telemetry_protocol.h"

//liveden izlemek için önce buraya
typedef struct {
    uint8_t systemMode;
    uint32_t timeMs;
    uint8_t flightState;
    float pressure;
    float altitude;
    float maxAltitude;
    float verticalVelocity;
    float accelX;
    float accelY;
    float accelZ;
    float accelAbs;
    float roll;
    float pitch;
    float yaw;
    float gpsLatitude;
    float gpsLongitude;
    float gpsAltitude;
    float gpsUtcTime;
    uint16_t crc;
    uint16_t crc_calc; // Hata ayıklama için hesaplanan CRC
    uint32_t packet_counter;
} TLC_Live_Data_t;

extern TLC_Live_Data_t live_tlc_data;
extern uint8_t live_raw_packet[56];
extern uint8_t live_raw_packet[56];

/* Gelen 56 byte'lık paketi alır, doğrular (Modbus CRC) ve USB'ye ASCII satırı basar */
bool Telemetry_ProcessPacket(const uint8_t* packet, char* usb_buffer);
bool FYUK_ProcessPacket(uint8_t *rxBuffer, uint8_t length, char*usbBuffer);

#endif /* TELEMETRY_H */