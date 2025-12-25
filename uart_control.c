#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>

// 类型定义
typedef uint8_t u8;
typedef uint32_t u32;

typedef volatile uint32_t vu32;
typedef volatile uint8_t vu8;

#include "uart.h"
#include "uart_control.h"
#include "hw_access.h"

// 命令定义
#define BOARD_SELECT_CMD_FLAG    0xF5
#define BOARD_0				     0x01
#define BOARD_1				     0x02
#define BOARD_2				     0x03
#define BOARD_3				     0x04
#define BOARD_4				     0x05

#define CMD_FLAG				 0xA5
#define BW210_WORK	             0x01
#define BW45_WORK                0x02
#define BW24_WORK                0x03
#define BW12_WORK	             0x04
#define BW6_WORK                 0x05
#define BW2_WORK                 0x06
#define DATA_TRANSM_STOP         0x07
#define EXT_1PPS_ON              0x08
#define EXT_1PPS_OFF 			 0x09
#define TRIG		 			 0x0A
#define SINGLE_BOARD			 0X0B
#define ARP_MAC_ON			 	 0x0C
#define ARP_MAC_OFF			 	 0x0D
#define ETHERNET_SET_DONE		 0x0E
#define DDC_RESET				 0x0F
#define RESET					 0x1F

#define STATE_OFF    			 0xC0
#define STATE_ON    			 0xC1

#define DATA_TRANSM_STOP_ALL	 0x17
#define TRIG_ALL				 0X1A

                     
#define ETHERNET_LOCAL_IP_0      0x20
#define ETHERNET_LOCAL_PORT_0    0x21
#define ETHERNET_LOCAL_MAC_0     0x22
#define ETHERNET_DEST_IP_0       0x23
#define ETHERNET_DEST_PORT_0     0x24
#define ETHERNET_DEST_MAC_0      0x25
                                
#define ETHERNET_LOCAL_IP_1      0x30
#define ETHERNET_LOCAL_PORT_1    0x31
#define ETHERNET_LOCAL_MAC_1     0x32
#define ETHERNET_DEST_IP_1       0x33
#define ETHERNET_DEST_PORT_1     0x34
#define ETHERNET_DEST_MAC_1      0x35
                                
#define ETHERNET_LOCAL_IP_2      0x40
#define ETHERNET_LOCAL_PORT_2    0X41
#define ETHERNET_LOCAL_MAC_2     0x42
#define ETHERNET_DEST_IP_2       0x43
#define ETHERNET_DEST_PORT_2     0x44
#define ETHERNET_DEST_MAC_2      0x45
                                
#define ETHERNET_LOCAL_IP_3      0x50
#define ETHERNET_LOCAL_PORT_3    0X51
#define ETHERNET_LOCAL_MAC_3     0x52
#define ETHERNET_DEST_IP_3       0x53
#define ETHERNET_DEST_PORT_3     0x54
#define ETHERNET_DEST_MAC_3      0x55
                                
#define ETHERNET_LOCAL_IP_4      0x60
#define ETHERNET_LOCAL_PORT_4    0x61
#define ETHERNET_LOCAL_MAC_4     0x62
#define ETHERNET_DEST_IP_4       0x63
#define ETHERNET_DEST_PORT_4     0x64
#define ETHERNET_DEST_MAC_4      0x65
                                
#define ETHERNET_LOCAL_IP_5      0x70
#define ETHERNET_LOCAL_PORT_5    0x71
#define ETHERNET_LOCAL_MAC_5     0x72
#define ETHERNET_DEST_IP_5       0x73
#define ETHERNET_DEST_PORT_5     0x74
#define ETHERNET_DEST_MAC_5      0x75
                                
#define ETHERNET_LOCAL_IP_6      0x80
#define ETHERNET_LOCAL_PORT_6    0x81
#define ETHERNET_LOCAL_MAC_6     0x82
#define ETHERNET_DEST_IP_6       0x83
#define ETHERNET_DEST_PORT_6     0x84
#define ETHERNET_DEST_MAC_6      0x85
                                
