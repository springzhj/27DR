/*
 * i2c.h - I2C设备访问头文件
 * 提供Linux环境下通过/dev/i2c-0访问I2C设备的功能
 */

#ifndef I2C_H
#define I2C_H

#include <stdint.h>

// I2C设备路径
#define I2C_DEVICE "/dev/i2c-0"

// PCA9535 I/O扩展器地址
#define I2C_ADDR_PCA9535_1 0x21  // 与原27DR\RFSOC代码一致

// PCA9535寄存器定义
#define PCA9535_REG_INPUT_PORT0    0x00
#define PCA9535_REG_INPUT_PORT1    0x01
#define PCA9535_REG_OUTPUT_PORT0   0x02
#define PCA9535_REG_OUTPUT_PORT1   0x03
#define PCA9535_REG_POLARITY_INV0  0x04
#define PCA9535_REG_POLARITY_INV1  0x05
#define PCA9535_REG_CONFIG_PORT0   0x06
#define PCA9535_REG_CONFIG_PORT1   0x07

// 错误码定义
#define I2C_SUCCESS 0
#define I2C_ERROR_OPEN -1
#define I2C_ERROR_SET_ADDR -2
#define I2C_ERROR_WRITE -3
#define I2C_ERROR_READ -4

/**
 * @brief 打开I2C设备
 * @return 成功返回文件描述符，失败返回负数错误码
 */
int i2c_open(void);

/**
 * @brief 关闭I2C设备
 * @param fd I2C设备文件描述符
 */
void i2c_close(int fd);

/**
 * @brief 向I2C设备写入一个寄存器值
 * @param fd I2C设备文件描述符
 * @param dev_addr 设备地址
 * @param reg 寄存器地址
 * @param value 要写入的值
 * @return 成功返回0，失败返回负数错误码
 */
int i2c_write_reg(int fd, uint8_t dev_addr, uint8_t reg, uint8_t value);

/**
 * @brief 从I2C设备读取一个寄存器值
 * @param fd I2C设备文件描述符
 * @param dev_addr 设备地址
 * @param reg 寄存器地址
 * @param value 读取值的指针
 * @return 成功返回0，失败返回负数错误码
 */
int i2c_read_reg(int fd, uint8_t dev_addr, uint8_t reg, uint8_t *value);

/**
 * @brief 配置PCA9535 I/O扩展器（与原代码等效的功能）
 * @return 成功返回0，失败返回负数错误码
 */
int i2c_configure_pca9535(void);

#endif /* I2C_H */