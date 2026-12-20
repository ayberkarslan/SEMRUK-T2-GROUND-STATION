#include "spi.h"
#include <stdbool.h>

/* E22-900M22S on SPI2. Poll SX1262 IRQ status, no RTOS or DIO ISR needed. */
static bool transfer(uint8_t *bytes, uint16_t length)
{
    uint32_t start = HAL_GetTick();
    while (HAL_GPIO_ReadPin(E22_BUSY_GPIO_Port, E22_BUSY_Pin)) {
        if (HAL_GetTick() - start >= 100U) return false;
    }
    HAL_GPIO_WritePin(SPI2_NSS_GPIO_Port, SPI2_NSS_Pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef result = HAL_SPI_TransmitReceive(&hspi2, bytes, bytes, length, 20U);
    HAL_GPIO_WritePin(SPI2_NSS_GPIO_Port, SPI2_NSS_Pin, GPIO_PIN_SET);
    return result == HAL_OK;
}

#define COMMAND(...) transfer((uint8_t[]){__VA_ARGS__}, sizeof((uint8_t[]){__VA_ARGS__}))

static bool init_radio(void)
{
    HAL_GPIO_WritePin(E22_RXEN_GPIO_Port, E22_RXEN_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RST_E22_900_GPIO_Port, RST_E22_900_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(RST_E22_900_GPIO_Port, RST_E22_900_Pin, GPIO_PIN_SET);
    HAL_Delay(10);

    const uint32_t frf = (868000000ULL << 25) / 32000000ULL;
    return COMMAND(0x80, 0) &&                      /* standby RC */
           COMMAND(0x97, 3, 0, 1, 0x40) &&          /* DIO3 TCXO 2.2 V, 5 ms */
           COMMAND(0x89, 0x7F) &&                   /* calibrate */
           COMMAND(0x98, 0xD7, 0xDB) &&             /* 863-870 MHz image */
           COMMAND(0x8A, 1) &&                      /* LoRa */
           COMMAND(0x86, frf >> 24, (uint8_t)(frf >> 16),
                   (uint8_t)(frf >> 8), (uint8_t)frf) &&
           COMMAND(0x95, 2, 2, 0, 1) &&             /* SX1262 +14 dBm PA profile */
           COMMAND(0x8E, 10, 4) &&                  /* +10 dBm, 200 us ramp */
           COMMAND(0x8B, 9, 4, 1, 0) &&             /* SF9, BW125, CR 4/5 */
           COMMAND(0x8C, 0, 8, 0, 1, 1, 0) &&       /* explicit, 1 byte, CRC */
           COMMAND(0x8F, 0, 0) &&                   /* FIFO base */
           COMMAND(0x08, 2, 1, 0, 0, 0, 0, 0, 0);  /* timeout and TxDone */
}

static bool send_test(void)
{
    if (!COMMAND(0x02, 0xFF, 0xFF) || !COMMAND(0x0E, 0, 0x00)) return false;
    HAL_GPIO_WritePin(E22_TXEN_GPIO_Port, E22_TXEN_Pin, GPIO_PIN_SET);
    if (!COMMAND(0x83, 0, 0x7D, 0)) return false;  /* 500 ms radio timeout */

    uint32_t start = HAL_GetTick();
    while (HAL_GetTick() - start < 600U) {
        HAL_Delay(2);
        uint8_t irq[] = {0x12, 0, 0, 0};
        if (!transfer(irq, sizeof irq) || (irq[2] & 2U)) return false;
        if (irq[3] & 1U) return true;
    }
    return false;
}

void E22_RunTest(void)
{
    bool ready = false;
    for (;;) {
        if (!ready) ready = init_radio();
        uint32_t start = HAL_GetTick();
        ready = ready && send_test();
        HAL_GPIO_WritePin(E22_TXEN_GPIO_Port, E22_TXEN_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(USER_LED2_GPIO_Port, USER_LED2_Pin,
                          ready ? GPIO_PIN_RESET : GPIO_PIN_SET);
        if (ready) HAL_GPIO_TogglePin(USER_LED1_GPIO_Port, USER_LED1_Pin);
        while (HAL_GetTick() - start < 1000U) __WFI();
    }
}
