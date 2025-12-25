/*
 * hw_access.c - 硬件访问实现
 * 提供Linux环境下通过mmap访问硬件寄存器的功能
 */

#include "hw_access.h"
#include "sysmon.h"
#include <stdio.h>
#include <stdlib.h>

// Linux环境头文件
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

// 全局变量定义
volatile uint32_t *axi_lite_base = NULL;
int axi_lite_fd = -1;  // 与头文件声明一致

// DDC模式全局变量定义
uint8_t ddc_mode = 0x01; // 默认DDC模式：210MHz带宽

/**
 * @brief 初始化硬件访问接口
 * @return 成功返回0，失败返回-1
 */
int hw_init(void) {
    printf("=== 初始化AXI Lite硬件访问 ===\n");
    printf("目标地址: 0x%08X\n", BASE_ADDR_32BIT);
    printf("映射大小: 0x%X bytes\n", AXI_LITE_MAP_SIZE);
    
    // 打开设备文件
    printf("打开/dev/mem...\n");
    axi_lite_fd = open(DEV_MEM_PATH, O_RDWR | O_SYNC);
    if (axi_lite_fd < 0) {
        perror("Error opening /dev/mem");
        printf("Please run with root privileges\n");
        return -1;
    }
    printf("/dev/mem opened successfully\n");
    
    // Linux平台下的mmap实现
    printf("Mapping memory...\n");
    void *map_result = mmap(NULL, AXI_LITE_MAP_SIZE, PROT_READ | PROT_WRITE,
                          MAP_SHARED, axi_lite_fd, (off_t)(BASE_ADDR_32BIT));
    
    // 检查映射是否成功
    if (map_result == MAP_FAILED) {
        perror("Memory mapping failed");
        close(axi_lite_fd);
        axi_lite_fd = -1;
        axi_lite_base = NULL;
        return -1;
    }
    
    axi_lite_base = (volatile uint32_t *)map_result;
    printf("Memory mapped successfully\n");
    printf("Virtual address: %p\n", axi_lite_base);
    printf("内存映射成功: 物理地址 0x%08X -> 虚拟地址 %p\n", BASE_ADDR_32BIT, axi_lite_base);
    
    return 0;
}

/**
 * @brief 关闭硬件访问，释放资源
 */
void hw_close(void) {
    // 释放真实资源
    if (axi_lite_base != NULL && axi_lite_base != MAP_FAILED) {
        munmap((void *)axi_lite_base, AXI_LITE_MAP_SIZE);
        axi_lite_base = NULL;
    }

    if (axi_lite_fd >= 0) {
        close(axi_lite_fd);
        axi_lite_fd = -1;
    }

    printf("Hardware access resources released\n");
}

// hw_read_reg和hw_write_reg函数已移除，改用头文件中的内联函数hw_read32和hw_write32

// DDC模式全局变量已在文件顶部定义

/**
 * @brief 查询PL状态信息
 */
