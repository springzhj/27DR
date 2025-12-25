/*
 * uart.c - UART实现
 * 提供Linux环境下的UART通信功能
 */

#include "uart.h"
#include "uart_control.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

// Linux环境下的真实实现
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/select.h>

// Linux环境下的类型和宏定义
typedef int uart_fd_t;
#define UART_INVALID_FD -1

// 全局变量定义
uart_fd_t uart_fd_0 = UART_INVALID_FD;  // UART0文件描述符
uart_fd_t uart_fd_1 = UART_INVALID_FD;  // UART1文件描述符

// 全局缓冲区
uint8_t SendBuffer[UART_BUFFER_SIZE];
uint8_t RecvBuffer[UART_BUFFER_SIZE];

// 用于printf重定向的全局变量
static bool printf_redirect_enabled = false;
static uint8_t redirect_uart_num = 0;
// static int original_stdout = -1;  // 暂时注释掉未使用的变量


/**
 * @brief 配置UART参数
 * 基于test_serial.c中的configure_serial函数实现
 * @param fd 串口文件描述符
 * @param baudrate 波特率
 * @param parity 校验位（0=无校验，1=奇校验，2=偶校验）
 * @param data_bits 数据位（5-8）
 * @param stop_bits 停止位（1或2）
 * @return 成功返回0，失败返回-1
 */
static int uart_config(int fd, uint32_t baudrate, uint8_t parity, uint8_t data_bits, uint8_t stop_bits) {
    (void)parity;      // 消除未使用参数警告
    (void)stop_bits;   // 消除未使用参数警告

    struct termios options;
    speed_t speed;
    
    // 获取当前串口设置
    if (tcgetattr(fd, &options) != 0) {
        perror("tcgetattr失败");
        return -1;
    }
    
    // 设置波特率
    switch (baudrate) {
        case 9600:   speed = B9600;   break;
        case 19200:  speed = B19200;  break;
        case 38400:  speed = B38400;  break;
        case 57600:  speed = B57600;  break;
        case 115200: speed = B115200; break;
        case 230400: speed = B230400; break;
        case 460800: speed = B460800; break;
        case 921600: speed = B921600; break;
        default:     speed = B115200; printf("Warning: Unsupported baudrate, using 115200\n");
    }
    
    cfsetispeed(&options, speed);
    cfsetospeed(&options, speed);
    
    // 8位数据位（与test_serial.c保持一致）
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= (data_bits == 8) ? CS8 : CS8; // 默认使用8位
    
    // 无奇偶校验（与test_serial.c保持一致）
    options.c_cflag &= ~PARENB;
    options.c_iflag &= ~INPCK;
    
    // 1位停止位（与test_serial.c保持一致）
    options.c_cflag &= ~CSTOPB;
    
    // 关闭硬件流控
    options.c_cflag &= ~CRTSCTS;
    
    // 启用接收
    options.c_cflag |= CREAD | CLOCAL;
    
    // 关闭软件流控
    options.c_iflag &= ~(IXON | IXOFF | IXANY);
    
    // 原始输入模式
    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    
    // 原始输出模式
    options.c_oflag &= ~OPOST;
    
    // 设置超时：1秒超时（参考test_serial.c的设置）
    options.c_cc[VMIN]  = 0;
    options.c_cc[VTIME] = 10;  // 1秒超时
    
    // 应用设置
    if (tcsetattr(fd, TCSANOW, &options) != 0) {
        perror("tcsetattr失败");
        return -1;
    }
    
    // 清空缓冲区
    tcflush(fd, TCIOFLUSH);
    
    return 0;
}

/**
 * @brief 初始化UART接口
 * @param uart_num UART编号（0或1）
 * @param device UART设备路径（NULL表示使用默认路径）
 * @param baudrate 波特率（0表示使用默认波特率）
 * @return 成功返回0，失败返回-1
 */
