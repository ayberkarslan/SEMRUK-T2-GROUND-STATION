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

data = bytearray([0]*54)
data[0] = 0xAA
data[1] = 0x55
c = crc16_modbus(data)
print(f"{c:04X}")
