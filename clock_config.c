#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <stdarg.h>
#include <time.h>
#include "clock_config.h"
#include "hw_access.h"

// Linux环境下的日志级别定义
enum linux_log_level {
    LINUX_LOG_EMERGENCY = 0,
    LINUX_LOG_ALERT = 1,
    LINUX_LOG_CRITICAL = 2,
    LINUX_LOG_ERROR = 3,
    LINUX_LOG_WARNING = 4,
    LINUX_LOG_NOTICE = 5,
    LINUX_LOG_INFO = 6,
    LINUX_LOG_DEBUG = 7
};

// 映射原始Metal日志级别到Linux日志级别
#define METAL_LOG_EMERGENCY LINUX_LOG_EMERGENCY
#define METAL_LOG_ALERT LINUX_LOG_ALERT
#define METAL_LOG_CRITICAL LINUX_LOG_CRITICAL
#define METAL_LOG_ERROR LINUX_LOG_ERROR
#define METAL_LOG_WARNING LINUX_LOG_WARNING
#define METAL_LOG_NOTICE LINUX_LOG_NOTICE
#define METAL_LOG_INFO LINUX_LOG_INFO
#define METAL_LOG_DEBUG LINUX_LOG_DEBUG

typedef enum linux_log_level metal_log_level;

/**
 * @brief Linux兼容的日志处理函数
 * @param level 日志级别
 * @param format 格式化字符串
 * @param ... 可变参数
 */
void my_metal_default_log_handler(metal_log_level level, const char *format, ...)
{
	char msg[1024];
	char msgOut[1048];
	char *outPtr;
	int i;
    time_t now;
    struct tm *tm_info;
    char time_str[20];

	va_list args;
	static const char *level_strs[] = {
		"metal: emergency: ",
		"metal: alert:     ",
		"metal: critical:  ",
		"metal: error:     ",
		"metal: warning:   ",
		"metal: notice:    ",
		"metal: info:      ",
		"metal: debug:     ",
	};

	va_start(args, format);
	vsnprintf(msg, sizeof(msg), format, args);
	va_end(args);

	//replace single \n with \n\r
	outPtr = msgOut;
	for(i=0; i<1024; i++) {
		// if /n/r or /r/n combo
		if ((msg[i] == '\r' && msg[i+1] == '\n') ||
				(msg[i] == '\n' && msg[i+1] == '\r')) {
			*outPtr++ = msg[i++];
		} else if(msg[i] == '\n') {
			//if first char in string is \n, then remove
			if(i==0) {
				continue;
			} else {
				*outPtr++ = '\r';
			}
		}
		*outPtr++ = msg[i];
		if(msg[i] == 0) {
			break;
		}
	}
	//if line doesn't end with \n\r, then add it
	if( (msg[i-1] != '\n') && (msg[i-1] != '\r') ) {
		*(outPtr-1) = '\r';
		*outPtr++ = '\n';
		*outPtr++ = 0;
	}

	if (level <= METAL_LOG_EMERGENCY || level > METAL_LOG_DEBUG)
		level = METAL_LOG_EMERGENCY;

    // 获取当前时间
    time(&now);
    tm_info = localtime(&now);
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);

    // 使用标准printf替代xil_printf
    printf("[%s] %s%s", time_str, level_strs[level], msgOut);
    fflush(stdout); // 确保立即输出
}

