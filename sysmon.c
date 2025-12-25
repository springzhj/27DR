/*
 * sysmon.c - 系统监控实现
 * 提供Linux环境下的温度和电压监控功能
 */

#include "sysmon.h"
#include "hw_access.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "uart.h"

// 添加必要的头文件用于文件操作
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>

// 系统监控器实例状态
static uint8_t sysmon_initialized = 0;

/**
 * @brief 将浮点数的小数部分转换为整数（例如：3.14159 → 14159）
 * @param FloatNumber 浮点数
 * @return 小数部分的整数表示（保留三位小数）
 */
uint16_t SysMonPsuFractionToInt(float FloatNumber) {
    float fractional_part = FloatNumber - (int)FloatNumber;
    return (uint16_t)(fractional_part * 1000);
}

/**
 * @brief 从文件读取整数值
 * @param file_path 文件路径
 * @param value 读取的值
 * @return 0表示成功，-1表示失败
 */
int read_int_from_file(const char *file_path, int *value) {
    int fd = open(file_path, O_RDONLY);
    if (fd == -1) {
        return -1;
    }
    
    char buffer[64];
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);
    
    if (bytes_read <= 0) {
        return -1;
    }
    
    buffer[bytes_read] = '\0';
    *value = atoi(buffer);
    
    return 0;
}

/**
 * @brief 从文件读取浮点数值
 * @param file_path 文件路径
 * @param value 读取的值
 * @return 0表示成功，-1表示失败
 */
int read_float_from_file(const char *file_path, float *value) {
    int fd = open(file_path, O_RDONLY);
    if (fd == -1) {
        return -1;
    }
    
    char buffer[64];
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);
    
    if (bytes_read <= 0) {
        return -1;
    }
    
    buffer[bytes_read] = '\0';
    *value = atof(buffer);
    
    return 0;
}

/**
 * @brief 读取文件内容并转换为整数
 * @param file_path 文件路径
 * @return 整数值，失败返回-1
 */
int read_file_as_int(const char* file_path) {
    int value = -1;
    if (read_int_from_file(file_path, &value) == 0) {
        return value;
    }
    return -1;
}

/**
 * @brief 从IIO设备读取温度值
 * @param channel 温度通道号
 * @return 温度值（摄氏度），失败返回-273.15
 */
float get_temperature_from_iio(int channel) {
    char filename[256];
    
    // 尝试读取温度原始值
    snprintf(filename, sizeof(filename), "%s/in_temp%d_raw", IIO_DEVICE_PATH, channel);
    int raw_value = read_file_as_int(filename);
    
    // 如果原始值不存在，尝试读取输入值
    if (raw_value == -1) {
        snprintf(filename, sizeof(filename), "%s/in_temp%d_input", IIO_DEVICE_PATH, channel);
        int temp_input = read_file_as_int(filename);
        if (temp_input == -1) {
            return -273.15; // 无效温度值
        }
        
        // 对于输入值，可能需要根据其量级决定转换方式
        if (temp_input >= 0 && temp_input <= 65535) {
            // 输入值在16位范围内，使用Xilinx公式
            return XSysMonPsu_RawToTemperature_OnChip(temp_input);
        } else {
            // 否则假设是毫摄氏度，直接除以1000
            return (float)temp_input / 1000.0f;
        }
    } else {
        // 使用Xilinx公式计算温度
        return XSysMonPsu_RawToTemperature_OnChip(raw_value);
    }
}

/**
 * @brief 从IIO设备读取电压值
 * @param channel 电压通道号
 * @return 电压值（伏特），失败返回-1.0
 */
float get_voltage_from_iio(int channel) {
    char filename[256];
    
    // 读取原始电压值
    snprintf(filename, sizeof(filename), "%s/in_voltage%d_raw", IIO_DEVICE_PATH, channel);
    int raw_voltage = read_file_as_int(filename);
    if (raw_voltage == -1) {
        return -1.0f;
    }

    return XSysMonPsu_RawToVoltage(raw_voltage);
}

/**
 * @brief 从系统监控器获取ADC原始数据（兼容接口）
 * @param Channel 通道号
 * @param Block 模块标识（保留）
 * @return ADC原始数据（16位值）
 */
uint16_t XSysMonPsu_GetAdcData(uint8_t Channel, uint32_t Block)
{
    (void)Block;  // 消除未使用参数警告

    // 检查初始化状态
    if (!sysmon_initialized) {
        smart_printf("Error: SysMon not initialized!\n");
        return 0;
    }

    char filename[256];
    int channel = -1;
    const char* type = NULL;
    
    // 根据通道类型选择对应的IIO通道
    switch (Channel) {
        case XSM_CH_TEMP:
            channel = XSM_TEMP_CHANNEL;
            type = "temp";
            break;
        case XSM_CH_SUPPLY1:
            channel = XSM_VCCINT_CHANNEL;
            type = "voltage";
            break;
        case XSM_CH_SUPPLY2:
            channel = XSM_VCCBRAM_CHANNEL;
            type = "voltage";
            break;
        case XSM_CH_SUPPLY3:
            channel = XSM_VCCAUX_CHANNEL;
            type = "voltage";
            break;
        default:
            smart_printf("Error: Invalid channel %d!\n", Channel);
            return 0;
    }
    
    // 构建文件路径并读取原始值
    snprintf(filename, sizeof(filename), "%s/in_%s%d_raw", IIO_DEVICE_PATH, type, channel);
    int raw_value = read_file_as_int(filename);
    
    if (raw_value == -1) {
        // 尝试读取input文件
        snprintf(filename, sizeof(filename), "%s/in_%s%d_input", IIO_DEVICE_PATH, type, channel);
        raw_value = read_file_as_int(filename);
    }
    
    // 返回16位原始值
    return (uint16_t)(raw_value & 0xFFFF);
}

