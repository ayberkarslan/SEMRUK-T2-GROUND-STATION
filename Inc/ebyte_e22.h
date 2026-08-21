#ifndef EBYTE_E22_H
#define EBYTE_E22_H

#include "stm32f4xx_hal.h"
#include <stdbool.h>

/* Ebyte E22-900M22S (SX1262) Professional HAL Driver */

typedef struct {
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *nss_port;
    uint16_t nss_pin;
    GPIO_TypeDef *busy_port;
    uint16_t busy_pin;
    GPIO_TypeDef *rst_port;
    uint16_t rst_pin;
    GPIO_TypeDef *dio1_port;
    uint16_t dio1_pin;
    
    // RF Switch (Ebyte kartlarina ozel RX/TX yonlendirmesi)
    GPIO_TypeDef *rxen_port;
    uint16_t rxen_pin;
    GPIO_TypeDef *txen_port;
    uint16_t txen_pin;
    
    uint32_t frequency; // Ornek: 868000000
    uint8_t tx_power;   // Ornek: 22 (dBm)
    uint8_t sf;         // Spreading Factor (5-12)
    uint8_t bw;         // Bandwidth (4=125k, 5=250k, 6=500k)
} E22_HandleTypeDef;

// Fonksiyon prototipleri
bool E22_Init(E22_HandleTypeDef *he22);
void E22_SetModeRX(E22_HandleTypeDef *he22);
void E22_Transmit(E22_HandleTypeDef *he22, uint8_t *data, uint8_t length);
bool E22_Receive(E22_HandleTypeDef *he22, uint8_t *data, uint8_t *length);

#endif // EBYTE_E22_H