int uart_init(uint8_t uart_num, const char *device, uint32_t baudrate) {
    uart_fd_t *uart_fd;
    const char *uart_device;
    uint32_t uart_baudrate;
    
    // 检查UART编号
    if (uart_num == 0) {
        uart_fd = &uart_fd_0;
        uart_device = (device != NULL) ? device : DEFAULT_UART_DEVICE_0;
    } else if (uart_num == 1) {
        uart_fd = &uart_fd_1;
        uart_device = (device != NULL) ? device : DEFAULT_UART_DEVICE_1;
    } else {
        printf("Error: Invalid UART number (0 or 1 only)\n");
        return -1;
    }
    
    // 如果UART已经打开，先关闭
    if (*uart_fd != UART_INVALID_FD) {
        close(*uart_fd);
        *uart_fd = UART_INVALID_FD;
    }
    
    // 使用默认波特率如果未指定
    uart_baudrate = (baudrate != 0) ? baudrate : DEFAULT_BAUDRATE;
    
    // Linux环境下的真实实现
    // 打开串口设备 - 使用与test_serial.c相同的打开方式
    *uart_fd = open(uart_device, O_RDWR | O_NOCTTY | O_SYNC);
    if (*uart_fd == UART_INVALID_FD) {
        perror("无法打开串口");
        printf("无法打开串口 %s: %s\n", uart_device, strerror(errno));
        return -1;
    }
    
    printf("✓ 串口 %s 打开成功\n", uart_device);
    
    // 检查设备是否为终端设备
    if (!isatty(*uart_fd)) {
        printf("Error: %s is not a terminal device\n", uart_device);
        close(*uart_fd);
        *uart_fd = UART_INVALID_FD;
        return -1;
    }
    
    // 配置UART参数
    if (uart_config(*uart_fd, uart_baudrate, 0, 8, 1) == -1) {
        printf("串口配置失败\n");
        close(*uart_fd);
        *uart_fd = UART_INVALID_FD;
        return -1;
    }
    
    printf("✓ 串口配置成功，波特率: %d\n", uart_baudrate);
    
    return 0;
}

/**
 * @brief 关闭UART接口
 * @param uart_num UART编号（0或1）
 */
void uart_close(uint8_t uart_num) {
    uart_fd_t *uart_fd;
    
    if (uart_num == 0) {
        uart_fd = &uart_fd_0;
    } else if (uart_num == 1) {
        uart_fd = &uart_fd_1;
    } else {
        printf("Error: Invalid UART number\n");
        return;
    }
    
    if (*uart_fd != UART_INVALID_FD) {
        close(*uart_fd);
        *uart_fd = UART_INVALID_FD;
        printf("UART%d closed\n", uart_num);
    }
}

/**
 * @brief 从UART读取数据
 * @param uart_num UART编号（0或1）
 * @param buffer 接收缓冲区
 * @param len 要读取的字节数
 * @param timeout_ms 超时时间（毫秒，0表示阻塞，-1表示非阻塞）
 * @return 成功返回读取的字节数，失败返回-1
 */
int uart_read(uint8_t uart_num, uint8_t *buffer, int len, int timeout_ms) {
    (void)timeout_ms;  // 消除未使用参数警告

    uart_fd_t fd;
    
    if (uart_num == 0) {
        fd = uart_fd_0;
    } else if (uart_num == 1) {
        fd = uart_fd_1;
    } else {
        printf("Error: Invalid UART number\n");
        return -1;
    }
    
    if (fd == UART_INVALID_FD) {
        printf("Error: UART%d not initialized\n", uart_num);
        return -1;
    }
    
    if (buffer == NULL || len <= 0) {
        return -1;
    }
    
    // 基于test_serial.c的读取方式，简化实现
    int bytes_read = read(fd, buffer, len);
    
    if (bytes_read == -1) {
        perror("读取串口失败");
        return -1;
    }
    
    // 如果读取到数据，添加字符串结束符（如果是字符串操作）
    if (bytes_read > 0) {
        // 确保不会越界
        if (bytes_read < len) {
            buffer[bytes_read] = '\0';
        } else if (len > 0) {
            buffer[len - 1] = '\0';
        }
    }
    
    return bytes_read;
}

/**
 * @brief 向UART发送数据
 * @param uart_num UART编号（0或1）
 * @param buffer 发送缓冲区
 * @param len 要发送的字节数
 * @return 成功返回发送的字节数，失败返回-1
 */
int uart_write(uint8_t uart_num, const uint8_t *buffer, int len) {
    uart_fd_t fd;
    
    if (uart_num == 0) {
        fd = uart_fd_0;
    } else if (uart_num == 1) {
        fd = uart_fd_1;
    } else {
        printf("Error: Invalid UART number\n");
        return -1;
    }
    
    if (fd == UART_INVALID_FD) {
        printf("Error: UART%d not initialized\n", uart_num);
        return -1;
    }
    
    if (buffer == NULL || len <= 0) {
        return -1;
    }
    
    // 基于test_serial.c的写入方式
    int bytes_written = write(fd, buffer, len);
    if (bytes_written < 0) {
        perror("写入串口失败");
        return -1;
    }
    
    return bytes_written;
}

/**
 * @brief 清空UART输入输出缓冲区
 * @param uart_num UART编号（0或1）
 * @return 成功返回0，失败返回-1
 */
int uart_flush(uint8_t uart_num) {
    uart_fd_t fd;
    
    if (uart_num == 0) {
        fd = uart_fd_0;
    } else if (uart_num == 1) {
        fd = uart_fd_1;
    } else {
        printf("Error: Invalid UART number\n");
        return -1;
    }
    
    if (fd == UART_INVALID_FD) {
        return -1;
    }
    
    return tcflush(fd, TCIOFLUSH);
}

/**
 * @brief 初始化UART系统（两个UART接口）
 * @return 成功返回0，失败返回-1
 */
