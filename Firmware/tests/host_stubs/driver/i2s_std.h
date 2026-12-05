#pragma once
#include "Arduino.h"
#define I2S_NUM_0 0
#define I2S_ROLE_MASTER 0
#define I2S_DATA_BIT_WIDTH_16BIT 16
#define I2S_SLOT_MODE_STEREO 2
#define I2S_GPIO_UNUSED -1
#define ESP_OK 0
using gpio_num_t=int;using i2s_chan_handle_t=void*;
struct i2s_chan_config_t{int dma_desc_num,dma_frame_num;bool auto_clear;};
#define I2S_CHANNEL_DEFAULT_CONFIG(a,b) i2s_chan_config_t{}
struct i2s_std_config_t{int clk_cfg,slot_cfg;struct {int mclk,bclk,ws,dout,din;}gpio_cfg;};
#define I2S_STD_CLK_DEFAULT_CONFIG(x) (x)
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(a,b) (a+b)
inline int i2s_new_channel(i2s_chan_config_t*,i2s_chan_handle_t*,void*){return -1;}
inline int i2s_channel_disable(i2s_chan_handle_t){return 0;}
inline int i2s_del_channel(i2s_chan_handle_t){return 0;}
inline int i2s_channel_init_std_mode(i2s_chan_handle_t,i2s_std_config_t*){return 0;}
inline int i2s_channel_enable(i2s_chan_handle_t){return 0;}
inline int i2s_channel_write(i2s_chan_handle_t,const void*,size_t n,size_t*w,int){*w=n;return 0;}
