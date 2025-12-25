/*
 * rfdc_init.c - RFDC控制器初始化实现
 * 提供RF-DAC和RF-ADC的初始化和配置功能
 */

#include "rfdc_init.h"
#include "hw_access.h"
#include "xrfdc.h"
#include "xrfdc_mts.h"
#include "mmap_io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define XRFDC_BASE_ADDR 0xA0000000
#define XRFDC_DEV_SIZE  0x0003FFFF
#define RFDC_DEVICE_ID  0

static XRFdc RFdcInst;

// RFDC寄存器偏移量定义
#define RFDC_REG_DAC_ENABLE        0x00000000
#define RFDC_REG_ADC_ENABLE        0x00000004
#define RFDC_REG_DAC_RESET         0x00000008
#define RFDC_REG_ADC_RESET         0x0000000C
#define RFDC_REG_MTS_CONFIG        0x00000010
#define RFDC_REG_MTS_STATUS        0x00000014
#define RFDC_REG_DAC_NYQUIST       0x00000020
#define RFDC_REG_ADC_NYQUIST       0x00000024
#define RFDC_REG_DAC_MIXER(tile, block) (0x00010000 + (tile << 16) + (block << 8))
#define RFDC_REG_ADC_MIXER(tile, block) (0x00020000 + (tile << 16) + (block << 8))

// 默认RFDC配置
static const rfdc_config_t default_rfdc_config = {
    .dac_frequency = 4000000000,  // 4GHz
    .adc_frequency = 4000000000,  // 4GHz
    .dac_nyquist_zone = 1,
    .adc_nyquist_zone = 1,
    .dac_decimation = 1,
    .adc_decimation = 1,
    .enable_mts = 1
};

/**
 * @brief 初始化RFDC控制器
 * @return 成功返回0，失败返回-1
 */
int rfdc_init(void) {
    int Status;
    
    printf("Initializing RFDC controller...\n");
    
    XRFdc_Config* RFdcConfigPtr;
    XRFdc* RFdcInstPtr = &RFdcInst;
    XRFdc_IPStatus IPStatus;
    XRFdc_IPStatus* IPStatusPtr = &IPStatus;
    
    u32 ret;
	ret = mmap_open(XRFDC_BASE_ADDR, XRFDC_DEV_SIZE);
	if (ret < 0)
	{
		printf("RFDC MEM can't be opened!\n");
		return -1;
	}else{
        printf("RFDC MEM opened successfully\n");
    }
    // 查找RFDC设备配置
    RFdcConfigPtr = XRFdc_LookupConfig(RFDC_DEVICE_ID);
    if (RFdcConfigPtr == NULL) {
        printf("Error: Failed to find RFDC device configuration\n");
        return -1;
    }else{
        printf("RFDC device configuration found\n");
    }
    
    // 初始化RFDC实例
    Status = XRFdc_CfgInitialize(RFdcInstPtr, RFdcConfigPtr);
    if (Status != XRFDC_SUCCESS) {
        printf("Error: RFDC initialization failed with status %d\n", Status);
        return -1;
    }else{
        printf("RFDC initialization completed successfully\n");
    }   
    
    // 检查ADC状态
    for (int tile = 0; tile < 4; ++tile) {
        for (int block = 0; block < 2; ++block) {
            XRFdc_GetIPStatus(RFdcInstPtr, IPStatusPtr);
            printf("ADC Tile %d Block %d - Enabled: %d, State: %d, PLL State: %d\n", 
                   tile, block, 
                   IPStatusPtr->ADCTileStatus[tile].IsEnabled,
                   IPStatusPtr->ADCTileStatus[tile].TileState,
                   IPStatusPtr->ADCTileStatus[tile].PLLState);
        }
    }
    
    XRFdc_MultiConverter_Sync_Config ADC_Sync_Config,DAC_Sync_Config;
	XRFdc_MultiConverter_Init(&ADC_Sync_Config, 0, 0);
	XRFdc_MultiConverter_Init(&DAC_Sync_Config, 0, 0);
	ADC_Sync_Config.Tiles = 0x0F;
	int status_adc = 0;
	u32 factor;
	ADC_Sync_Config.Target_Latency = -1;
	status_adc = XRFdc_MultiConverter_Sync(RFdcInstPtr, XRFDC_ADC_TILE, &ADC_Sync_Config);
	
	if(status_adc == XRFDC_MTS_OK){
		printf("INFO : ADC Multi-Tile-Sync completed successfully\n");
	}else{
		printf("ERROR : ADC Multi-Tile-Sync did not complete successfully. Error code is %u \n",status_adc);
	}


	printf("\n\n=== Multi-Tile Sync Report ===\n");
	for(int i=0; i<4; i++) {
		 if((1<<i)&ADC_Sync_Config.Tiles) {
				 XRFdc_GetDecimationFactor(RFdcInstPtr, i, 0, &factor);
				 printf("ADC%d: Latency(T1) =%3d, Adjusted Delay"
				 "Offset(T%d) =%3d\n", i, ADC_Sync_Config.Latency[i],
						 factor, ADC_Sync_Config.Offset[i]);
		 }
	 }
    printf("RFDC initialization completed\n");
    
    // 关闭内存映射
    mmap_close();
    
    return 0;
}