#define ETHERNET_LOCAL_IP_7      0x90
#define ETHERNET_LOCAL_PORT_7    0x91
#define ETHERNET_LOCAL_MAC_7     0x92
#define ETHERNET_DEST_IP_7       0x93
#define ETHERNET_DEST_PORT_7     0x94
#define ETHERNET_DEST_MAC_7      0x95

// 缓冲区定义 - 使用与uart.h中一致的大小
extern uint8_t RecvBuffer[UART_BUFFER_SIZE]; // 外部引用全局接收缓冲区

// 全局变量
extern signed char state_on;
extern signed char set;
extern uint8_t ddc_mode;
uint16_t SendBuffer_16;
uint32_t SendBuffer_32;
// 统一的命令处理函数
void uart_process_command(void) {
    smart_printf("Received command: 0x%02X\n", RecvBuffer[1]);
    if (RecvBuffer[0] == CMD_FLAG) {
        switch (RecvBuffer[1]) {
            case BW210_WORK :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, RecvBuffer[2]);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7001 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7002 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7006 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7007 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7008 * 4, 0);
				printf("Band width 210MHz configuration completed!\n");
				ddc_mode = 0x01;
				break;
			case BW45_WORK :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7001 * 4, RecvBuffer[2]);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7002 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7006 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7007 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7008 * 4, 0);
				printf("Band width 45MHz configuration completed!\n");
				ddc_mode = 0x02;
				break;
			case BW24_WORK :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7001 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7002 * 4, RecvBuffer[2]);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7006 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7007 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7008 * 4, 0);
				printf("Band width 24MHz configuration completed!\n");
				ddc_mode = 0x03;
				break;
                
			case BW12_WORK :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7001 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7002 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7006 * 4, RecvBuffer[2]);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7007 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7008 * 4, 0);
				printf("Band width 12MHz configuration completed!\n");
				ddc_mode = 0x04;
				break;
			case BW6_WORK :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7001 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7002 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7006 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7007 * 4, RecvBuffer[2]);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7008 * 4, 0);
				printf("Band width 6MHz configuration completed!\n");
				ddc_mode = 0x05;
				break;
			case BW2_WORK :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7001 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7002 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7006 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7007 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7008 * 4, RecvBuffer[2]);
				printf("Band width 2MHz configuration completed!\n");
				ddc_mode = 0x06;
				break;
                
           case DATA_TRANSM_STOP :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 1);
				usleep(1);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 0);
				printf("Data transmission has stopped!\n");
				break;
			case EXT_1PPS_ON :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7003 * 4, 1);
				printf("External 1pps is enabled!\n");
				break;
			case EXT_1PPS_OFF :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7003 * 4, 0);
				printf("External 1pps is stopped!\n");
				break;
            case TRIG :
				//hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7004 * 4, 1);
				usleep(1);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7004 * 4, 0);
				printf("Trig started!\n");
				break;
			case SINGLE_BOARD :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7005 * 4, 1);
				printf("Single board mode enabled!\n");
				break;
			case ARP_MAC_ON :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7009 * 4, 0);
				printf("ARP MAC is being used!\n");
				break;
            case ARP_MAC_OFF :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7009 * 4, 1);
				printf("ARP MAC is not being used!\n");
				break;
			case STATE_ON :
				state_on = 1;
				printf("Status inquiry is enabled!\n");
				break;
			case STATE_OFF :
				state_on = 0;
				printf("Status inquiry is stopped!\n");
				break;
            case DDC_RESET :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 1);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7001 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7002 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7006 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7007 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7008 * 4, 0);
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 0);
				printf("DDC reset completed!\n");
				break;
                
			case ETHERNET_LOCAL_IP_0 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8005 * 4, SendBuffer_32);
				printf("Channel 1 local IP configuration completed!\n");
				break;
			case ETHERNET_LOCAL_PORT_0 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8004 * 4, SendBuffer_16);
				printf("Channel  local PORT configuration completed!\n");
				break;
			case ETHERNET_LOCAL_MAC_0 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8007 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8006 * 4, SendBuffer_32);
				printf("Channel 1 local MAC configuration completed!\n");
				break;
			case ETHERNET_DEST_IP_0 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8009 * 4, SendBuffer_32);
				printf("Channel 1 dest IP configuration completed!\n");
				break;
			case ETHERNET_DEST_PORT_0 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8008 * 4, SendBuffer_16);
				printf("Channel 1 dest PORT configuration completed!\n");
				break;
			case ETHERNET_DEST_MAC_0 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800B * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800A * 4, SendBuffer_32);
				printf("Channel 1 dest MAC configuration completed!\n");
				break;
			case ETHERNET_LOCAL_IP_1 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8015 * 4, SendBuffer_32);
				printf("Channel 2 local IP configuration completed!\n");
				break;
			case ETHERNET_LOCAL_PORT_1 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8014 * 4, SendBuffer_16);
				printf("Channel 2 local PORT configuration completed!\n");
				break;
			case ETHERNET_LOCAL_MAC_1 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8017 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8016 * 4, SendBuffer_32);
				printf("Channel 2 local MAC configuration completed!\n");
				break;
			case ETHERNET_DEST_IP_1 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8019 * 4, SendBuffer_32);
				printf("Channel 2 dest IP configuration completed!\n");
				break;
			case ETHERNET_DEST_PORT_1 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8018 * 4, SendBuffer_16);
				printf("Channel 2 dest PORT configuration completed!\n");
				break;
			case ETHERNET_DEST_MAC_1 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801B * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801A * 4, SendBuffer_32);
				printf("Channel 2 dest MAC configuration completed!\n");
				break;
			case ETHERNET_LOCAL_IP_2 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8025 * 4, SendBuffer_32);
				printf("Channel 3 local IP configuration completed!\n");
				break;
			case ETHERNET_LOCAL_PORT_2 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8024 * 4, SendBuffer_16);
				printf("Channel 3 local PORT configuration completed!\n");
				break;
			case ETHERNET_LOCAL_MAC_2 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8027 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8026 * 4, SendBuffer_32);
				printf("Channel 3 local MAC configuration completed!\n");
				break;
			case ETHERNET_DEST_IP_2 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8029 * 4, SendBuffer_32);
				printf("Channel 3 dest IP configuration completed!\n");
				break;
			case ETHERNET_DEST_PORT_2 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8028 * 4, SendBuffer_16);
				printf("Channel 3 dest PORT configuration completed!\n");
				break;
			case ETHERNET_DEST_MAC_2 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x802B * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x802A * 4, SendBuffer_32);
				printf("Channel 3 dest MAC configuration completed!\n");
				break;
			case ETHERNET_LOCAL_IP_3 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8035 * 4, SendBuffer_32);
				printf("Channel 4 local IP configuration completed!\n");
				break;
			case ETHERNET_LOCAL_PORT_3 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8034 * 4, SendBuffer_16);
				printf("Channel 4 local PORT configuration completed!\n");
				break;
			case ETHERNET_LOCAL_MAC_3 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8037 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8036 * 4, SendBuffer_32);
				printf("Channel 4 local MAC configuration completed!\n");
				break;
			case ETHERNET_DEST_IP_3 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8039 * 4, SendBuffer_32);
				printf("Channel 4 dest IP configuration completed!\n");
				break;
			case ETHERNET_DEST_PORT_3 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8038 * 4, SendBuffer_16);
				printf("Channel 4 dest PORT configuration completed!\n");
				break;
			case ETHERNET_DEST_MAC_3 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x803B * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x803A * 4, SendBuffer_32);
				printf("Channel 4 dest MAC configuration completed!\n");
				break;
			case ETHERNET_LOCAL_IP_4 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8045 * 4, SendBuffer_32);
				printf("Channel 5 local IP configuration completed!\n");
				break;
			case ETHERNET_LOCAL_PORT_4 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8044 * 4, SendBuffer_16);
				printf("Channel 5 local PORT configuration completed!\n");
				break;
			case ETHERNET_LOCAL_MAC_4 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8047 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8046 * 4, SendBuffer_32);
				printf("Channel 5 local MAC configuration completed!\n");
				break;
			case ETHERNET_DEST_IP_4 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8049 * 4, SendBuffer_32);
				printf("Channel 5 dest IP configuration completed!\n");
				break;
			case ETHERNET_DEST_PORT_4 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8048 * 4, SendBuffer_16);
				printf("Channel 5 dest PORT configuration completed!\n");
				break;
			case ETHERNET_DEST_MAC_4 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x804B * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x804A * 4, SendBuffer_32);
				printf("Channel 5 dest MAC configuration completed!\n");
				break;
			case ETHERNET_LOCAL_IP_5 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8055 * 4, SendBuffer_32);
				printf("Channel 6 local IP configuration completed!\n");
				break;
			case ETHERNET_LOCAL_PORT_5 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8054 * 4, SendBuffer_16);
				printf("Channel 6 local PORT configuration completed!\n");
				break;
			case ETHERNET_LOCAL_MAC_5 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8057 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8056 * 4, SendBuffer_32);
				printf("Channel 6 local MAC configuration completed!\n");
				break;
			case ETHERNET_DEST_IP_5 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8059 * 4, SendBuffer_32);
				printf("Channel 6 dest IP configuration completed!\n");
				break;
			case ETHERNET_DEST_PORT_5 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8058 * 4, SendBuffer_16);
				printf("Channel 6 dest PORT configuration completed!\n");
				break;
			case ETHERNET_DEST_MAC_5 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x805B * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x805A * 4, SendBuffer_32);
				printf("Channel 6 dest MAC configuration completed!\n");
				break;
			case ETHERNET_LOCAL_IP_6 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8065 * 4, SendBuffer_32);
				printf("Channel 7 local IP configuration completed!\n");
				break;
			case ETHERNET_LOCAL_PORT_6 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8064 * 4, SendBuffer_16);
				printf("Channel 7 local PORT configuration completed!\n");
				break;
			case ETHERNET_LOCAL_MAC_6 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8067 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8066 * 4, SendBuffer_32);
				printf("Channel 7 local MAC configuration completed!\n");
				break;
			case ETHERNET_DEST_IP_6 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8069 * 4, SendBuffer_32);
				printf("Channel 7 dest IP configuration completed!\n");
				break;
			case ETHERNET_DEST_PORT_6 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8068 * 4, SendBuffer_16);
				printf("Channel 7 dest PORT configuration completed!\n");
				break;
			case ETHERNET_DEST_MAC_6 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x806B * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x806A * 4, SendBuffer_32);
				printf("Channel 7 dest MAC configuration completed!\n");
				break;
			case ETHERNET_LOCAL_IP_7 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8075 * 4, SendBuffer_32);
				printf("Channel 8 local IP configuration completed!\n");
				break;
			case ETHERNET_LOCAL_PORT_7 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8074 * 4, SendBuffer_16);
				printf("Channel 8 local PORT configuration completed!\n");
				break;
			case ETHERNET_LOCAL_MAC_7 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8077 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8076 * 4, SendBuffer_32);
				printf("Channel 8 local MAC configuration completed!\n");
				break;
			case ETHERNET_DEST_IP_7 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8079 * 4, SendBuffer_32);
				printf("Channel 8 dest IP configuration completed!\n");
				break;
			case ETHERNET_DEST_PORT_7 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8078 * 4, SendBuffer_16);
				printf("Channel 8 dest PORT configuration completed!\n");
				break;
			case ETHERNET_DEST_MAC_7 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x807B * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x807A * 4, SendBuffer_32);
				printf("Channel 8 dest MAC configuration completed!\n");
				break;
            // 以太网设置完成命令
            case ETHERNET_SET_DONE: // ETHERNET_SET_DONE
                set = 1;
                printf("Ethernet is being Configured......\n");
                hw_write32(0xF000 * 4, 1);
                break;
                
            // 重置命令
            case RESET: // RESET
                set = 0;
                ddc_mode = 0;
                state_on = 0;
                printf("Reconfigure Ethernet Parameters...\n");
                hw_write32(0x7000 * 4, 0);
                hw_write32(0x7001 * 4, 0);
                hw_write32(0x7002 * 4, 0);
                hw_write32(0x7006 * 4, 0);
                hw_write32(0x7007 * 4, 0);
                hw_write32(0x7008 * 4, 0);
                hw_write32(0xF000*4, 0);
                hw_write32(0xF001*4, 1);
                hw_write32(0xF004 * 4, 1);
                usleep(10);
                hw_write32(0xF004 * 4, 0);
                hw_write32(0xF001*4, 0);
                break;
                
            default:
                printf("CMD error! Unknown command: 0x%02X\n", RecvBuffer[1]);
                break;
        }
    }else{
        printf("CMD error! Unknown command:0x%02X 0x%02X\n", RecvBuffer[0], RecvBuffer[1]);
    }
}

