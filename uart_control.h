/*
 * uart_control.h - UART控制接口
 * 提供UART命令处理、多板通信等功能
 */

#ifndef UART_CONTROL_H
#define UART_CONTROL_H

#include <stdint.h>

// 板卡选择命令标志
#define BOARD_SELECT_CMD_FLAG      0x40

// 板卡编号定义
#define BOARD_0                    0x00
#define BOARD_1                    0x01
#define BOARD_2                    0x02
#define BOARD_3                    0x03
#define BOARD_4                    0x04

// 命令标志
#define CMD_FLAG                   0xA5

// 带宽配置命令
#define BW210_WORK                 0x21  // 210M带宽
#define BW105_WORK                 0x22  // 105M带宽
#define BW70_WORK                  0x23  // 70M带宽
#define BW35_WORK                  0x24  // 35M带宽
#define BW20_WORK                  0x25  // 20M带宽
#define BW10_WORK                  0x26  // 10M带宽
#define BW5_WORK                   0x27  // 5M带宽
#define BW2_WORK                   0x28  // 2M带宽

// 以太网配置相关宏定义
#define ETHERNET_LOCAL_IP_0        192
#define ETHERNET_LOCAL_IP_1        168
#define ETHERNET_LOCAL_IP_2        0
#define ETHERNET_LOCAL_IP_3        20

#define ETHERNET_GATEWAY_IP_0      192
#define ETHERNET_GATEWAY_IP_1      168
#define ETHERNET_GATEWAY_IP_2      0
#define ETHERNET_GATEWAY_IP_3      1

#define ETHERNET_SUBNET_MASK_0     255
#define ETHERNET_SUBNET_MASK_1     255
#define ETHERNET_SUBNET_MASK_2     255
#define ETHERNET_SUBNET_MASK_3     0

#define ETHERNET_DEST_IP_0         192
#define ETHERNET_DEST_IP_1         168
#define ETHERNET_DEST_IP_2         0
#define ETHERNET_DEST_IP_3         100

#define ETHERNET_DEST_PORT         9000

#define ETHERNET_DEST_MAC_0        0x00
#define ETHERNET_DEST_MAC_1        0x12
#define ETHERNET_DEST_MAC_2        0x34
#define ETHERNET_DEST_MAC_3        0x56
#define ETHERNET_DEST_MAC_4        0x78
#define ETHERNET_DEST_MAC_5        0x9A

#define ETHERNET_LOCAL_MAC_0       0x00
#define ETHERNET_LOCAL_MAC_1       0x12
#define ETHERNET_LOCAL_MAC_2       0x34
#define ETHERNET_LOCAL_MAC_3       0x56
#define ETHERNET_LOCAL_MAC_4       0x78
#define ETHERNET_LOCAL_MAC_5       0x9B

/**
 * @brief 向指定板卡发送命令
 * @param board_number 板卡编号
 * @param cmd 命令码
 * @param buffer 发送数据缓冲区
 * @param len 数据长度
 * @return 成功返回0，失败返回-1
 */
int board_cmd(uint8_t board_number, uint8_t cmd, uint8_t *buffer, uint32_t len);

/**
 * @brief 确认板卡响应
 * @param board_number 板卡编号
 * @param cmd 命令码
 * @param buffer 接收数据缓冲区
 * @param len 数据长度
 * @return 成功返回0，失败返回-1
 */
int acknowledge(uint8_t board_number, uint8_t cmd, uint8_t *buffer, uint32_t len);

/**
 * @brief 解析响应消息并打印状态
 * @param buffer 响应消息缓冲区
 * @param len 消息长度
 */
void ack_msg(uint8_t *buffer, uint32_t len);

/**
 * @brief 处理UART0接收的带宽配置命令
 * @param cmd 命令码
 */
void uart_0_process_bw_cmd(uint8_t cmd);

/**
 * @brief 处理UART1接收的带宽配置命令
 * @param cmd 命令码
 */
void uart_1_process_bw_cmd(uint8_t cmd);

/**
 * @brief 配置带宽参数
 * @param cmd 带宽命令码
 * @return 成功返回0，失败返回-1
 */
int configure_bandwidth(uint8_t cmd);

/**
 * @brief 初始化UART系统
 * @return 成功返回0，失败返回-1
 */
int initial_uart_sys(void);

/**
 * @brief 处理UART0接收的数据
 */
void uart_0_process(void);

/**
 * @brief 处理UART1接收的数据
 */
void uart_1_process(void);

#endif /* UART_CONTROL_H */