/**
 * @brief 配置RFDC参数
 * @param config RFDC配置参数
 * @return 成功返回0，失败返回-1
 */
int rfdc_configure(const rfdc_config_t *config) {
    int ret = 0; // 声明返回值变量
    
    if (config == NULL) {
        printf("Error: Invalid RFDC configuration\n");
        return -1;
    }
    
    printf("Configuring RFDC: DAC=%dHz, ADC=%dHz\n", 
           config->dac_frequency, config->adc_frequency);
    
    // 设置Nyquist区
    hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_DAC_NYQUIST, config->dac_nyquist_zone);
    hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_ADC_NYQUIST, config->adc_nyquist_zone);
    
    // 配置MTS
    if (config->enable_mts) {
        hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_MTS_CONFIG, 0x1);
    } else {
        hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_MTS_CONFIG, 0x0);
    }
    
    // 配置默认的Mixer设置
    for (uint8_t tile = 0; tile < RFDC_DAC_TILE_COUNT; tile++) {
        for (uint8_t block = 0; block < RFDC_DAC_BLOCKS_PER_TILE; block++) {
            // 设置默认的DAC mixer频率
            uint32_t mixer_freq = config->dac_frequency / 4;
            ret |= rfdc_configure_dac_mixer(tile, block, mixer_freq);
        }
    }
    
    for (uint8_t tile = 0; tile < RFDC_ADC_TILE_COUNT; tile++) {
        for (uint8_t block = 0; block < RFDC_ADC_BLOCKS_PER_TILE; block++) {
            // 设置默认的ADC mixer频率
            uint32_t mixer_freq = config->adc_frequency / 4;
            ret |= rfdc_configure_adc_mixer(tile, block, mixer_freq);
        }
    }
    
    return (ret == 0) ? 0 : -1;
}

/**
 * @brief 启动DAC
 * @return 成功返回0，失败返回-1
 */
int rfdc_start_dac(void) {
    printf("Starting DAC...\n");
    hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_DAC_ENABLE, 0x1);
    return 0;
}

/**
 * @brief 停止DAC
 * @return 成功返回0，失败返回-1
 */
int rfdc_stop_dac(void) {
    printf("Stopping DAC...\n");
    hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_DAC_ENABLE, 0x0);
    return 0;
}

/**
 * @brief 启动ADC
 * @return 成功返回0，失败返回-1
 */
int rfdc_start_adc(void) {
    printf("Starting ADC...\n");
    hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_ADC_ENABLE, 0x1);
    return 0;
}