// 获取命令名称
static const char* get_command_name(uint8_t cmd) {
    switch(cmd) {
        // 带宽配置命令
        case BW210_WORK: return "BW210_WORK";
        case BW45_WORK: return "BW45_WORK";
        case BW24_WORK: return "BW24_WORK";
        case BW12_WORK: return "BW12_WORK";
        case BW6_WORK: return "BW6_WORK";
        case BW2_WORK: return "BW2_WORK";
        
        // 系统控制命令
        case DATA_TRANSM_STOP: return "DATA_TRANSM_STOP";
        case DATA_TRANSM_STOP_ALL: return "DATA_TRANSM_STOP_ALL";
        case EXT_1PPS_ON: return "EXT_1PPS_ON";
        case EXT_1PPS_OFF: return "EXT_1PPS_OFF";
        case TRIG: return "TRIG";
        case TRIG_ALL: return "TRIG_ALL";
        case SINGLE_BOARD: return "SINGLE_BOARD";
        case ARP_MAC_ON: return "ARP_MAC_ON";
        case ARP_MAC_OFF: return "ARP_MAC_OFF";
        case ETHERNET_SET_DONE: return "ETHERNET_SET_DONE";
        case DDC_RESET: return "DDC_RESET";
        case RESET: return "RESET";
        case STATE_OFF: return "STATE_OFF";
        case STATE_ON: return "STATE_ON";
        
        // 以太网配置命令（板卡0）
        case ETHERNET_LOCAL_IP_0: return "ETHERNET_LOCAL_IP_0";
        case ETHERNET_LOCAL_PORT_0: return "ETHERNET_LOCAL_PORT_0";
        case ETHERNET_LOCAL_MAC_0: return "ETHERNET_LOCAL_MAC_0";
        case ETHERNET_DEST_IP_0: return "ETHERNET_DEST_IP_0";
        case ETHERNET_DEST_PORT_0: return "ETHERNET_DEST_PORT_0";
        case ETHERNET_DEST_MAC_0: return "ETHERNET_DEST_MAC_0";
        
        // 以太网配置命令（板卡1）
        case ETHERNET_LOCAL_IP_1: return "ETHERNET_LOCAL_IP_1";
        case ETHERNET_LOCAL_PORT_1: return "ETHERNET_LOCAL_PORT_1";
        case ETHERNET_LOCAL_MAC_1: return "ETHERNET_LOCAL_MAC_1";
        case ETHERNET_DEST_IP_1: return "ETHERNET_DEST_IP_1";
        case ETHERNET_DEST_PORT_1: return "ETHERNET_DEST_PORT_1";
        case ETHERNET_DEST_MAC_1: return "ETHERNET_DEST_MAC_1";
        
        // 以太网配置命令（板卡2）
        case ETHERNET_LOCAL_IP_2: return "ETHERNET_LOCAL_IP_2";
        case ETHERNET_LOCAL_PORT_2: return "ETHERNET_LOCAL_PORT_2";
        case ETHERNET_LOCAL_MAC_2: return "ETHERNET_LOCAL_MAC_2";
        case ETHERNET_DEST_IP_2: return "ETHERNET_DEST_IP_2";
        case ETHERNET_DEST_PORT_2: return "ETHERNET_DEST_PORT_2";
        case ETHERNET_DEST_MAC_2: return "ETHERNET_DEST_MAC_2";
        
        // 以太网配置命令（板卡3）
        case ETHERNET_LOCAL_IP_3: return "ETHERNET_LOCAL_IP_3";
        case ETHERNET_LOCAL_PORT_3: return "ETHERNET_LOCAL_PORT_3";
        case ETHERNET_LOCAL_MAC_3: return "ETHERNET_LOCAL_MAC_3";
        case ETHERNET_DEST_IP_3: return "ETHERNET_DEST_IP_3";
        case ETHERNET_DEST_PORT_3: return "ETHERNET_DEST_PORT_3";
        case ETHERNET_DEST_MAC_3: return "ETHERNET_DEST_MAC_3";
        
        // 以太网配置命令（板卡4）
        case ETHERNET_LOCAL_IP_4: return "ETHERNET_LOCAL_IP_4";
        case ETHERNET_LOCAL_PORT_4: return "ETHERNET_LOCAL_PORT_4";
        case ETHERNET_LOCAL_MAC_4: return "ETHERNET_LOCAL_MAC_4";
        case ETHERNET_DEST_IP_4: return "ETHERNET_DEST_IP_4";
        case ETHERNET_DEST_PORT_4: return "ETHERNET_DEST_PORT_4";
        case ETHERNET_DEST_MAC_4: return "ETHERNET_DEST_MAC_4";
        
        // 以太网配置命令（板卡5）
        case ETHERNET_LOCAL_IP_5: return "ETHERNET_LOCAL_IP_5";
        case ETHERNET_LOCAL_PORT_5: return "ETHERNET_LOCAL_PORT_5";
        case ETHERNET_LOCAL_MAC_5: return "ETHERNET_LOCAL_MAC_5";
        case ETHERNET_DEST_IP_5: return "ETHERNET_DEST_IP_5";
        case ETHERNET_DEST_PORT_5: return "ETHERNET_DEST_PORT_5";
        case ETHERNET_DEST_MAC_5: return "ETHERNET_DEST_MAC_5";
        
        // 以太网配置命令（板卡6）
        case ETHERNET_LOCAL_IP_6: return "ETHERNET_LOCAL_IP_6";
        case ETHERNET_LOCAL_PORT_6: return "ETHERNET_LOCAL_PORT_6";
        case ETHERNET_LOCAL_MAC_6: return "ETHERNET_LOCAL_MAC_6";
        case ETHERNET_DEST_IP_6: return "ETHERNET_DEST_IP_6";
        case ETHERNET_DEST_PORT_6: return "ETHERNET_DEST_PORT_6";
        case ETHERNET_DEST_MAC_6: return "ETHERNET_DEST_MAC_6";
        
        // 以太网配置命令（板卡7）
        case ETHERNET_LOCAL_IP_7: return "ETHERNET_LOCAL_IP_7";
        case ETHERNET_LOCAL_PORT_7: return "ETHERNET_LOCAL_PORT_7";
        case ETHERNET_LOCAL_MAC_7: return "ETHERNET_LOCAL_MAC_7";
        case ETHERNET_DEST_IP_7: return "ETHERNET_DEST_IP_7";
        case ETHERNET_DEST_PORT_7: return "ETHERNET_DEST_PORT_7";
        case ETHERNET_DEST_MAC_7: return "ETHERNET_DEST_MAC_7";
        
        default: return "UNKNOWN_COMMAND";
    }
}