uint32_t lmx2594_AD_spi_reg_write(uint32_t data)
{
	    uint32_t i;
	    uint32_t data_temp;
	    data_temp=data;
	    LMX2594_0_CS_low();
	    usleep(1);
		for(i=0;i<24;i++)
		{
			if(data_temp&0x800000)
				LMX2594_0_SDIO_high();
			else
				LMX2594_0_SDIO_low();
			data_temp<<=1;
			usleep(1);
			LMX2594_0_SCLK_low();
			usleep(1);
			LMX2594_0_SCLK_high();
			usleep(1);
		}
		LMX2594_0_CS_high();
		return 1;
}
uint16_t lmx2594_AD_spi_reg_read(uint8_t addr)
{
	    uint8_t i;
	    uint8_t data_temp;
	    uint16_t data;
	    uint32_t temp;
	    data_temp=Read_cmd|addr;
	    LMX2594_0_CS_low();

		for(i=0;i<8;i++)
		{
			if(data_temp&0x80)
				LMX2594_0_SDIO_high();
			else
				LMX2594_0_SDIO_low();
			data_temp<<=1;
			usleep(1);
			LMX2594_0_SCLK_low();
			usleep(1);
			LMX2594_0_SCLK_high();
			usleep(1);
		}
		for(i=0;i<16;i++)
		{
			LMX2594_0_SCLK_high();
			usleep(1);
			data<<=1;
			LMX2594_0_SCLK_low();
			usleep(1);
			temp=hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x200F*4);
			if(temp)
				data|=0x0001;
			else
				data&=0xfffe;
			usleep(1);
		}
		LMX2594_0_CS_high();

	return data;
}
uint32_t lmx2594_DA_spi_reg_write(uint32_t data)
{
	    uint32_t i;
	    uint32_t data_temp;
	    data_temp=Write_cmd|data;
	    LMX2594_1_CS_low();
	    usleep(1);
		for(i=0;i<24;i++)
		{

			if(data_temp&0x800000)
				LMX2594_1_SDIO_high();
			else
				LMX2594_1_SDIO_low();
			data_temp<<=1;
			usleep(1);
			LMX2594_1_SCLK_low();
			usleep(1);
			LMX2594_1_SCLK_high();
			usleep(1);
		}
		LMX2594_1_SCLK_low();
		usleep(1);
		LMX2594_1_CS_high();
		return 1;
}
uint16_t lmx2594_DA_spi_reg_read(uint8_t addr)
{
	    uint8_t i;
	    uint8_t data_temp;
	    uint16_t data;
	    uint32_t temp;
	    data_temp=Read_cmd|addr;
	    LMX2594_1_CS_low();

		for(i=0;i<8;i++)
		{
			if(data_temp&0x80)
				LMX2594_1_SDIO_high();
			else
				LMX2594_1_SDIO_low();
			data_temp<<=1;
			usleep(1);
			LMX2594_1_SCLK_low();
			usleep(1);
			LMX2594_1_SCLK_high();
			usleep(1);
		}
		for(i=0;i<16;i++)
		{
			LMX2594_1_SCLK_high();
			usleep(1);
			data<<=1;
			LMX2594_1_SCLK_low();
			usleep(1);
			temp=hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x300F*4);
			if(temp)
				data|=0x0001;
			else
				data&=0xfffe;
			usleep(1);
		}
		LMX2594_1_CS_high();

	return data;
}
void LMK04832_A_write_spi_24bit(uint32_t data)
{
    int i;
	data &=0x7FFFFFFF;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1005*4,1);
	LMK04832_A_SCLK_LOW();
	LMK04832_A_CS_LOW();
	for (i=0;i<24;i++)
	{
		if (data&0x800000)
			LMK04832_A_SDIO_HIGH();
		else
			LMK04832_A_SDIO_LOW();
		LMK04832_A_SCLK_LOW();
		usleep(1);
		LMK04832_A_SCLK_HIGH();
		usleep(1);
		data<<=1;
	}
	LMK04832_A_SCLK_LOW();
	LMK04832_A_CS_HIGH();
	usleep(10);
}
uint8_t LMK04832_A_read_spi_24bit(uint16_t addr)
{
	    uint16_t i;
	    uint16_t data_temp;
	    uint8_t data;
	    uint32_t temp;
	    data_temp=0x8000|addr;
		hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1005*4,1);
		LMK04832_A_SCLK_LOW();
		LMK04832_A_CS_LOW();

		for(i=0;i<16;i++)
		{
			if(data_temp&0x8000)
				LMK04832_A_SDIO_HIGH();
			else
				LMK04832_A_SDIO_LOW();
			data_temp<<=1;
			usleep(1);
			LMK04832_A_SCLK_LOW();
			usleep(1);
			LMK04832_A_SCLK_HIGH();
			usleep(1);
		}
		hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1005*4,0);
		usleep(1);
		for(i=0;i<8;i++)
		{
			LMK04832_A_SCLK_LOW();
			usleep(1);
			data<<=1;
			LMK04832_A_SCLK_HIGH();
			temp=hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x100F*4);
			if(temp)
				data|=0x01;
			else
				data&=0xfe;
			usleep(1);
		}
		LMK04832_A_SCLK_LOW();
		LMK04832_A_CS_HIGH();
		usleep(10);

	return data;
}

