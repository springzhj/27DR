/*
 * main.c - 27DR_RFSOC Linux程序主入口
 * 实现系统初始化、主循环和资源管理
 */

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>

#include <pthread.h>

#include "hw_access.h"
#include "uart.h"
#include "uart_control.h"
#include "sysmon.h"
#include "rfdc_init.h"
#include "clock_config.h"
#include "i2c.h"
#include "gpio_control.h"
#include "xrfdc.h"
#include <stdint.h>
#include "xrfdc_mts.h"
#include "rfdc_init.h"
#include "xparameters.h"

#define XST_SUCCESS 0
#define XST_FAILURE 1
// 全局变量
int running = 1;              // 程序运行标志
pthread_t uart0_thread_id;    // UART0线程ID
pthread_t uart1_thread_id;    // UART1线程ID
int set_flag = 0;             // 以太网配置完成标志
int EXT_FLAG = 0;             // 外部标志
signed char state_on = 0;     // 状态开启标志
signed char set = 0;          // 设置标志
XRFdc RFdcInst;      /* RFdc driver instance */
XRFdc* RFdcInstPtr = &RFdcInst;
XRFdc_Config *ConfigPtr;
XRFdc_Mixer_Settings Get_ADC_Mixer_Settings;
XRFdc_Mixer_Settings Get_DAC_Mixer_Settings;
XRFdc_Mixer_Settings Set_ADC_Mixer_Settings;
XRFdc_Mixer_Settings Set_DAC_Mixer_Settings;
/* ADC MTS Settings */
XRFdc_MultiConverter_Sync_Config ADC_Sync_Config;

/* DAC MTS Settings */
XRFdc_MultiConverter_Sync_Config DAC_Sync_Config;
u32 tile,block;
int Status, status_adc, status_dac;

u32 ii;
u32 factor;

/**
 * @brief UART0线程处理函数
 * @param arg 线程参数
 * @return 线程退出码
 */
static void* uart0_thread(void* arg) {
    (void)arg;  // 消除未使用参数警告
    while (running) {
        uart_0_process();
        usleep(1000);  // 1ms延时，避免CPU占用过高
    }
    return NULL;
}

/**
 * @brief UART1线程处理函数
 * @param arg 线程参数
 * @return 线程退出码
 */
static void* uart1_thread(void* arg) {
    (void)arg;  // 消除未使用参数警告
    while (running) {
        uart_1_process();
        usleep(1000);  // 1ms延时，避免CPU占用过高
    }
    return NULL;
}

/**
 * @brief 信号处理函数
 * @param sig 信号编号
 */
static void signal_handler(int sig) {
    smart_printf("Received signal %d, shutting down...\n", sig);
    running = 0;
}

/**
 * @brief 清理资源
 */
static void cleanup_resources(void) {
    smart_printf("Cleaning up resources...\n");
    
    
    // 关闭UART接口
    uart_close(0);
    uart_close(1);
    
    // 关闭硬件访问
    hw_close();
    
    // 释放LED资源
    led_release();
}

/**
 * @brief 打印应用程序头信息
 */
static void print_app_header(void) {
    // 初始化阶段使用标准printf，因为UART可能还未初始化
    printf("============================================\n");
    printf("  27DR_RFSOC Linux Application\n");
    printf("  Version: 1.0.0\n");
    printf("============================================\n\n");
}

/**
 * @brief 主函数
 * @param argc 命令行参数数量
 * @param argv 命令行参数
 * @return 成功返回0，失败返回非0值
 */