void pl_state_inquiry()
{
    int i = 0;
    int j = 0;
    uint32_t pl_state;                               //PL状态寄存器值
    uint8_t ethernet_mode;
    uint8_t ethernet_tx_state1;
    uint8_t ethernet_tx_state2;
    uint8_t ddc_output_state;
    int ethernet_state_cnt1[8] = {0};
    int ethernet_state_cnt2[8] = {0};
    int ddc_state_cnt[8] = {0};
    
    // 读取PL状态寄存器1024次
    for(i = 0; i < 1024; i++)
    {
        // 使用新的hw_read32函数读取AXI Lite接口寄存器
        pl_state = hw_read32(0x400F); // 0x400F是偏移量
        ethernet_mode = (pl_state >> 24) & 0x1;
        ethernet_tx_state1 = (pl_state >> 16) & 0xff;
        ethernet_tx_state2 = (pl_state >> 8) & 0xff;
        ddc_output_state = pl_state;
        
        // 统计各个通道状态
        for(j = 7; j >= 0; j--)
        {
            if((ethernet_tx_state1 & (0x80 >> j)) != 0x0)
                ethernet_state_cnt1[j] += 1;
            if((ethernet_tx_state2 & (0x80 >> j)) != 0x0)
                ethernet_state_cnt2[j] += 1;
            if((ddc_output_state & (0x80 >> j)) != 0x0)
                ddc_state_cnt[j] += 1;
        }
    }
    
    // 设置发送缓冲区
    SendBuffer[14] = ddc_mode;
    printf("---------------------------\n");
    
    // 打印以太网模式
    if(ethernet_mode == 0)
    {
        printf("Ethernet mode : Broadcast.\n");
        SendBuffer[14] = SendBuffer[14] & 0x07;
    }
    else
    {
        printf("Ethernet mode : Multicast.\n");
        SendBuffer[14] = SendBuffer[14] | 0x08;
    }
    
    // 打印DDC模式
    if(ddc_mode == 0x01)
    {
        printf("DDC mode : Band width 210MHz.\n");
    }
    if(ddc_mode == 0x02)
    {
        printf("DDC mode : Band width 45MHz.\n");
    }
    if(ddc_mode == 0x03)
    {
        printf("DDC mode : Band width 24MHz.\n");
    }
    if(ddc_mode == 0x04)
    {
        printf("DDC mode : Band width 12MHz.\n");
    }
    if(ddc_mode == 0x05)
    {
        printf("DDC mode : Band width 6MHz.\n");
    }
    if(ddc_mode == 0x06)
    {
        printf("DDC mode : Band width 2MHz.\n");
    }
    
    // 打印以太网TX valid状态
    printf("-----Ethernet TX valid-----\n");
    for(j = 0; j < 8; j++)
    {
        if(ethernet_state_cnt1[7 - j] != 0)
        {
            printf("Channel %d : ON\n", j + 1);
            SendBuffer[15] = SendBuffer[15] | (0x01 << j);
        }
        else
        {
            printf("Channel %d : OFF\n", j + 1);
            SendBuffer[15] = SendBuffer[15] & ~(0x01 << j);
        }
    }
    
    // 打印以太网TX ready状态
    printf("-----Ethernet TX ready-----\n");
    for(j = 0; j < 8; j++)
    {
        if(ethernet_state_cnt2[7 - j] != 0)
        {
            printf("Channel %d : ON\n", j + 1);
            SendBuffer[16] = SendBuffer[16] | (0x01 << j);
        }
        else
        {
            printf("Channel %d : OFF\n", j + 1);
            SendBuffer[16] = SendBuffer[16] & ~(0x01 << j);
        }
    }
    
    // 打印DDC输出状态
    printf("---------------------------\n");
    printf("----------DDC OUT----------\n");
    for(j = 0; j < 8; j++)
    {
        if(ddc_state_cnt[7 - j] != 0 && ddc_state_cnt[7 - j] != 1024)
        {
            printf("Channel %d : ON\n", j + 1);
            SendBuffer[17] = SendBuffer[17] | (0x01 << j);
        }
        else
        {
            printf("Channel %d : OFF\n", j + 1);
            SendBuffer[17] = SendBuffer[17] & ~(0x01 << j);
        }
    }
    printf("---------------------------\n");
}

/**
 * @brief 查询系统状态信息
 */
void state_inquiry()
{
    uint32_t TempRawData;                              //温度原始数据
    uint32_t VccAuxRawData;                            //PS辅助电压原始数据
    uint32_t VccIntRawData;                            //PS内部电压原始数据
    float TempData;                                    //温度值
    float VccAuxData;                                  //PS辅助电压值
    float VccIntData;                                  //PS内部电压值
    
    
    // 读取温度传感器数据
    TempRawData = XSysMonPsu_GetAdcData(XSM_CH_TEMP, XSYSMON_PS);
    TempData = XSysMonPsu_RawToTemperature_OnChip(TempRawData);
    printf("Temperature : %0d.%03d Centigrades.\r\n",(int)(TempData), SysMonPsuFractionToInt(TempData));
    
    // 设置发送缓冲区
    SendBuffer[2] = (TempRawData >> 24) & 0xff;
    SendBuffer[3] = (TempRawData >> 16) & 0xff;
    SendBuffer[4] = (TempRawData >> 8) & 0xff;
    SendBuffer[5] = TempRawData;
    
    // 读取VCCINT电压
    VccIntRawData = XSysMonPsu_GetAdcData(XSM_CH_SUPPLY1, XSYSMON_PS);
    VccIntData = XSysMonPsu_RawToVoltage(VccIntRawData);
    printf("VCCINT      : %0d.%03d Volts.\r\n",(int)(VccIntData), SysMonPsuFractionToInt(VccIntData));
    
    // 设置发送缓冲区
    SendBuffer[6] = (VccIntRawData >> 24) & 0xff;
    SendBuffer[7] = (VccIntRawData >> 16) & 0xff;
    SendBuffer[8] = (VccIntRawData >> 8) & 0xff;
    SendBuffer[9] = VccIntRawData;
    
    // 读取VCCAUX电压
    VccAuxRawData = XSysMonPsu_GetAdcData(XSM_CH_SUPPLY3, XSYSMON_PS);
    VccAuxData = XSysMonPsu_RawToVoltage(VccAuxRawData);
    printf("VCCAUX      : %0d.%03d Volts. \r\n",(int)(VccAuxData), SysMonPsuFractionToInt(VccAuxData));
    printf("---------------------------\n");
    
    // 设置发送缓冲区
    SendBuffer[10]  = (VccAuxRawData >> 24) & 0xff;
    SendBuffer[11]  = (VccAuxRawData >> 16) & 0xff;
    SendBuffer[12] = (VccAuxRawData >> 8) & 0xff;
    SendBuffer[13] = VccAuxRawData;
    
    // 设置发送缓冲区头
    SendBuffer[0] = 0xAA;
    SendBuffer[1] = 0xAA;
    
    // 使用uart_write发送数据
    uart_write(1, SendBuffer, 18);
}
