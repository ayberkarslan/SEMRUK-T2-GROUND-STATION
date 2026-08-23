#include "def.h"
#include <string.h>
#include "LoRa.h"

SystemConfig_t sysConfig;

void Config_Init(void) {
    SystemConfig_t* flashConfig = (SystemConfig_t*)CONFIG_FLASH_ADDRESS;
    
    // flashta magic number flagı varsa veriyi flashtan çekiyoruz
    if (flashConfig->magic_number == FLASH_FLAG) {
        memcpy(&sysConfig, flashConfig, sizeof(SystemConfig_t));
    } else {
        // yoksa varsayılanlar
        sysConfig.ebyte_address = 0x0000;
        sysConfig.ebyte_net_id = 0x00;
        sysConfig.ebyte_channel = 0x0F;
        sysConfig.ebyte_baud_rate = 0x03; 
        sysConfig.ebyte_air_data_rate = 0x02; 
        sysConfig.ebyte_power = 0x00; 
        
        sysConfig.lora_frequency = 433; // Doğrudan 433 MHz
        sysConfig.lora_spreading_factor = 7;
        sysConfig.lora_bandwidth = 7;         // 125KHz
        sysConfig.lora_coding_rate = 1; 
        sysConfig.lora_power = POWER_17db; 
        sysConfig.magic_number = FLASH_FLAG;
    }
}

void Config_Save(void) {
    HAL_FLASH_Unlock();
    FLASH_EraseInitTypeDef eraseStruct;
    uint32_t sectorError;
    
    // yazmadan önce sector 7deki çöpleri sil
    eraseStruct.TypeErase = FLASH_TYPEERASE_SECTORS;
    eraseStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    eraseStruct.Sector = FLASH_SECTOR_7;
    eraseStruct.NbSectors = 1;
    
    HAL_FLASHEx_Erase(&eraseStruct, &sectorError);
    
    // structı bölüp yazdırıypruz
    uint32_t* pData = (uint32_t*)&sysConfig;
    uint32_t numWords = (sizeof(SystemConfig_t) + 3) / 4;
    
    for (uint32_t i = 0; i < numWords; i++) {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, CONFIG_FLASH_ADDRESS + (i*4), pData[i]);
    }
    
    HAL_FLASH_Lock();
}
