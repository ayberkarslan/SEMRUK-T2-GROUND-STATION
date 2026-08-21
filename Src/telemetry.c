#include "telemetry.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

// YRT API
#include "yrt_api.h"
#include "yrt_def.h"

static int16_t read_i16_le(const uint8_t* ptr) {
    u16_to_u8_2 val;
    val.u8[0] = ptr[0];
    val.u8[1] = ptr[1];
    return val.i16;
}

static int32_t read_i32_le(const uint8_t* ptr) {
    u32_to_u8 val;
    val.u8[0] = ptr[0];
    val.u8[1] = ptr[1];
    val.u8[2] = ptr[2];
    val.u8[3] = ptr[3];
    return val.i32;
}

static uint16_t read_u16_le(const uint8_t* ptr) {
    u16_to_u8_2 val;
    val.u8[0] = ptr[0];
    val.u8[1] = ptr[1];
    return val.u16;
}

static uint32_t read_u32_le(const uint8_t* ptr) {
    u32_to_u8 val;
    val.u8[0] = ptr[0];
    val.u8[1] = ptr[1];
    val.u8[2] = ptr[2];
    val.u8[3] = ptr[3];
    return val.u32;
}

bool Telemetry_ProcessPacket(const uint8_t* packet, char* usb_buffer) {
    // header check
    if (packet[0] != 0xAA || packet[1] != 0x55) {
        return false;
    }
    
    // crc kontrolü
    uint16_t received_crc = read_u16_le(&packet[54]);
    
    uint16_t calculated_crc = YRT_CRC_Calculate((uint8_t*)packet, 54);
    
    if (received_crc != calculated_crc) {
        return false; //crc hatalıysa
    }
    

    uint8_t systemMode = packet[2];
    uint32_t timeMs = read_u32_le(&packet[3]);
    uint8_t flightState = packet[7];
    
    float pressure = read_i32_le(&packet[8]) / 100.0f;
    float altitude = read_i32_le(&packet[12]) / 100.0f;
    float maxAltitude = read_i32_le(&packet[16]) / 100.0f;
    float verticalVelocity = read_i32_le(&packet[20]) / 100.0f;
    
    float accelX = read_i16_le(&packet[24]) / 100.0f;
    float accelY = read_i16_le(&packet[26]) / 100.0f;
    float accelZ = read_i16_le(&packet[28]) / 100.0f;
    float accelAbs = read_i16_le(&packet[30]) / 100.0f;
    
    float roll = read_i16_le(&packet[32]) / 100.0f;
    float pitch = read_i16_le(&packet[34]) / 100.0f;
    float yaw = read_i16_le(&packet[36]) / 100.0f;
    
    float gpsLatitude = read_i32_le(&packet[38]) / 1000000.0f;
    float gpsLongitude = read_i32_le(&packet[42]) / 1000000.0f;
    float gpsAltitude = read_i32_le(&packet[46]) / 100.0f;
    float gpsUtcTime = read_i32_le(&packet[50]) / 100.0f;
    
    // nan ya da inf var mı kontrol ediyoruz göndermeyeceğiz
    if (isnan(pressure) || isinf(pressure) || isnan(altitude) || isinf(altitude)) {
        return false;
    }
    
    // usb için çevir
    sprintf(usb_buffer, "TM,GROUND_TLC,1,%d,%lu,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.6f,%.6f,%.2f,%.2f,%04X\n",
            systemMode, timeMs, flightState, 
            pressure, altitude, maxAltitude, verticalVelocity,
            accelX, accelY, accelZ, accelAbs,
            roll, pitch, yaw,
            gpsLatitude, gpsLongitude, gpsAltitude, gpsUtcTime,
            received_crc);
            
    return true; // başarılı
}