int main(int argc, char *argv[]) {
    (void)argc;  // 消除未使用参数警告
    (void)argv;  // 消除未使用参数警告
    int ret = 0;
    
    // 打印应用程序头信息
    print_app_header();
    
    // 设置信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    smart_printf("Initializing hardware...\n");
        
    // 初始化硬件访问
    if (hw_init() != 0) {
        smart_printf("Error: Failed to initialize hardware access\n");
        return -1;
    }
    
    // 硬件初始化完成后，设置硬件控制寄存器
    smart_printf("Setting hardware control registers...\n");
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF000 * 4, 0);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF002 * 4, 1);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF002 * 4, 0);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF003 * 4, 0);
   
    // 初始化UART系统
    if (initial_uart_sys() != 0) {
        smart_printf("Warning: Failed to initialize UART system\n");
    } else {
        // UART初始化成功后，启用printf重定向到UART0（用于命令行交互的串口）
        redirect_printf_to_uart(true, 0);
    }
    
    // 初始化系统监控器
    if (ps_sysmon_init() != 0) {
        smart_printf("Warning: Failed to initialize system monitor\n");
    }

    // 初始化其他寄存器
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x7003 * 4, 0);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x7005 * 4, 0);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x7009 * 4, 0);

    // 配置PCA9535 I/O扩展器
    smart_printf("Configuring PCA9535 I/O expander...\n");
    if (i2c_configure_pca9535() != I2C_SUCCESS) {
        smart_printf("Warning: Failed to configure PCA9535\n");
    }
    
    // 初始化LED控制
    smart_printf("Initializing LED control...\n");
    if (led_init() != GPIO_SUCCESS) {
        smart_printf("Warning: Failed to initialize LED control\n");
    } else {
        // LED初始化成功，先测试一下
        smart_printf("Testing LED control...\n");
        led_control(1);  // 打开LED
        usleep(500000);  // 等待500ms
        led_control(0);  // 关闭LED
        usleep(500000);  // 等待500ms
        led_control(1);  // 保持LED开启
        smart_printf("LED control initialized successfully\n");
    }
    LMK04832_A_RESET_HIGH();
	LMK04832_A_RESET_LOW();
	LMK04832_A_CS_HIGH();
    LMX2594_0_CS_high();
    LMX2594_1_CS_high();

    // 初始化时钟
    EXT_FLAG=LMK04828_Config_EXT();

    if(EXT_FLAG==0)
    {
    	LMK04828_Config_INT();
        led_control(0);
    }
    else
    {
        led_control(1);
    }

    LMK04832_A_write_spi_24bit(0x014311);
    LMK04832_A_write_spi_24bit(0x010E70);
    LMK04832_A_write_spi_24bit(0x0144FD);
    LMK04832_A_write_spi_24bit(0x011670);
    LMK04832_A_write_spi_24bit(0x0144F9);
    LMK04832_A_write_spi_24bit(0x012670);
    LMK04832_A_write_spi_24bit(0x0144E9);
    LMK04832_A_write_spi_24bit(0x012E70);
    LMK04832_A_write_spi_24bit(0x0144C9);
    LMK04832_A_write_spi_24bit(0x013670);
    LMK04832_A_write_spi_24bit(0x014489);
    LMK04832_A_write_spi_24bit(0x014001);
    LMK04832_A_write_spi_24bit(0x014409);
    LMK04832_A_write_spi_24bit(0x013900);
    LMK04832_A_write_spi_24bit(0x014311);
    LMK04832_A_write_spi_24bit(0x014331);
    LMK04832_A_write_spi_24bit(0x014311);
    LMK04832_A_write_spi_24bit(0x012670);
    LMK04832_A_write_spi_24bit(0x012E70);
    LMK04832_A_write_spi_24bit(0x01440B);
    LMK04832_A_write_spi_24bit(0x01440F);
    LMK04832_A_write_spi_24bit(0x01441F);
    LMK04832_A_write_spi_24bit(0x01443F);
    LMK04832_A_write_spi_24bit(0x01447F);
    LMK04832_A_write_spi_24bit(0x0144FF);
    LMK04832_A_write_spi_24bit(0x013903);


    sleep(1);
    
    // 配置LMX2594 AD
    uint32_t clock_locked;
    if(LMX2594_EN==0)
    {
        lmx2594_AD_spi_reg_write(0x002210);
        lmx2594_AD_spi_reg_write(0x01080b);
        // 读取温度寄存器但不使用结果
        lmx2594_AD_spi_reg_read(0x01);

        lmx2594_AD_spi_reg_write(0x000002);
        usleep(10000);
        for(int jj=0;jj<46;jj++)
        {
            lmx2594_AD_spi_reg_write(LMX2592_AD_PFD100_4000[jj]);
        }
        usleep(100000);
        lmx2594_AD_spi_reg_write(LMX2592_AD_PFD100_4000[45]);
        usleep(100000);
    }
    clock_locked=hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x200F*4);
    if(clock_locked==1)
    {
        smart_printf("LMK2594 1 Locked!\n");
    }
    else
    {
        smart_printf("LMK2594 1 not Locked!\n");
    }
    
    sleep(1);
    
    // 配置LMX2594 DA
    if(LMX2594_EN==0)
    {
        lmx2594_DA_spi_reg_write(0x002210);
        lmx2594_DA_spi_reg_write(0x01080b);
        // 读取温度寄存器但不使用结果
        lmx2594_DA_spi_reg_read(0x01);

        lmx2594_DA_spi_reg_write(0x000002);
        usleep(10000);
        for(int jj=0;jj<46;jj++)
        {
            lmx2594_DA_spi_reg_write(LMX2592_DA_PFD100_4000[jj]);
        }
        usleep(100000);
        lmx2594_DA_spi_reg_write(LMX2592_DA_PFD100_4000[45]);
        usleep(100000);
    }
    clock_locked=hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x300F*4);
    if(clock_locked==1)
    {
        smart_printf("LMK2594 2 Locked!\n");
    }
    else
    {
        smart_printf("LMK2594 2 not Locked!\n");
    }
    
    sleep(1);
    // 初始化RFDC控制器
    if (rfdc_init() != 0) {
        smart_printf("Warning: Failed to initialize RFDC\n");
    }
    // ConfigPtr = XRFdc_LookupConfig(XPAR_XRFDC_0_DEVICE_ID);
	// if (ConfigPtr == NULL) {
	//     printf("Failed to init RFdc driver\r\n");
	// 	return XST_FAILURE;
	// }else{
	// 	//printf("\r\nSilicon Revision: %d\r\n\n", ConfigPtr->SiRevision);
    //     printf("init RFdc driver success\r\n");
	// }

	// /* Initializes the controller */
	// Status = XRFdc_CfgInitialize(&RFdcInst, ConfigPtr);

	// if (Status != XST_SUCCESS) {
	// 	printf("Failed to init RFdc controller\r\n");
	// 	return XST_FAILURE;
	// }
	// else {
	// 		printf("The RFDC controller is initialized.\r\n");
	// }


	// XRFdc_StartUp(RFdcInstPtr, XRFDC_DAC_TILE, 0);
	// XRFdc_StartUp(RFdcInstPtr, XRFDC_DAC_TILE, 1);
	// XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, 0);
	// XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, 1);
	// XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, 2);
	// XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, 3);
	// for(tile=0;tile<2; tile++)
	// {
	// 	XRFdc_Reset(RFdcInstPtr, XRFDC_DAC_TILE, tile);
	// 	XRFdc_SetNyquistZone(RFdcInstPtr, XRFDC_DAC_TILE, tile, 0, XRFDC_ODD_NYQUIST_ZONE);
	//    for(block=0; block<4; block++)
	//    {
	// 		  XRFdc_GetMixerSettings (RFdcInstPtr, XRFDC_DAC_TILE, tile, block,&Get_DAC_Mixer_Settings);
	// 		  Get_DAC_Mixer_Settings.FineMixerScale = XRFDC_MIXER_SCALE_AUTO; //Mixer Settings are updated with a tile event
	// 		  Get_DAC_Mixer_Settings.EventSource = XRFDC_EVNT_SRC_SYSREF; //Mixer Settings are updated with a tile event
	// 		  XRFdc_SetMixerSettings (RFdcInstPtr, XRFDC_DAC_TILE, tile, block,&Get_DAC_Mixer_Settings);
	// 		  XRFdc_ResetNCOPhase(RFdcInstPtr,XRFDC_DAC_TILE,tile,block);
	// 		  //XRFdc_UpdateEvent(RFdcInstPtr, XRFDC_DAC_TILE, tile, block, XRFDC_EVNT_SRC_SYSREF);
	//    }
	//    //XRFdc_SetupFIFO(RFdcInstPtr,XRFDC_DAC_TILE,tile,1);
	// }


	// for(tile=0;tile<4; tile++)
	// {
	//    XRFdc_Reset(RFdcInstPtr, XRFDC_ADC_TILE, tile);
	//    XRFdc_SetNyquistZone(RFdcInstPtr, XRFDC_ADC_TILE, tile, 0, XRFDC_ODD_NYQUIST_ZONE);
	//    for(block=0; block<2; block++)
	//    {
	// 		  XRFdc_GetMixerSettings (RFdcInstPtr, XRFDC_ADC_TILE, tile, block,&Get_ADC_Mixer_Settings);
	// 		  Get_ADC_Mixer_Settings.FineMixerScale = XRFDC_MIXER_SCALE_AUTO; //Mixer Settings are updated with a tile event
	// 		  Get_ADC_Mixer_Settings.EventSource = XRFDC_EVNT_SRC_SYSREF; //Mixer Settings are updated with a tile event
	// 		  XRFdc_SetMixerSettings (RFdcInstPtr, XRFDC_ADC_TILE, tile, block,&Get_ADC_Mixer_Settings);
	// 		  XRFdc_ResetNCOPhase(RFdcInstPtr,XRFDC_ADC_TILE,tile,block);
	// 		  //XRFdc_UpdateEvent(RFdcInstPtr, XRFDC_ADC_TILE, tile, block, XRFDC_EVNT_SRC_SYSREF);
	//    }
	// }


    // /* Initialize DAC MTS Settings */
	// //XRFdc_MultiConverter_Init (&DAC_Sync_Config, 0, 0,XRFDC_TILE_ID0);
	// XRFdc_MultiConverter_Init (&DAC_Sync_Config, 0, 0);
	// DAC_Sync_Config.RefTile=0;
    // DAC_Sync_Config.Tiles = 0x3;	/* Sync DAC tiles 0 and 1 */
    // DAC_Sync_Config.SysRef_Enable=1;
    // DAC_Sync_Config.Target_Latency=168;//168
    // status_dac = XRFdc_MultiConverter_Sync(RFdcInstPtr, XRFDC_DAC_TILE,&DAC_Sync_Config);
    // if(status_dac == XRFDC_MTS_OK)
    // {
    // 	printf("INFO : DAC Multi-Tile-Sync completed successfully\n");
    // }
    // else
    // {
    // 	printf("ERROR : DAC Multi-Tile-Sync did not complete successfully. Error code is %u \n",status_dac);
    // }

    // /* Initialize ADC MTS Settings */
	// //XRFdc_MultiConverter_Init (&DAC_Sync_Config, 0, 0,XRFDC_TILE_ID0);
	// XRFdc_MultiConverter_Init (&DAC_Sync_Config, 0, 0);
	// ADC_Sync_Config.RefTile=0;	
    // ADC_Sync_Config.Tiles = 0xF;	/* Sync ADC tiles 0, 2 */
    // ADC_Sync_Config.SysRef_Enable=1;
    // ADC_Sync_Config.Target_Latency=106;//106
    // status_adc = XRFdc_MultiConverter_Sync(RFdcInstPtr, XRFDC_ADC_TILE,&ADC_Sync_Config);
    // if(status_adc == XRFDC_MTS_OK)
    // {
    // 	printf("INFO : ADC Multi-Tile-Sync completed successfully\n");
    // }else
    // {
	// 	printf("ERROR : ADC Multi-Tile-Sync did not complete successfully. Error code is %u \n",status_adc);
    // }

    // printf("\n\n=== Multi-Tile Sync Report ===\n");
    // for(ii=0; ii<2; ii++)
    // {
    //     if((1<<ii)&DAC_Sync_Config.Tiles) {
    //             XRFdc_GetInterpolationFactor(RFdcInstPtr, ii, 0, &factor);
    //             printf("DAC%d: Latency(T1) =%3d, Adjusted Delay"
	// 			 "Offset(T%d) =%3d\n", ii, DAC_Sync_Config.Latency[ii],
	// 					 factor, DAC_Sync_Config.Offset[ii]);
    //     }
    // }
    // for(ii=0; ii<4; ii++)
    // {
    //     if((1<<ii)&ADC_Sync_Config.Tiles) {
    //             XRFdc_GetDecimationFactor(RFdcInstPtr, ii, 0, &factor);
    //             printf("ADC%d: Latency(T1) =%3d, Adjusted Delay"
	// 			 "Offset(T%d) =%3d\n", ii, ADC_Sync_Config.Latency[ii],
	// 					 factor, ADC_Sync_Config.Offset[ii]);
    //     }
    // }

	

	usleep(7000000);
    // 配置以太网
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x9000*4, 1000000);
    
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 1);
    
    smart_printf("Ethernet is being configured...\n");
    
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, 0xff);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 0);

    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7004 * 4, 1);
    usleep(1);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7004 * 4, 0);
    usleep(2000000);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x7000 * 4, 0);
    usleep(4000000);

    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF000*4, 0);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001*4, 1);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF004 * 4, 1);
    usleep(10);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF004 * 4, 0);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001*4, 0);
    usleep(100);
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF000 * 4, 1);

    usleep(7000000);
    
    printf("Ethernet configuration completed!\n");
    // Send byte 0xFE to UART1
    SendBuffer[0] = 0xFE;
    uart_write(1, SendBuffer, 1);
    int set_flag = 0;

    
    // 创建UART处理线程
    int thread_ret;
    thread_ret = pthread_create(&uart0_thread_id, NULL, uart0_thread, NULL);
    if (thread_ret != 0) {
        smart_printf("Error: Failed to create UART0 thread\n");
        return -1;
    }
    
    thread_ret = pthread_create(&uart1_thread_id, NULL, uart1_thread, NULL);
    if (thread_ret != 0) {
        smart_printf("Error: Failed to create UART1 thread\n");
        pthread_cancel(uart0_thread_id);  // 取消已创建的UART0线程
        return -1;
    }
    
    smart_printf("Initialization completed\n");

    
    // 主循环
    while (running) {
        // 读取系统监控信息
        ps_sysmon_read_all();
        
        // 检查state_on标志并查询系统状态
        if (state_on) {
            pl_state_inquiry();
            ps_sysmon_read_all();
            sleep(1);  // 1秒延时
        }
        
        // 等待set标志被置为1
        while (set != 1 && running) {
            set_flag = 1;
            sleep(0.1);  // 1ms延时，避免CPU占用过高
        }
        
        // 处理以太网配置完成
        if (set_flag && running) {
            sleep(5);  // 5秒延时
            printf("Ethernet configuration completed!\n");
            SendBuffer[0] = 0xFE;
            uart_write(1, SendBuffer, 1);
            set_flag = 0;
        }
        
        // 延时100ms
        sleep(0.1); 
    }
    
    // 等待UART线程结束
    pthread_join(uart0_thread_id, NULL);
    pthread_join(uart1_thread_id, NULL);
    
    // 清理资源
    cleanup_resources();
    
    // 退出前恢复原始输出
    redirect_printf_to_uart(false, 0);
    printf("Application exited\n");
    return ret;
}
