import re
with open("Src/telemetry.c", "r") as f:
    text = f.read()

text = re.sub(r'bool Telemetry_ProcessPacket.*?return true; \n\}', 
'''bool Telemetry_ProcessPacket(const uint8_t* packet, char* usb_buffer) {
    if (packet[0] != YRT_TM_HEADER_BYTE_0 || packet[1] != YRT_TM_HEADER_BYTE_1) {
        return false;
    }

    uint16_t received_crc = packet[YRT_TM_OFFSET_CRC16] | (packet[YRT_TM_OFFSET_CRC16 + 1] << 8);
    uint16_t calculated_crc = crc16_modbus(packet, YRT_TM_OFFSET_CRC16);
    
    uint8_t systemMode = packet[2];
    uint32_t timeMs = read_i32_le(&packet[3]);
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

    live_tlc_data.systemMode = systemMode;
    live_tlc_data.timeMs = timeMs;
    live_tlc_data.flightState = flightState;
    live_tlc_data.pressure = pressure;
    live_tlc_data.altitude = altitude;
    live_tlc_data.maxAltitude = maxAltitude;
    live_tlc_data.verticalVelocity = verticalVelocity;
    live_tlc_data.accelX = accelX;
    live_tlc_data.accelY = accelY;
    live_tlc_data.accelZ = accelZ;
    live_tlc_data.accelAbs = accelAbs;
    live_tlc_data.roll = roll;
    live_tlc_data.pitch = pitch;
    live_tlc_data.yaw = yaw;
    live_tlc_data.gpsLatitude = gpsLatitude;
    live_tlc_data.gpsLongitude = gpsLongitude;
    live_tlc_data.gpsAltitude = gpsAltitude;
    live_tlc_data.gpsUtcTime = gpsUtcTime;
    live_tlc_data.crc = received_crc;
    live_tlc_data.crc_calc = calculated_crc;

    memcpy(live_raw_packet, packet, 56);
    
    sprintf(usb_buffer, "TM,GROUND_TLC,1,%d,%lu,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.6f,%.6f,%.2f,%.2f,%04X\\n",
            systemMode, timeMs, flightState, 
            pressure, altitude, maxAltitude, verticalVelocity,
            accelX, accelY, accelZ, accelAbs,
            roll, pitch, yaw,
            gpsLatitude, gpsLongitude, gpsAltitude, gpsUtcTime,
            received_crc);

    return true; 
}''', text, flags=re.DOTALL)

with open("Src/telemetry.c", "w") as f:
    f.write(text)
