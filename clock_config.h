#ifndef CLOCK_CONFIG_H
#define CLOCK_CONFIG_H

#include <stdint.h>
#include "hw_access.h"

// 时钟芯片使能定义
#define LMX2594_EN 0

// LMX2594 0 (AD) SPI通信相关宏定义
#define LMX2594_0_SCLK_low()           hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2001*4, 0)
#define LMX2594_0_SCLK_high()          hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2001*4, 1)
#define LMX2594_0_SDIO_low()           hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2002*4, 0)
#define LMX2594_0_SDIO_high()          hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2002*4, 1)
#define LMX2594_0_CS_low()             hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2003*4, 0)
#define LMX2594_0_CS_high()            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2003*4, 1)

// LMX2594 1 (DA) SPI通信相关宏定义
#define LMX2594_1_SCLK_low()           hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3001*4, 0)
#define LMX2594_1_SCLK_high()          hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3001*4, 1)
#define LMX2594_1_SDIO_low()           hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3002*4, 0)
#define LMX2594_1_SDIO_high()          hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3002*4, 1)
#define LMX2594_1_CS_low()             hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3003*4, 0)
#define LMX2594_1_CS_high()            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3003*4, 1)

// LMK04832 SPI通信相关宏定义
#define LMK04832_A_RESET_HIGH()        hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1000*4, 1)
#define LMK04832_A_RESET_LOW()         hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1000*4, 0)
#define LMK04832_A_SYNC_HIGH()         hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1001*4, 1)
#define LMK04832_A_SYNC_LOW()          hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1001*4, 0)
#define LMK04832_A_CS_HIGH()           hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1002*4, 1)
#define LMK04832_A_CS_LOW()            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1002*4, 0)
#define LMK04832_A_SCLK_HIGH()         hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1003*4, 1)
#define LMK04832_A_SCLK_LOW()          hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1003*4, 0)
#define LMK04832_A_SDIO_HIGH()         hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1004*4, 1)
#define LMK04832_A_SDIO_LOW()          hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1004*4, 0)


// GPIO相关定义
#define MIOLED0 23

// 读写命令定义
#define Read_cmd  0x80
#define Write_cmd 0x00

// 外部声明常量数组
extern uint32_t LMK04828_EXT_LVPECL[];
extern uint32_t LMK04828_INT_LVPECL[];
extern uint32_t LMX2592_AD_PFD100_4000[];
extern uint32_t LMX2592_DA_PFD100_4000[];

// 函数声明
// LMK04832 SPI通信函数
void LMK04832_A_write_spi_24bit(uint32_t data);
uint8_t LMK04832_A_read_spi_24bit(uint16_t addr);

// LMX2594 SPI通信函数
uint32_t lmx2594_AD_spi_reg_write(uint32_t data);
uint16_t lmx2594_AD_spi_reg_read(uint8_t addr);
uint32_t lmx2594_DA_spi_reg_write(uint32_t data);
uint16_t lmx2594_DA_spi_reg_read(uint8_t addr);

// LMK04828配置函数
uint32_t LMK04828_Config_EXT(void);
uint32_t LMK04828_Config_INT(void);

// 时钟初始化函数
int clock_init(void);

#endif /* CLOCK_CONFIG_H */