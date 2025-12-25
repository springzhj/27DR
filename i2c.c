/*
 * i2c.c - I2C设备访问实现
 * 提供Linux环境下通过/dev/i2c-0访问I2C设备的功能
 */

#include "i2c.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

/**
 * @brief 打开I2C设备
 * @return 成功返回文件描述符，失败返回负数错误码
 */
int i2c_open(void) {
    int fd;
    
    // 打开I2C设备
    fd = open(I2C_DEVICE, O_RDWR);
    if (fd < 0) {
        perror("Failed to open I2C device");
        printf("Error: You may need root privileges\n");
        return I2C_ERROR_OPEN;
    }
    
    return fd;
}

/**
 * @brief 关闭I2C设备
 * @param fd I2C设备文件描述符
 */
void i2c_close(int fd) {
    if (fd >= 0) {
        close(fd);
    }
}

/**
 * @brief 向I2C设备写入一个寄存器值
 * @param fd I2C设备文件描述符
 * @param dev_addr 设备地址
 * @param reg 寄存器地址
 * @param value 要写入的值
 * @return 成功返回0，失败返回负数错误码
 */
int i2c_write_reg(int fd, uint8_t dev_addr, uint8_t reg, uint8_t value) {
    uint8_t buffer[2] = {reg, value};
    
    // 设置I2C从设备地址
    if (ioctl(fd, I2C_SLAVE, dev_addr) < 0) {
        perror("Failed to set I2C device address");
        return I2C_ERROR_SET_ADDR;
    }
    
    // 写入数据
    if (write(fd, buffer, 2) != 2) {
        perror("Failed to write to I2C device");
        return I2C_ERROR_WRITE;
    }
    
    // 等待总线空闲
    usleep(1000);  // 简单的延迟，确保总线操作完成
    
    return I2C_SUCCESS;
}

/**
 * @brief 从I2C设备读取一个寄存器值
 * @param fd I2C设备文件描述符
 * @param dev_addr 设备地址
 * @param reg 寄存器地址
 * @param value 读取值的指针
 * @return 成功返回0，失败返回负数错误码
 */
int i2c_read_reg(int fd, uint8_t dev_addr, uint8_t reg, uint8_t *value) {
    // 设置I2C从设备地址
    if (ioctl(fd, I2C_SLAVE, dev_addr) < 0) {
        perror("Failed to set I2C device address");
        return I2C_ERROR_SET_ADDR;
    }
    
    // 先写入要读取的寄存器地址
    if (write(fd, &reg, 1) != 1) {
        perror("Failed to write register address");
        return I2C_ERROR_WRITE;
    }
    
    // 然后读取寄存器值
    if (read(fd, value, 1) != 1) {
        perror("Failed to read from I2C device");
        return I2C_ERROR_READ;
    }
    
    return I2C_SUCCESS;
}

/**
 * @brief 配置PCA9535 I/O扩展器（与原代码等效的功能）
 * @return 成功返回0，失败返回负数错误码
 */
int i2c_configure_pca9535(void) {
    int fd;
    int ret;
    
    printf("Configuring PCA9535 via I2C...\n");
    
    // 打开I2C设备
    fd = i2c_open();
    if (fd < 0) {
        printf("Error: Failed to open I2C device\n");
        return fd;
    }
    
    // 配置PCA9535_1寄存器
    
    // 配置寄存器0x06 = 0xFC
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_CONFIG_PORT0, 0xFC);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x06\n");
        i2c_close(fd);
        return ret;
    }
    
    // 配置寄存器0x07 = 0x00
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_CONFIG_PORT1, 0x00);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x07\n");
        i2c_close(fd);
        return ret;
    }
    
    // 配置寄存器0x02 = 0xFF
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_OUTPUT_PORT0, 0xFF);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x02\n");
        i2c_close(fd);
        return ret;
    }
    
    // 配置寄存器0x03 = 0x00
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_OUTPUT_PORT1, 0x00);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x03\n");
        i2c_close(fd);
        return ret;
    }

    // 关闭I2C设备
    i2c_close(fd);
    
    // 与原27DR\RFSOC代码保持一致，添加三个1秒延时
    sleep(1);
    sleep(1);
    sleep(1);
    
    printf("PCA9535 configuration completed successfully\n");
    return I2C_SUCCESS;
}