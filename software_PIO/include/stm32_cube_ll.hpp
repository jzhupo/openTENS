#pragma once

// Treat stm32f1xx_ll_tim.h as a system header to suppress its warnings.
// .platformio/packages/framework-stm32cubef1/Drivers/STM32F1xx_HAL_Driver/Inc/stm32f1xx_ll_tim.h: In function 'void LL_TIM_ConfigBRK(TIM_TypeDef*, uint32_t)':
// .platformio/packages/framework-stm32cubef1/Drivers/STM32F1xx_HAL_Driver/Inc/stm32f1xx_ll_tim.h:2809:10: warning: conversion to void will not access object of type 'volatile uint32_t {aka volatile long unsigned int}'
// (void)(tmpreg);
#pragma GCC system_header
#include <stm32f1xx_ll_tim.h>
