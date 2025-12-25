/*
 * rfdc_init.h - RFDC控制器初始化接口
 * 提供RF-DAC和RF-ADC的初始化和配置功能
 */

#ifndef RFDC_INIT_H
#define RFDC_INIT_H

#include <stdint.h>

// RFDC相关宏定义
#define RFDC_DAC_TILE_COUNT        2   // DAC tile数量
#define RFDC_ADC_TILE_COUNT        2   // ADC tile数量
#define RFDC_DAC_BLOCKS_PER_TILE   4   // 每个DAC tile的block数量
#define RFDC_ADC_BLOCKS_PER_TILE   4   // 每个ADC tile的block数量

#define RFDC_BASE_ADDR             BASE_ADDR_64BIT + 0x1000  // 示例地址，与AXI_LITE2USER_BASE_ADDR保持一致

// RFDC配置参数结构
typedef struct {
    uint32_t dac_frequency;     // DAC采样频率 (Hz)
    uint32_t adc_frequency;     // ADC采样频率 (Hz)
    uint32_t dac_nyquist_zone;  // DAC Nyquist区
    uint32_t adc_nyquist_zone;  // ADC Nyquist区
    uint32_t dac_decimation;    // DAC抽取率
    uint32_t adc_decimation;    // ADC抽取率
    uint8_t enable_mts;         // 启用多tile同步
} rfdc_config_t;

/**
 * @brief 初始化RFDC控制器
 * @return 成功返回0，失败返回-1
 */
int rfdc_init(void);

/**
 * @brief 配置RFDC参数
 * @param config RFDC配置参数
 * @return 成功返回0，失败返回-1
 */
int rfdc_configure(const rfdc_config_t *config);

/**
 * @brief 启动DAC
 * @return 成功返回0，失败返回-1
 */
int rfdc_start_dac(void);

/**
 * @brief 停止DAC
 * @return 成功返回0，失败返回-1
 */
int rfdc_stop_dac(void);

/**
 * @brief 启动ADC
 * @return 成功返回0，失败返回-1
 */
int rfdc_start_adc(void);

/**
 * @brief 停止ADC
 * @return 成功返回0，失败返回-1
 */
int rfdc_stop_adc(void);

/**
 * @brief 执行多tile同步(MTS)
 * @return 成功返回0，失败返回-1
 */
int rfdc_perform_mts(void);

/**
 * @brief 配置DAC mixer
 * @param tile DAC tile编号
 * @param block DAC block编号
 * @param frequency 混频器频率
 * @return 成功返回0，失败返回-1
 */
int rfdc_configure_dac_mixer(uint8_t tile, uint8_t block, uint32_t frequency);

/**
 * @brief 配置ADC mixer
 * @param tile ADC tile编号
 * @param block ADC block编号
 * @param frequency 混频器频率
 * @return 成功返回0，失败返回-1
 */
int rfdc_configure_adc_mixer(uint8_t tile, uint8_t block, uint32_t frequency);

/**
 * @brief 检查RFDC状态
 * @return 成功返回0，失败返回-1
 */
int rfdc_check_status(void);

#endif /* RFDC_INIT_H */