/**
 * @brief 初始化系统监控器
 * @return 0表示成功，-1表示失败
 */
int ps_sysmon_init(void) {
    // Linux环境：检查IIO设备是否存在
    int fd = open(IIO_DEVICE_PATH, O_RDONLY | O_DIRECTORY);
    if (fd == -1) {
        smart_printf("Error: Cannot access IIO device path %s\n", IIO_DEVICE_PATH);
        return -1;
    }
    close(fd);
    
    // 设置初始化标志
    sysmon_initialized = 1;
    smart_printf("SysMon initialized successfully using IIO interface\n");
    return 0;
}

/**
 * @brief 读取系统温度
 * @param temperature 温度值（摄氏度）
 * @return 成功返回0，失败返回-1
 */
int ps_sysmon_read_temperature(float *temperature) {
    if (temperature == NULL) {
        return -1;
    }

    // 从IIO设备读取温度
    *temperature = get_temperature_from_iio(XSM_TEMP_CHANNEL);
    
    if (*temperature == -273.15f) {
        return -1;
    }
    
    return 0;
}

/**
 * @brief 读取系统电压
 * @param voltage_id 电压ID
 * @param voltage 电压值（伏特）
 * @return 成功返回0，失败返回-1
 */
int ps_sysmon_read_voltage(uint8_t voltage_id, float *voltage) {
    if (voltage == NULL) {
        return -1;
    }

    int iio_channel;
    
    // 根据电压ID选择对应的IIO通道
    switch (voltage_id) {
        case SYSMON_VOLTAGE_VCCINT:
            iio_channel = XSM_VCCINT_CHANNEL;
            break;
        case SYSMON_VOLTAGE_VCCBRAM:
            iio_channel = XSM_VCCBRAM_CHANNEL;
            break;
        case SYSMON_VOLTAGE_VCCPINT:
            iio_channel = XSM_VCCPINT_CHANNEL;
            break;
        case SYSMON_VOLTAGE_VCCPAUX:
            iio_channel = XSM_VCCPAUX_CHANNEL;
            break;
        case SYSMON_VOLTAGE_VCCPSDDR:
            iio_channel = XSM_VCCPSDDR_CHANNEL;
            break;
        default:
            smart_printf("Error: Invalid voltage ID\n");
            return -1;
    }
    
    // 从IIO设备读取电压
    *voltage = get_voltage_from_iio(iio_channel);
    
    if (*voltage == -1.0f) {
        return -1;
    }
    
    return 0;
}

/**
 * @brief 读取所有监控值并打印
 * @return 成功返回0，失败返回-1
 */
int ps_sysmon_read_all(void) {
    float temperature;
    float voltage;
    
    // 读取温度
    if (ps_sysmon_read_temperature(&temperature) == 0) {
        smart_printf("Temperature: %.2f °C\n", temperature);
    } else {
        smart_printf("Failed to read temperature\n");
    }
    
    // 读取各种电压
    if (ps_sysmon_read_voltage(SYSMON_VOLTAGE_VCCINT, &voltage) == 0) {
        smart_printf("VCCINT: %.3f V\n", voltage);
    }
    
    if (ps_sysmon_read_voltage(SYSMON_VOLTAGE_VCCBRAM, &voltage) == 0) {
        smart_printf("VCCBRAM: %.3f V\n", voltage);
    }
    
    if (ps_sysmon_read_voltage(SYSMON_VOLTAGE_VCCPINT, &voltage) == 0) {
        smart_printf("VCCPINT: %.3f V\n", voltage);
    }
    
    if (ps_sysmon_read_voltage(SYSMON_VOLTAGE_VCCPAUX, &voltage) == 0) {
        smart_printf("VCCPAUX: %.3f V\n", voltage);
    }
    
    if (ps_sysmon_read_voltage(SYSMON_VOLTAGE_VCCPSDDR, &voltage) == 0) {
        smart_printf("VCCPSDDR: %.3f V\n", voltage);
    }
    
    return 0;
}

/**
 * @brief 获取温度传感器原始数据
 * @return ADC原始数据（16位值）
 */
uint16_t get_sysmon_temperature(void)
{
    return XSysMonPsu_GetAdcData(XSM_CH_TEMP, XSYSMON_PS);
}

/**
 * @brief 获取VCCINT电压原始数据
 * @return ADC原始数据（16位值）
 */
uint16_t get_sysmon_vccint(void)
{
    return XSysMonPsu_GetAdcData(XSM_CH_SUPPLY1, XSYSMON_PS);
}

/**
 * @brief 获取VCCAUX电压原始数据
 * @return ADC原始数据（16位值）
 */
uint16_t get_sysmon_vccaux(void)
{
    return XSysMonPsu_GetAdcData(XSM_CH_SUPPLY3, XSYSMON_PS);
}