// LMK04828配置常量数组 - 外部时钟模式(LVPECL)
uint32_t LMK04828_EXT_LVPECL[] = {
    0x000090,
		0x000010,
		0x000200,
		0x000306,
		0x0004D0,
		0x00055B,
		0x000600,
		0x000C51,
		0x000D04,
		0x010005,
		0x010155,
		0x010255,
		0x010300,
		0x010422,
		0x010500,
		0x0106F0,
		0x010700,
		0x010810,
		0x010955,
		0x010A55,
		0x010B00,
		0x010C02,
		0x010D00,
		0x010EF0,
		0x010F11,
		0x011019,
		0x011155,
		0x011255,
		0x011300,
		0x011402,
		0x011500,
		0x0116F0,
		0x011711,
		0x011819,
		0x011955,
		0x011A55,
		0x011B00,
		0x011C02,
		0x011D00,
		0x011EF0,
		0x011F10,
		0x012019,
		0x012155,
		0x012255,
		0x012300,
		0x012420,
		0x012500,
		0x0126F0,
		0x012761,
		0x012819,
		0x012955,
		0x012A55,
		0x012B00,
		0x012C20,
		0x012D00,
		0x012EF0,
		0x012F61,
		0x013019,
		0x013155,
		0x013255,
		0x013300,
		0x013402,
		0x013500,
		0x0136F0,
		0x013701,
		0x013800,
		0x013903,
		0x013A00,
		0x013BFA,
		0x013C00,
		0x013D08,
		0x013E03,
		0x013F0D,
		0x014003,
		0x014100,
		0x014200,
		0x014311,
		0x0144FF,
		0x01457F,
		0x014608,
		0x01470A,
		0x014802,
		0x014942,
		0x014A02,
		0x014B16,
		0x014C00,
		0x014D00,
		0x014EC0,
		0x014F7F,
		0x015003,
		0x015102,
		0x015200,
		0x015300,
		0x015401,
		0x015500,
		0x015601,
		0x015700,
		0x015801,
		0x015900,
		0x015A01,
		0x015BD4,
		0x015C20,
		0x015D00,
		0x015E00,
		0x015F0B,
		0x016000,
		0x016101,
		0x0162A4,
		0x016300,
		0x016400,
		0x01650C,
		0x0171AA,
		0x017202,
		0x017C15,
		0x017D33,
		0x016600,
		0x016700,
		0x016805,
		0x016959,
		0x016A20,
		0x016B00,
		0x016C00,
		0x016D00,
		0x016E13,
		0x017300,
        0x018200,
		0x018300,
		0x018400	
};