int initial_uart_sys(void) {
    int ret = 0;
    
    // 初始化UART0
    if (uart_init(0, NULL, 0) != 0) {
        printf("Failed to initialize UART0\n");
        ret = -1;
    }
    
    // 初始化UART1
    if (uart_init(1, NULL, 0) != 0) {
        printf("Failed to initialize UART1\n");
        ret = -1;
    }
    
    return ret;
}

/**
 * @brief 处理UART0接收到的数据
 * 此函数的实现移至uart_control.c中
 */
// void uart_0_process(void) {
//     // 实现移至uart_control.c
// }

/**
 * @brief 处理UART1接收到的数据
 */
void uart_1_process(void) {
    int bytes_read;
    
    // 读取UART1数据
    bytes_read = uart_read(1, RecvBuffer, UART_BUFFER_SIZE, 10);
    
    if (bytes_read > 0) {
        uart_printf(1, "UART1 received %d bytes\n", bytes_read);
        
        // 检查命令标志
        if (RecvBuffer[0] == CMD_FLAG) {
            uart_printf(1, "Received command: 0x%02X\n", RecvBuffer[1]);
            // 这里会被uart_control.c中的具体命令处理函数替换
        }
    }
}

/**
 * @brief 自定义printf函数，将输出重定向到指定串口
 * @param uart_num UART编号（0或1）
 * @param format 格式化字符串
 * @param ... 可变参数
 * @return 成功返回打印的字符数，失败返回-1
 */
int uart_printf(uint8_t uart_num, const char *format, ...) {
    char buffer[512]; // 足够大的缓冲区存储格式化后的字符串
    va_list args;
    int len;
    int fd;
    
    // 验证参数
    if (format == NULL) {
        return -1;
    }
    
    // 获取对应的UART文件描述符
    if (uart_num == 0) {
        fd = uart_fd_0;
    } else if (uart_num == 1) {
        fd = uart_fd_1;
    } else {
        return -1;
    }
    
    // 检查UART是否已初始化
    if (fd < 0) {
        return -1;
    }
    
    // 格式化字符串
    va_start(args, format);
    len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    // 检查格式化是否成功
    if (len < 0) {
        return -1;
    }
    
    // 确保不超过缓冲区大小
    if (len >= (int)sizeof(buffer)) {  // 转换为int以避免有符号比较警告

        len = sizeof(buffer) - 1;
    }
    
    // 发送数据到串口
    return write(fd, buffer, len);
}

/**
 * @brief printf重定向函数（用于freopen）
 * @param cookie 用户数据
 * @param buf 缓冲区
 * @param size 大小
 * @return 写入的字节数
 */
#if 0  // 暂时注释掉未使用的函数
static ssize_t uart_redirect_write(void *cookie, const char *buf, size_t size) {
    uint8_t uart_num = *((uint8_t *)cookie);
    return uart_write(uart_num, (const uint8_t *)buf, size);
}
#endif  // 结束注释

/**
 * @brief 重定向所有printf输出到指定串口
 * @param enable 是否启用重定向
 * @param uart_num UART编号（0或1）
 * 
 * 注意：这个简化版实现不会真正重定向所有printf调用，
 * 但提供了一个全局开关，应用程序可以根据此开关决定使用printf还是uart_printf
 */
void redirect_printf_to_uart(bool enable, uint8_t uart_num) {
    // 保存当前设置
    printf_redirect_enabled = enable;
    redirect_uart_num = uart_num;
    
    if (enable) {
        // 直接使用uart_printf输出提示信息
        uart_printf(uart_num, "已启用printf重定向到UART%d\n", uart_num);
    } else {
        // 使用标准printf输出恢复提示
        printf("已禁用printf重定向\n");
    }
}

/**
 * @brief 获取当前printf重定向状态
 * @return 当前是否启用了重定向
 */
bool is_printf_redirected(void) {
    return printf_redirect_enabled;
}

/**
 * @brief 获取当前重定向的UART编号
 * @return 当前重定向的UART编号（0或1）
 */
uint8_t get_redirect_uart_num(void) {
    return redirect_uart_num;
}

/**
 * @brief 智能打印函数，根据重定向状态选择输出目标
 * @param format 格式化字符串
 * @param ... 可变参数
 * @return 成功返回打印的字符数，失败返回-1
 */
int smart_printf(const char *format, ...) {
    va_list args;
    int result;
    
    if (printf_redirect_enabled) {
        // 使用uart_printf输出到串口
        va_start(args, format);
        char buffer[512];
        int len = vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        
        if (len >= 0) {
            return uart_write(redirect_uart_num, (const uint8_t *)buffer, len);
        }
        return -1;
    } else {
        // 使用标准printf输出到控制台
        va_start(args, format);
        result = vprintf(format, args);
        va_end(args);
        return result;
    }
}
