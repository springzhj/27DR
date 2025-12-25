/*
 * gpio_control.h - GPIO控制模块头文件
 * 实现Linux环境下的GPIO控制功能，用于替代Zynq平台的XGpioPs API
 */

#ifndef GPIO_CONTROL_H
#define GPIO_CONTROL_H

#include <stdint.h>

/* GPIO引脚定义 */
#define LED_GPIO_PIN 357  // 用户确认的LED控制引脚

/* 函数返回值定义 */
#define GPIO_SUCCESS 0
#define GPIO_FAILURE -1

/**
 * @brief 初始化GPIO引脚为输出模式
 * @param pin GPIO引脚号
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int gpio_init_output(int pin);

/**
 * @brief 设置GPIO引脚电平
 * @param pin GPIO引脚号
 * @param value 电平值（0或1）
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int gpio_set_value(int pin, int value);

/**
 * @brief 释放GPIO引脚资源
 * @param pin GPIO引脚号
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int gpio_release(int pin);

/**
 * @brief 控制LED灯（简化接口）
 * @param on_off LED状态（0=关闭，1=打开）
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int led_control(int on_off);

/**
 * @brief 初始化LED控制（简化接口）
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int led_init(void);

/**
 * @brief 释放LED控制资源（简化接口）
 * @return 成功返回GPIO_SUCCESS，失败返回GPIO_FAILURE
 */
int led_release(void);

#endif /* GPIO_CONTROL_H */