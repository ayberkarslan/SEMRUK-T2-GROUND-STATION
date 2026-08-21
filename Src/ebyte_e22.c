#include "ebyte_e22.h"
#include <string.h>

// SX1262 Komut Opcodeleri
#define SX126X_CMD_SET_STANDBY          0x80
#define SX126X_CMD_SET_PACKET_TYPE      0x8A
#define SX126X_CMD_SET_RF_FREQ          0x86
#define SX126X_CMD_SET_PA_CONFIG        0x95
#define SX126X_CMD_SET_TX_PARAMS        0x8E
#define SX126X_CMD_SET_MODULATION_PARAMS 0x8B
#define SX126X_CMD_SET_PACKET_PARAMS    0x8C
#define SX126X_CMD_WRITE_BUFFER         0x0E
#define SX126X_CMD_READ_BUFFER          0x1E
#define SX126X_CMD_SET_DIO_IRQ_PARAMS   0x08
#define SX126X_CMD_GET_IRQ_STATUS       0x12
#define SX126X_CMD_CLEAR_IRQ_STATUS     0x02
#define SX126X_CMD_SET_RX               0x82
#define SX126X_CMD_SET_TX               0x83
#define SX126X_CMD_SET_DIO2_AS_RFSWITCH 0x9D

static void E22_WaitBusy(E22_HandleTypeDef *he22) {
    // SX1262'nin BUSY pini HIGH oldugu surece SPI gonderilemez.
    while (HAL_GPIO_ReadPin(he22->busy_port, he22->busy_pin) == GPIO_PIN_SET) {}
}

