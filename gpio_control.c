/*
 * gpio_control.c - GPIO控制模块源文件
 * 实现Linux环境下的GPIO控制功能，用于替代Zynq平台的XGpioPs API
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "gpio_control.h"

/**
 * @brief 初始化GPIO引脚为输出模式
 * @param pin GPIO引脚号
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int gpio_init_output(int pin) {
    char buf[128];
    int fd;
    
    // 导出GPIO引脚
    snprintf(buf, sizeof(buf), "/sys/class/gpio/export");
    fd = open(buf, O_WRONLY);
    if (fd < 0) {
        // 如果已经导出，忽略错误
        if (errno == EBUSY) {
            return GPIO_SUCCESS;
        }
        perror("Failed to export GPIO");
        return GPIO_FAILURE;
    }
    
    snprintf(buf, sizeof(buf), "%d", pin);
    if (write(fd, buf, strlen(buf)) < 0) {
        perror("Failed to write to export");
        close(fd);
        return GPIO_FAILURE;
    }
    close(fd);
    
    // 设置为输出模式
    snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/direction", pin);
    fd = open(buf, O_WRONLY);
    if (fd < 0) {
        perror("Failed to open direction file");
        return GPIO_FAILURE;
    }
    
    if (write(fd, "out", 3) < 0) {
        perror("Failed to set direction");
        close(fd);
        return GPIO_FAILURE;
    }
    close(fd);
    
    return GPIO_SUCCESS;
}

/**
 * @brief 设置GPIO引脚电平
 * @param pin GPIO引脚号
 * @param value 电平值（0或1）
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int gpio_set_value(int pin, int value) {
    char buf[128];
    int fd;
    
    snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/value", pin);
    fd = open(buf, O_WRONLY);
    if (fd < 0) {
        perror("Failed to open value file");
        return GPIO_FAILURE;
    }
    
    if (write(fd, value ? "1" : "0", 1) < 0) {
        perror("Failed to set value");
        close(fd);
        return GPIO_FAILURE;
    }
    close(fd);
    
    return GPIO_SUCCESS;
}

/**
 * @brief 释放GPIO引脚资源
 * @param pin GPIO引脚号
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int gpio_release(int pin) {
    char buf[128];
    int fd;
    
    snprintf(buf, sizeof(buf), "/sys/class/gpio/unexport");
    fd = open(buf, O_WRONLY);
    if (fd < 0) {
        perror("Failed to open unexport file");
        return GPIO_FAILURE;
    }
    
    snprintf(buf, sizeof(buf), "%d", pin);
    if (write(fd, buf, strlen(buf)) < 0) {
        perror("Failed to write to unexport");
        close(fd);
        return GPIO_FAILURE;
    }
    close(fd);
    
    return GPIO_SUCCESS;
}

/**
 * @brief 控制LED灯（简化接口）
 * @param on_off LED状态（0=关闭，1=打开）
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int led_control(int on_off) {
    return gpio_set_value(LED_GPIO_PIN, on_off);
}

/**
 * @brief 初始化LED控制（简化接口）
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int led_init(void) {
    return gpio_init_output(LED_GPIO_PIN);
}

/**
 * @brief 释放LED控制资源（简化接口）
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int led_release(void) {
    return gpio_release(LED_GPIO_PIN);
}