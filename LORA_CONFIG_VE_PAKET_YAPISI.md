# Roket (TLC) LoRa Konfigürasyonu ve Paket Yapısı

Bu doküman `/home/ayberk/YRT_Projects/STARTDUST-T2-TLC/` dizinindeki roket projesi incelenerek oluşturulmuştur. Yer İstasyonu tarafının bu ayarlara birebir uyması gerekmektedir.

## 1. LoRa Konfigürasyonları (SX1276 / RFM98)

Roket (TLC) tarafında tanımlanan LoRa ayarları şu şekildedir:

*   **Frekans:** `433.000` MHz
*   **Bandwidth (BW):** `BW_125KHz` (Kütüphanedeki karşılığı: `7`)
*   **Spreading Factor (SF):** `SF_7` (Kütüphanedeki karşılığı: `7`)
*   **Power (TX Gücü):** `POWER_20db` (Alıcı tarafını etkilemez)

> **NOT:** Hem Yer İstasyonunda hem de Rokette `SF_7` makrosu arka planda `7` rakamına eşittir. Yer İstasyonundaki yapılandırmada direkt `7` olarak kullanılması teknik bir soruna yol açmaz, ancak okunabilirlik açısından iki tarafta da `SF_7` yazılması iyi bir standarttır.

---

## 2. Telemetri Paket Yapısı (Byte Dizilimi)

Roket, verilerini `uint8_t` (Byte) dizisi halinde, **Little-Endian** formatında paketler. Çoğu değer, ondalıklı kısımlarını korumak için belirli bir katsayı (`100` veya `1000000`) ile çarpılarak tam sayıya dönüştürülür. Paket toplam **56 Byte** uzunluğundadır.

**Paket Boyutu:** `YRT_TM_PACKET_SIZE` = 56 Byte
**CRC Doğrulaması:** Modbus CRC-16 (Paketin ilk 54 byte'ı üzerinden hesaplanır ve 54. ve 55. bytelara yazılır.)

| Offset (Byte) | Veri Adı | Veri Tipi (C Tipi) | Çarpan (Scale) | Açıklama |
| :--- | :--- | :--- | :--- | :--- |
| `0` | Header Byte 0 | `uint8_t` | Yok | Her zaman `0xAA` |
| `1` | Header Byte 1 | `uint8_t` | Yok | Her zaman `0x55` |
| `2` | System Mode | `uint8_t` | Yok | Sistemin çalışma modu |
| `3` - `6` | Packet Time | `uint32_t` | Yok | Milisaniye cinsinden paket zamanı |
| `7` | Flight State | `uint8_t` | Yok | Uçuş durum kodu |
| `8` - `11` | Pressure | `int32_t` | `x 100` | Basınç (hPa) |
| `12` - `15` | Altitude | `int32_t` | `x 100` | Yükseklik (Metre) |
| `16` - `19` | Max Altitude | `int32_t` | `x 100` | Maksimum İrtifa (Metre) |
| `20` - `23` | Vertical Velocity | `int32_t` | `x 100` | Dikey Hız (m/s) |
| `24` - `25` | Accel X | `int16_t` | `x 100` | X Ekseni İvmesi (G) |
| `26` - `27` | Accel Y | `int16_t` | `x 100` | Y Ekseni İvmesi (G) |
| `28` - `29` | Accel Z | `int16_t` | `x 100` | Z Ekseni İvmesi (G) |
| `30` - `31` | Accel Abs | `int16_t` | `x 100` | Mutlak İvme (G) |
| `32` - `33` | Roll Angle | `int16_t` | `x 100` | Roll Açısı (Derece) |
| `34` - `35` | Pitch Angle | `int16_t` | `x 100` | Pitch Açısı (Derece) |
| `36` - `37` | Yaw Angle | `int16_t` | `x 100` | Yaw Açısı (Derece) |
| `38` - `41` | GPS Latitude | `int32_t` | `x 1000000`| GPS Enlem (Derece) |
| `42` - `45` | GPS Longitude | `int32_t` | `x 1000000`| GPS Boylam (Derece) |
| `46` - `49` | GPS Altitude | `int32_t` | `x 100` | GPS Yüksekliği (Metre) |
| `50` - `53` | GPS UTC Time | `int32_t` | `x 100` | GPS UTC Zamanı |
| `54` - `55` | CRC-16 Modbus| `uint16_t` | Yok | İlk 54 byte'ın Modbus CRC hesaplaması |

---

## 3. Sonuç
Yukarıdaki değerlerin Yer İstasyonundaki ayrıştırma (parsing) sistemiyle birebir aynı olduğu doğrulanmıştır. Her iki taraftaki CRC hesaplama kodları, polinomları (`0xA001`) ve okuma offsetleri tamamen aynıdır.