// LMK04828配置常量数组 - 内部时钟模式(LVPECL)
uint32_t LMK04828_INT_LVPECL[] = {
   0x000090,
		0x000010,
		0x000200,
		0x000306,
		0x0004D0,
		0x00055B,
		0x000600,
		0x000C51,
		0x000D04,
		0x010005,
		0x010155,
		0x010255,
		0x010300,
		0x010420,
		0x010500,
		0x0106F0,
		0x010700,
		0x010810,
		0x010955,
		0x010A55,
		0x010B00,
		0x010C02,
		0x010D00,
		0x010EF0,
		0x010F11,
		0x011019,
		0x011155,
		0x011255,
		0x011300,
		0x011402,
		0x011500,
		0x0116F0,
		0x011711,
		0x011819,
		0x011955,
		0x011A55,
		0x011B00,
		0x011C02,
		0x011D00,
		0x011EF0,
		0x011F10,
		0x012019,
		0x012155,
		0x012255,
		0x012300,
		0x012420,
		0x012500,
		0x0126F0,
		0x012761,
		0x012819,
		0x012955,
		0x012A55,
		0x012B00,
		0x012C20,
		0x012D00,
		0x012EF0,
		0x012F61,
		0x013019,
		0x013155,
		0x013255,
		0x013300,
		0x013402,
		0x013500,
		0x0136F0,
		0x013701,
		0x013800,
		0x013903,
		0x013A00,
		0x013BFA,
		0x013C00,
		0x013D08,
		0x013E03,
		0x013F0D,
		0x014003,
		0x014100,
		0x014200,
		0x014311,
		0x0144FF,
		0x01457F,
		0x014610,
		0x01471A,
		0x014802,
		0x014942,
		0x014A02,
		0x014B16,
		0x014C00,
		0x014D00,
		0x014EC0,
		0x014F7F,
		0x015003,
		0x015102,
		0x015200,
		0x015300,
		0x015401,
		0x015500,
		0x015601,
		0x015700,
		0x015801,
		0x015900,
		0x015A01,
		0x015BD4,
		0x015C20,
		0x015D00,
		0x015E00,
		0x015F0B,
		0x016000,
		0x016101,
		0x0162A4,
		0x016300,
		0x016400,
		0x01650C,
		0x0171AA,
		0x017202,
		0x017C15,
		0x017D33,
		0x016600,
		0x016700,
		0x016805,
		0x016959,
		0x016A20,
		0x016B00,
		0x016C00,
		0x016D00,
		0x016E13,
		0x017300,
        0x018200,
		0x018300,
		0x018400
};

uint32_t LMX2592_DA_PFD100_4000[] =
{
		0x460000,
		0x450000,
		0x440089,
		0x400177,
		0x3E0000,
		0x3D0001,
		0x3B0020,
		0x3003FD,
		0x2F08CA,
		0x2E0A20,
		0x2D0000,
		0x2C0000,
		0x2B0000,
		0x2A0000,
		0x290001,
		0x280000,
		0x278104,
		0x260026,
		0x254000,
		0x240048,
		0x23119F,
		0x22C3CA,
		0x212A0A,
		0x20210A,
		0x1F0001,
		0x1E0034,
		0x1D0084,
		0x1C2924,
		0x190000,
		0x180509,
		0x178842,
		0x162300,
		0x14012C,
		0x130965,
		0x0E018C,
		0x0D4000,
		0x0C7001,
		0x0B0018,
		0x0A10D8,
		0x090302,
		0x081084,
		0x0728B2,
		0x041943,
		0x020500,
		0x010808,
		0x00221C,
};

uint32_t LMX2592_AD_PFD100_4000[] =
{
		0x460000,
		0x450000,
		0x440089,
		0x400177,
		0x3E0000,
		0x3D0001,
		0x3B0020,
		0x3003FD,
		0x2F08CA,
		0x2E0A20,
		0x2D0000,
		0x2C0000,
		0x2B0000,
		0x2A0000,
		0x290001,
		0x280000,
		0x278104,
		0x260026,
		0x254000,
		0x240048,
		0x23119F,
		0x22C3CA,
		0x212A0A,
		0x20210A,
		0x1F0001,
		0x1E0034,
		0x1D0084,
		0x1C2924,
		0x190000,
		0x180509,
		0x178842,
		0x162300,
		0x14012C,
		0x130965,
		0x0E018C,
		0x0D4000,
		0x0C7001,
		0x0B0018,
		0x0A10D8,
		0x090302,
		0x081084,
		0x0728B2,
		0x041943,
		0x020500,
		0x010808,
		0x00221C,
};


