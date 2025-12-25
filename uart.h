/*
 * uart.h - UART接口定义
 * 提供Linux环境下的UART通信功能
 */

#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdbool.h>

// 默认UART配置
#define DEFAULT_UART_DEVICE_0  "/dev/ttyPS0"  // 默认UART0设备路径 (与test_serial.c保持一致)
#define DEFAULT_UART_DEVICE_1  "/dev/ttyPS1"  // 默认UART1设备路径 (假设使用PS系列串口)
#define DEFAULT_BAUDRATE       115200        // 默认波特率

// 全局变量声明
extern int uart_fd_0;  // UART0文件描述符
extern int uart_fd_1;  // UART1文件描述符

// 缓冲区大小定义
#define UART_BUFFER_SIZE 64

// 全局缓冲区
extern uint8_t SendBuffer[UART_BUFFER_SIZE];
extern uint8_t RecvBuffer[UART_BUFFER_SIZE];

/**
 * @brief 初始化UART接口
 * @param uart_num UART编号（0或1）
 * @param device UART设备路径（NULL表示使用默认路径）
 * @param baudrate 波特率（0表示使用默认波特率）
 * @return 成功返回0，失败返回-1
 */
int uart_init(uint8_t uart_num, const char *device, uint32_t baudrate);

/**
 * @brief 关闭UART接口
 * @param uart_num UART编号（0或1）
 */
void uart_close(uint8_t uart_num);

/**
 * @brief 从UART读取数据
 * @param uart_num UART编号（0或1）
 * @param buffer 接收缓冲区
 * @param len 要读取的字节数
 * @param timeout_ms 超时时间（毫秒，0表示阻塞，-1表示非阻塞）
 * @return 成功返回读取的字节数，失败返回-1
 */
int uart_read(uint8_t uart_num, uint8_t *buffer, int len, int timeout_ms);

/**
 * @brief 向UART发送数据
 * @param uart_num UART编号（0或1）
 * @param buffer 发送缓冲区
 * @param len 要发送的字节数
 * @return 成功返回发送的字节数，失败返回-1
 */
int uart_write(uint8_t uart_num, const uint8_t *buffer, int len);

/**
 * @brief 清空UART输入输出缓冲区
 * @param uart_num UART编号（0或1）
 * @return 成功返回0，失败返回-1
 */
int uart_flush(uint8_t uart_num);

/**
 * @brief 初始化UART系统（两个UART接口）
 * @return 成功返回0，失败返回-1
 */
int initial_uart_sys(void);

/**
 * @brief 处理UART0接收到的数据
 */
void uart_0_process(void);

/**
 * @brief 处理UART1接收到的数据
 */
void uart_1_process(void);

/**
 * @brief 自定义printf函数，将输出重定向到指定串口
 * @param uart_num UART编号（0或1）
 * @param format 格式化字符串
 * @param ... 可变参数
 * @return 成功返回打印的字符数，失败返回-1
 */
int uart_printf(uint8_t uart_num, const char *format, ...);

/**
 * @brief 重定向所有printf输出到指定串口
 * @param enable 是否启用重定向
 * @param uart_num UART编号（0或1）
 */
void redirect_printf_to_uart(bool enable, uint8_t uart_num);

/**
 * @brief 获取当前printf重定向状态
 * @return 当前是否启用了重定向
 */
bool is_printf_redirected(void);

/**
 * @brief 获取当前重定向的UART编号
 * @return 当前重定向的UART编号（0或1）
 */
uint8_t get_redirect_uart_num(void);

/**
 * @brief 智能打印函数，根据重定向状态选择输出目标
 * @param format 格式化字符串
 * @param ... 可变参数
 * @return 成功返回打印的字符数，失败返回-1
 */
int smart_printf(const char *format, ...);

#endif // UART_H
