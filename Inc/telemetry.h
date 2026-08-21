#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include <stdbool.h>

/* Gelen 56 byte'lık paketi alır, doğrular, ölçekler ve USB için char array'e çevirir */
bool Telemetry_ProcessPacket(const uint8_t* packet, char* usb_buffer);

#endif /* TELEMETRY_H */