// UART0命令处理
void uart_0_process_bw_cmd(uint8_t cmd) {
    smart_printf("UART0收到带宽命令: %s (0x%02X)\n", get_command_name(cmd), cmd);
    
    // 仅打印信息，不执行实际操作
    smart_printf("UART0: 处理命令 %s\n", get_command_name(cmd));
    
    // 模拟发送中文提示
    smart_printf("UART0: 配置完成\n");
}

// UART0处理函数
void uart_0_process() {
    int bytes_read;
    
    // 读取UART0数据
    bytes_read = uart_read(0, RecvBuffer, UART_BUFFER_SIZE, 10);
    
    if (bytes_read > 0) {
        // 检查帧头并处理命令
        if (RecvBuffer[0] == CMD_FLAG) {
            smart_printf("UART0: 收到帧头 0x%02X\n", CMD_FLAG);
            smart_printf("UART0: 收到命令 0x%02X (%s)\n", RecvBuffer[1], get_command_name(RecvBuffer[1]));
            
            uart_process_command();
            
            // 发送响应消息
            const char* response = "Command processed successfully!\r\n";
            uart_write(0, (uint8_t*)response, strlen(response));
        } else {
            smart_printf("UART0: 无效的帧头: 0x%02X\n", RecvBuffer[0]);
        }
    }
    // 如果没有读取到数据，则不进行处理，避免空缓冲区检查导致的错误
}