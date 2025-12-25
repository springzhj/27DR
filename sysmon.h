/*
 * sysmon.h - 系统监控接口
 * 提供温度和电压监控功能
 */

#ifndef SYSMON_H
#define SYSMON_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 定义IIO设备路径
#define IIO_DEVICE_PATH "/sys/bus/iio/devices/iio:device0"

// 温度传感器通道映射
#define XSM_TEMP_CHANNEL 7    // PS温度传感器通道
#define XSM_PL_TEMP_CHANNEL 8 // PL温度传感器通道

// 电压通道映射
#define XSM_VCCINT_CHANNEL 0  // VCCINT电压通道
#define XSM_VCCAUX_CHANNEL 1  // VCCAUX电压通道
#define XSM_VCCBRAM_CHANNEL 2 // VCCBRAM电压通道
#define XSM_VCCPINT_CHANNEL 3 // VCCPINT电压通道
#define XSM_VCCPAUX_CHANNEL 4 // VCCPAUX电压通道
#define XSM_VCCPSDDR_CHANNEL 5 // VCCPSDDR电压通道

// 温度电压通道定义
#define XSM_CH_TEMP     0x00  // 温度通道
#define XSM_CH_SUPPLY1  0x01  // VCCINT通道
#define XSM_CH_SUPPLY2  0x02  // VCCBRAM通道
#define XSM_CH_SUPPLY3  0x03  // VCCAUX通道
#define XSYSMON_PS      0x00  // PS模块标识

// 转换宏定义
#define XSysMonPsu_RawToTemperature_OnChip(AdcData) (((float)(AdcData)/65536.0f)/0.00196342531f ) - 280.2309f
#define XSysMonPsu_RawToVoltage(AdcData) ((((float)(AdcData)) * (3.0f))/65536.0f)

// 电压ID定义（保持向后兼容）
#define SYSMON_VOLTAGE_VCCINT     0   // 内部逻辑电压
#define SYSMON_VOLTAGE_VCCBRAM    1   // BRAM电压
#define SYSMON_VOLTAGE_VCCPINT    2   // PS内部电压
#define SYSMON_VOLTAGE_VCCPAUX    3   // PS辅助电压
#define SYSMON_VOLTAGE_VCCPSDDR   4   // PS DDR电压

/**
 * @brief 初始化系统监控器
 * @return 成功返回0，失败返回-1
 */
int ps_sysmon_init(void);

/**
 * @brief 读取系统温度
 * @param temperature 温度值（摄氏度）
 * @return 成功返回0，失败返回-1
 */
int ps_sysmon_read_temperature(float *temperature);

/**
 * @brief 读取系统电压
 * @param voltage_id 电压ID
 * @param voltage 电压值（伏特）
 * @return 成功返回0，失败返回-1
 */
int ps_sysmon_read_voltage(uint8_t voltage_id, float *voltage);

/**
 * @brief 读取所有监控值并打印
 * @return 成功返回0，失败返回-1
 */
int ps_sysmon_read_all(void);

// 辅助函数声明
uint16_t SysMonPsuFractionToInt(float FloatNumber);


uint16_t XSysMonPsu_GetAdcData(uint8_t Channel, uint32_t Block);
uint16_t get_sysmon_temperature(void);
uint16_t get_sysmon_vccint(void);
uint16_t get_sysmon_vccaux(void);

#endif // SYSMON_H