static void E22_WriteCommand(E22_HandleTypeDef *he22, uint8_t cmd, uint8_t *buffer, uint16_t size) {
    E22_WaitBusy(he22);
    HAL_GPIO_WritePin(he22->nss_port, he22->nss_pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(he22->hspi, &cmd, 1, HAL_MAX_DELAY);
    if (size > 0 && buffer != NULL) {
        HAL_SPI_Transmit(he22->hspi, buffer, size, HAL_MAX_DELAY);
    }
    HAL_GPIO_WritePin(he22->nss_port, he22->nss_pin, GPIO_PIN_SET);
}

static void E22_ReadCommand(E22_HandleTypeDef *he22, uint8_t cmd, uint8_t *buffer, uint16_t size) {
    E22_WaitBusy(he22);
    HAL_GPIO_WritePin(he22->nss_port, he22->nss_pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(he22->hspi, &cmd, 1, HAL_MAX_DELAY);
    uint8_t nop = 0x00;
    HAL_SPI_Transmit(he22->hspi, &nop, 1, HAL_MAX_DELAY); // SX1262 Status Byte
    if (size > 0 && buffer != NULL) {
        HAL_SPI_Receive(he22->hspi, buffer, size, HAL_MAX_DELAY);
    }
    HAL_GPIO_WritePin(he22->nss_port, he22->nss_pin, GPIO_PIN_SET);
}

bool E22_Init(E22_HandleTypeDef *he22) {
    // 1. Hardware Reset
    HAL_GPIO_WritePin(he22->rst_port, he22->rst_pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(he22->rst_port, he22->rst_pin, GPIO_PIN_SET);
    HAL_Delay(10);
    
    E22_WaitBusy(he22);

    // 2. Set Standby
    uint8_t standbyMode = 0x00; // STDBY_RC
    E22_WriteCommand(he22, SX126X_CMD_SET_STANDBY, &standbyMode, 1);

    // 3. Set Packet Type (LoRa = 0x01)
    uint8_t packetType = 0x01; 
    E22_WriteCommand(he22, SX126X_CMD_SET_PACKET_TYPE, &packetType, 1);

    // 4. Set RF Frequency (Frf = freq * 2^25 / 32000000)
    uint32_t frf = (uint32_t)((double)he22->frequency * (double)33554432 / (double)32000000);
    uint8_t bufFreq[4] = {(frf >> 24) & 0xFF, (frf >> 16) & 0xFF, (frf >> 8) & 0xFF, frf & 0xFF};
    E22_WriteCommand(he22, SX126X_CMD_SET_RF_FREQ, bufFreq, 4);

    // 5. PA Config (SX1262 icin Maksimum 22dBm Ayari)
    uint8_t paConfig[4] = {0x04, 0x07, 0x00, 0x01}; 
    E22_WriteCommand(he22, SX126X_CMD_SET_PA_CONFIG, paConfig, 4);

    // 6. Tx Params
    uint8_t txParams[2] = {he22->tx_power, 0x02}; // Guc ve RampTime
    E22_WriteCommand(he22, SX126X_CMD_SET_TX_PARAMS, txParams, 2);

    // 7. Modulation Params
    // Parametreler: SF, BW, CR (4/5), LowDataRateOptimize(Off)
    uint8_t modParams[4] = {he22->sf, he22->bw, 0x01, 0x00}; 
    E22_WriteCommand(he22, SX126X_CMD_SET_MODULATION_PARAMS, modParams, 4);

    // 8. Packet Params
    // Preamble(2), Header(Explicit), PayloadLen(255), CRC(On), InvertIQ(Off)
    uint8_t pktParams[6] = {0x00, 0x08, 0x00, 0xFF, 0x01, 0x00}; 
    E22_WriteCommand(he22, SX126X_CMD_SET_PACKET_PARAMS, pktParams, 6);
    
    // 9. DIO2 pini RF Switch kontrolcusu olarak ayarlanmali
    uint8_t dio2Mode = 0x01;
    E22_WriteCommand(he22, SX126X_CMD_SET_DIO2_AS_RFSWITCH, &dio2Mode, 1);

    return true;
}

void E22_SetModeRX(E22_HandleTypeDef *he22) {
    // RX/TX pinlerini RX modu icin ayarla
    HAL_GPIO_WritePin(he22->rxen_port, he22->rxen_pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(he22->txen_port, he22->txen_pin, GPIO_PIN_RESET);
    
    uint8_t rxParams[3] = {0xFF, 0xFF, 0xFF}; // Continuous Rx Mode
    E22_WriteCommand(he22, SX126X_CMD_SET_RX, rxParams, 3);
}

void E22_Transmit(E22_HandleTypeDef *he22, uint8_t *data, uint8_t length) {
    // RX/TX pinlerini TX modu icin ayarla
    HAL_GPIO_WritePin(he22->rxen_port, he22->rxen_pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(he22->txen_port, he22->txen_pin, GPIO_PIN_SET);

    // Packet payload uzunlugunu guncelle
    uint8_t pktParams[6] = {0x00, 0x08, 0x00, length, 0x01, 0x00};
    E22_WriteCommand(he22, SX126X_CMD_SET_PACKET_PARAMS, pktParams, 6);

    // Buffer'a veri yaz
    E22_WaitBusy(he22);
    HAL_GPIO_WritePin(he22->nss_port, he22->nss_pin, GPIO_PIN_RESET);
    uint8_t cmd = SX126X_CMD_WRITE_BUFFER;
    uint8_t offset[2] = {0x00, 0x00};
    HAL_SPI_Transmit(he22->hspi, &cmd, 1, HAL_MAX_DELAY);
    HAL_SPI_Transmit(he22->hspi, offset, 2, HAL_MAX_DELAY); // Adres (0x00)
    HAL_SPI_Transmit(he22->hspi, data, length, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(he22->nss_port, he22->nss_pin, GPIO_PIN_SET);

    // Iletimi baslat
    uint8_t txParams[3] = {0x00, 0x00, 0x00}; // Timeout yok
    E22_WriteCommand(he22, SX126X_CMD_SET_TX, txParams, 3);
}

bool E22_Receive(E22_HandleTypeDef *he22, uint8_t *data, uint8_t *length) {
    // DIO1 pini high ise IRQ alinmistir, veya manuel IRQ sorgula
    uint8_t irqStatus[2];
    E22_ReadCommand(he22, SX126X_CMD_GET_IRQ_STATUS, irqStatus, 2);
    
    if (irqStatus[1] & 0x02) { // 0x02 = RxDone Flag
        // Buffer Status Oku
        uint8_t bufStatus[2]; 
        uint8_t cmd_stat = 0x13; // 0x13 = GetRxBufferStatus
        E22_ReadCommand(he22, cmd_stat, bufStatus, 2); 
        
        *length = bufStatus[0];
        
        // Payloadu Cek
        E22_WaitBusy(he22);
        HAL_GPIO_WritePin(he22->nss_port, he22->nss_pin, GPIO_PIN_RESET);
        uint8_t rcmd = SX126X_CMD_READ_BUFFER;
        HAL_SPI_Transmit(he22->hspi, &rcmd, 1, HAL_MAX_DELAY);
        uint8_t offset[2] = {bufStatus[1], 0x00}; // Pointer
        HAL_SPI_Transmit(he22->hspi, offset, 2, HAL_MAX_DELAY);
        HAL_SPI_Receive(he22->hspi, data, *length, HAL_MAX_DELAY);
        HAL_GPIO_WritePin(he22->nss_port, he22->nss_pin, GPIO_PIN_SET);
        
        // IRQ'yu Temizle
        uint8_t clearIrq[2] = {0x03, 0xFF}; // Clear all
        E22_WriteCommand(he22, SX126X_CMD_CLEAR_IRQ_STATUS, clearIrq, 2);
        return true;
    }
    return false;
}
