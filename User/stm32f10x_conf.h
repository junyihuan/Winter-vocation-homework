#ifndef __STM32F10x_CONF_H
#define __STM32F10x_CONF_H

/*本工程使用GPIO、RCC、TIM和I2C外设，保留工程模板中的断言开关*/
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_tim.h"
#include "stm32f10x_i2c.h"
#include "misc.h"

/* #define USE_FULL_ASSERT    1 */

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line);
#define assert_param(expr) ((expr) ? (void)0 : assert_failed((uint8_t *)__FILE__, __LINE__))
#else
#define assert_param(expr) ((void)0)
#endif

#endif