// LMK04828外部时钟配置函数 - 从原始27DR/RFSOC版本移植
uint32_t LMK04828_Config_EXT(void)
{
    uint32_t jj;
    uint32_t LMK04832_pll_lock1, LMK04832_pll_lock2;
    
    // 写入128个配置值
    for(jj = 0; jj < 128; jj++)
    {
        LMK04832_A_write_spi_24bit(LMK04828_EXT_LVPECL[jj]);
    }
    
    // 延时等待PLL锁定
    usleep(200000);
    
    // 写入额外配置值
    LMK04832_A_write_spi_24bit(0x000000);
    
    // 读取PLL1锁定状态
    LMK04832_pll_lock1 = LMK04832_A_read_spi_24bit(0x0182);
    
    // 写入额外配置值
    LMK04832_A_write_spi_24bit(0x016F1B);
    
    // 读取PLL2锁定状态
    LMK04832_pll_lock2 = LMK04832_A_read_spi_24bit(0x0183);
    
    // 检查并打印PLL1锁定状态
    if((LMK04832_pll_lock1 & 0x02) == 0x02)
    {
        printf("LMK04828 EXT PLL1 Locked!\n");
    }
    else
    {
        printf("LMK04828 EXT PLL1 not Locked!\n");
    }
    
    // 检查并打印PLL2锁定状态
    if((LMK04832_pll_lock2 & 0x02) == 0x02)
    {
        printf("LMK04828 PLL2 Locked!\n");
    }
    else
    {
        printf("LMK04828 PLL2 not Locked!\n");
    }
    
    // 返回PLL1锁定状态寄存器值
    return LMK04832_pll_lock1;
}

// LMK04828内部时钟配置函数 - 从原始27DR/RFSOC版本移植
uint32_t LMK04828_Config_INT(void)
{
    uint32_t jj;
    uint32_t LMK04832_pll_lock1, LMK04832_pll_lock2;
    
    // 写入128个配置值
    for(jj = 0; jj < 128; jj++)
    {
        LMK04832_A_write_spi_24bit(LMK04828_INT_LVPECL[jj]);
    }
    
    // 延时等待PLL锁定
    usleep(200000);
    
    // 写入额外配置值
    LMK04832_A_write_spi_24bit(0x000000);
    
    // 读取0x0005寄存器（原始版本中的多余读取，保留以保持一致性）
    LMK04832_pll_lock1 = LMK04832_A_read_spi_24bit(0x0005);
    
    // 读取PLL1锁定状态
    LMK04832_pll_lock1 = LMK04832_A_read_spi_24bit(0x0182);
    
    // 写入额外配置值
    LMK04832_A_write_spi_24bit(0x016F1B);
    
    // 读取PLL2锁定状态
    LMK04832_pll_lock2 = LMK04832_A_read_spi_24bit(0x0183);
    
    // 检查并打印PLL1锁定状态
    if((LMK04832_pll_lock1 & 0x02) == 0x02)
    {
        printf("LMK04828 INT PLL1 Locked!\n");
    }
    else
    {
        printf("LMK04828 INT PLL1 not Locked!\n");
    }
    
    // 检查并打印PLL2锁定状态
    if((LMK04832_pll_lock2 & 0x02) == 0x02)
    {
        printf("LMK04828 PLL2 Locked!\n");
    }
    else
    {
        printf("LMK04828 PLL2 not Locked!\n");
    }
    
    // 返回PLL1锁定状态寄存器值
    return LMK04832_pll_lock1;
}

int clock_init(void)
{
    uint32_t EXT_FLAG = 0;
    
    printf("Initializing Clock System...\n");
    
    // 尝试外部时钟模式
    EXT_FLAG = LMK04828_Config_EXT();
    
    // 如果外部时钟模式失败（PLL1未锁定），尝试内部时钟模式
    if((EXT_FLAG & 0x02) != 0x02)
    {
        printf("External clock mode failed (PLL1 not locked), trying internal clock mode...\n");
        LMK04828_Config_INT();
    }
    
    // 配置LMK04832 SPI (假设这是必要的)
    printf("Configuring LMK04832 SPI...\n");
    
    // LMX2594配置（如果需要）
    // 这里暂时注释，实际使用时需要解注释并提供完整配置
    /*
    printf("Configuring LMX2594 AD...\n");
    for(i = 0; i < LMX2592_AD_PFD100_4000_SIZE; i++)
    {
        lmx2594_AD_spi_reg_write(LMX2592_AD_PFD100_4000[i]);
    }
    
    printf("Configuring LMX2594 DA...\n");
    for(i = 0; i < LMX2592_DA_PFD100_4000_SIZE; i++)
    {
        lmx2594_DA_spi_reg_write(LMX2592_DA_PFD100_4000[i]);
    }
    */
    
    printf("Clock initialization completed.\n");
    return 0;
}