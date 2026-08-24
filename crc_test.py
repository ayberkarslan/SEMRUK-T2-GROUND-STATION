import struct

def crc16_modbus(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc

# Reconstruct the 54-byte array
data = bytearray([0]*54)
data[0] = 0xAA
data[1] = 0x55

# Bytes 38-53
data[38:54] = bytes([
    144, 33, 77, 117,
    15, 224, 81, 186,
    226, 7, 5, 66,
    138, 84, 170, 184
])

calculated_crc = crc16_modbus(data)
print(f"Calculated CRC: {calculated_crc} (0x{calculated_crc:04X})")
print(f"Expected CRC: {0xE71C} (0xE71C)")