/**
 * @brief 停止ADC
 * @return 成功返回0，失败返回-1
 */
int rfdc_stop_adc(void) {
    printf("Stopping ADC...\n");
    hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_ADC_ENABLE, 0x0);
    return 0;
}

/**
 * @brief 执行多tile同步(MTS)
 * @return 成功返回0，失败返回-1
 */
int rfdc_perform_mts(void) {
    uint32_t status = 0;
    int timeout = 1000;  // 1000ms超时
    
    printf("Performing Multi-Tile Synchronization (MTS)...\n");
    
    // 触发MTS
    hw_write32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_MTS_CONFIG, 0x3);  // 0x3表示触发同步
    
    // 等待同步完成
    while (timeout > 0) {
        status = hw_read32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_MTS_STATUS);
        
        if (status & 0x1) {  // 检查同步完成标志
            printf("MTS completed successfully\n");
            return 0;
        }
        
        usleep(1000);  // 1ms延时
        timeout--;
    }
    
    printf("MTS timeout\n");
    return -1;
}

/**
 * @brief 配置DAC mixer
 * @param tile DAC tile编号
 * @param block DAC block编号
 * @param frequency 混频器频率
 * @return 成功返回0，失败返回-1
 */
int rfdc_configure_dac_mixer(uint8_t tile, uint8_t block, uint32_t frequency) {
    if (tile >= RFDC_DAC_TILE_COUNT || block >= RFDC_DAC_BLOCKS_PER_TILE) {
        printf("Error: Invalid DAC tile or block number\n");
        return -1;
    }
    
    // 计算混频器配置值
    // 这里假设频率值直接映射到寄存器
    // 实际实现需要根据硬件规格进行转换
    uint32_t reg_value = frequency;
    uint32_t reg_offset = RFDC_REG_DAC_MIXER(tile, block);
    
    printf("Configuring DAC mixer: tile=%d, block=%d, freq=%dHz\n", 
           tile, block, frequency);
    
    hw_write32(AXI_LITE2USER_BASE_ADDR + reg_offset, reg_value);
    return 0;
}

/**
 * @brief 配置ADC mixer
 * @param tile ADC tile编号
 * @param block ADC block编号
 * @param frequency 混频器频率
 * @return 成功返回0，失败返回-1
 */
int rfdc_configure_adc_mixer(uint8_t tile, uint8_t block, uint32_t frequency) {
    if (tile >= RFDC_ADC_TILE_COUNT || block >= RFDC_ADC_BLOCKS_PER_TILE) {
        printf("Error: Invalid ADC tile or block number\n");
        return -1;
    }
    
    // 计算混频器配置值
    // 这里假设频率值直接映射到寄存器
    // 实际实现需要根据硬件规格进行转换
    uint32_t reg_value = frequency;
    uint32_t reg_offset = RFDC_REG_ADC_MIXER(tile, block);
    
    printf("Configuring ADC mixer: tile=%d, block=%d, freq=%dHz\n", 
           tile, block, frequency);
    
    hw_write32(AXI_LITE2USER_BASE_ADDR + reg_offset, reg_value);
    return 0;
}

/**
 * @brief 检查RFDC状态
 * @return 成功返回0，失败返回-1
 */
int rfdc_check_status(void) {
    uint32_t dac_enable, adc_enable, mts_status;
    
    dac_enable = hw_read32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_DAC_ENABLE);
    adc_enable = hw_read32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_ADC_ENABLE);
    mts_status = hw_read32(AXI_LITE2USER_BASE_ADDR + RFDC_REG_MTS_STATUS);
    
    printf("RFDC Status:\n");
    printf("  DAC: %s\n", (dac_enable & 0x1) ? "Enabled" : "Disabled");
    printf("  ADC: %s\n", (adc_enable & 0x1) ? "Enabled" : "Disabled");
    printf("  MTS: %s\n", (mts_status & 0x1) ? "Synchronized" : "Not Synchronized");
    
    return 0;
}
