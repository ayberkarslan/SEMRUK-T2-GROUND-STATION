#include "spi.h"
#include <stdbool.h>

typedef enum {
    E22_OK, E22_BUSY_TIMEOUT, E22_SPI_ERROR, E22_BAD_RESPONSE,
    E22_RADIO_TIMEOUT, E22_HOST_TIMEOUT
} E22_Error;

volatile struct {
    uint32_t cycles;
    bool connected;
    bool tx_active;
    uint32_t tx_attempts;
    uint32_t tx_done;
    uint32_t errors;
    E22_Error last_error;
    uint32_t last_done_ms;
    uint32_t tx_duration_ms;
    uint16_t irq;
    uint8_t status;
    uint8_t packet_type;
    uint8_t last_command;
} e22_live;

static bool fail(E22_Error error)
{
    e22_live.last_error = error;
    ++e22_live.errors;
    if (error == E22_BUSY_TIMEOUT || error == E22_SPI_ERROR || error == E22_BAD_RESPONSE)
        e22_live.connected = false;
    return false;
}

/* E22-900M22S on SPI2. Poll SX1262 IRQ status, no RTOS or DIO ISR needed. */
static bool transfer(uint8_t *bytes, uint16_t length)
{
    uint32_t start = HAL_GetTick();
    e22_live.last_command = bytes[0];
    while (HAL_GPIO_ReadPin(E22_BUSY_GPIO_Port, E22_BUSY_Pin)) {
        if (HAL_GetTick() - start >= 100U) return fail(E22_BUSY_TIMEOUT);
    }
    HAL_GPIO_WritePin(SPI2_NSS_GPIO_Port, SPI2_NSS_Pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef result = HAL_SPI_TransmitReceive(&hspi2, bytes, bytes, length, 20U);
    HAL_GPIO_WritePin(SPI2_NSS_GPIO_Port, SPI2_NSS_Pin, GPIO_PIN_SET);
    return result == HAL_OK || fail(E22_SPI_ERROR);
}

#define COMMAND(...) transfer((uint8_t[]){__VA_ARGS__}, sizeof((uint8_t[]){__VA_ARGS__}))

/* SX1262 GetPacketType returns status followed by the configured LoRa type. */
static bool probe_radio(void)
{
    uint8_t reply[] = {0x11, 0, 0};
    if (!transfer(reply, sizeof reply)) return false;
    e22_live.status = reply[1];
    e22_live.packet_type = reply[2];
    uint8_t mode = (reply[1] >> 4) & 7U;
    if ((mode != 2U && mode != 3U) || reply[2] != 1U)
        return fail(E22_BAD_RESPONSE);
    e22_live.connected = true;
    return true;
}

static bool init_radio(void)
{
    e22_live.connected = false;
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
    if (!probe_radio()) return false;
    ++e22_live.tx_attempts;
    if (!COMMAND(0x02, 0xFF, 0xFF) || !COMMAND(0x0E, 0, 0x00)) return false;
    HAL_GPIO_WritePin(E22_TXEN_GPIO_Port, E22_TXEN_Pin, GPIO_PIN_SET);
    if (!COMMAND(0x83, 0, 0x7D, 0)) return false;  /* 500 ms radio timeout */

    uint32_t start = HAL_GetTick();
    e22_live.tx_active = true;
    while (HAL_GetTick() - start < 600U) {
        HAL_Delay(2);
        uint8_t irq[] = {0x12, 0, 0, 0};
        if (!transfer(irq, sizeof irq)) return false;
        e22_live.irq = ((uint16_t)irq[2] << 8) | irq[3];
        if (irq[1] == 0 || irq[1] == 0xFF) return fail(E22_BAD_RESPONSE);
        if (irq[2] & 2U) return fail(E22_RADIO_TIMEOUT);
        if (irq[3] & 1U) {
            e22_live.last_done_ms = HAL_GetTick();
            e22_live.tx_duration_ms = e22_live.last_done_ms - start;
            ++e22_live.tx_done;
            return true;
        }
    }
    return fail(E22_HOST_TIMEOUT);
}

void E22_RunTest(void)
{
    bool ready = false;
    for (;;) {
        ++e22_live.cycles;
        if (!ready) ready = init_radio();
        uint32_t start = HAL_GetTick();
        ready = ready && send_test();
        e22_live.tx_active = false;
        HAL_GPIO_WritePin(E22_TXEN_GPIO_Port, E22_TXEN_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(USER_LED2_GPIO_Port, USER_LED2_Pin,
                          ready ? GPIO_PIN_RESET : GPIO_PIN_SET);
        if (ready) HAL_GPIO_TogglePin(USER_LED1_GPIO_Port, USER_LED1_Pin);
        while (HAL_GetTick() - start < 1000U) __WFI();
    }
}
