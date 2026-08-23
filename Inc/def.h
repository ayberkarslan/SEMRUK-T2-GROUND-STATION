#ifndef DEF_H
#define DEF_H

#include <stdint.h>
#include "stm32f4xx_hal.h"

//sector 7ye yazdırıyoruz 128kb
#define CONFIG_FLASH_ADDRESS    0x08060000 
#define FLASH_FLAG     0xABCD1236 // 433 MHz ayarlarına geri dönüş için flag yenilendi

/* lora ve ebyte configleri*/
typedef struct {
    // ebyte
    uint16_t ebyte_address;         
    uint8_t  ebyte_net_id;          
    uint8_t  ebyte_channel;         
    uint8_t  ebyte_baud_rate;       
    uint8_t  ebyte_air_data_rate;   
    uint8_t  ebyte_power;           

    // lora
    uint32_t lora_frequency;         
    uint8_t  lora_spreading_factor;  
    uint8_t  lora_bandwidth;         
    uint8_t  lora_coding_rate;       
    uint8_t  lora_power;             

    /* --- Doğrulama --- */
    uint32_t magic_number;          
} SystemConfig_t;


extern SystemConfig_t sysConfig;


void Config_Init(void);
void Config_Save(void);

#endif 
