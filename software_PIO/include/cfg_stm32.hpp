#pragma once

// 通道A boost PWM, PB1 (TIM3_CH4)
#if defined(OPENTENS_USE_STM32_ARDUINO)
const uint8_t       BOOST_A_PIN = PB1;
#else
const GpioPortPin_t BOOST_A_PIN = {
	.port = GPIOB,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_1,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO1,
  #else
	.pos = 1U,
  #endif
};

  #if defined(OPENTENS_USE_STM32_CUBE_LL)
const uint32_t  BOOST_A_CHANNEL = LL_TIM_CHANNEL_CH4;
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
const tim_oc_id BOOST_A_CHANNEL = TIM_OC4;
  #elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
const uint32_t  BOOST_A_CHANNEL = 4;
  #endif
#endif

// 通道A H桥正向 PB10
#if defined(OPENTENS_USE_STM32_ARDUINO)
const uint8_t       IN1_A_PIN = PB10;
#else
const GpioPortPin_t IN1_A_PIN = {
	.port = GPIOB,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_10,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO10,
  #else
	.pos = 10U,
  #endif
};
#endif

// 通道A H桥反向 PB11
#if defined(OPENTENS_USE_STM32_ARDUINO)
const uint8_t       IN2_A_PIN = PB11;
#else
const GpioPortPin_t IN2_A_PIN = {
	.port = GPIOB,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_11,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO11,
  #else
	.pos = 11U,
  #endif
};
#endif

// 通道B boost PWM, PA6 (TIM3_CH1)
#if defined(OPENTENS_USE_STM32_ARDUINO)
const uint8_t       BOOST_B_PIN = PA6;
#else
const GpioPortPin_t BOOST_B_PIN = {
	.port = GPIOA,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_6,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO6,
  #else
	.pos = 6U,
  #endif
};

  #if defined(OPENTENS_USE_STM32_CUBE_LL)
const uint32_t  BOOST_B_CHANNEL = LL_TIM_CHANNEL_CH1;
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
const tim_oc_id BOOST_B_CHANNEL = TIM_OC1;
  #elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
const uint32_t  BOOST_B_CHANNEL = 1;
  #endif
#endif

// 通道B H桥正向 PA7
#if defined(OPENTENS_USE_STM32_ARDUINO)
const uint8_t       IN1_B_PIN = PA7;
#else
const GpioPortPin_t IN1_B_PIN = {
	.port = GPIOA,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_7,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO7,
  #else
	.pos = 7U,
  #endif
};
#endif

// 通道B H桥反向 PB0
#if defined(OPENTENS_USE_STM32_ARDUINO)
const uint8_t       IN2_B_PIN = PB0;
#else
const GpioPortPin_t IN2_B_PIN = {
    .port = GPIOB,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_0,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO0,
  #else
	.pos = 0U,
  #endif
};
#endif

// LED, PC13
#if defined(OPENTENS_USE_STM32_ARDUINO)
const uint8_t       LED_PIN = PC13;
#else
const GpioPortPin_t LED_PIN = {
	.port = GPIOC,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_13,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO13,
  #else
	.pos = 13U,
  #endif
};
#endif


#if 0
// 3x3 matrix keypad: rows are inputs, columns are open-drain outputs.
#if defined(OPENTENS_USE_STM32_ARDUINO)
const uint8_t MATRIX_KEYPAD_ROWS[] = {
	PA3, PA4, PA5
};
const uint8_t MATRIX_KEYPAD_COLUMNS[] = {
	PA2, PA1, PA0
};
#else
const GpioPortPin_t MATRIX_KEYPAD_ROWS[] = {
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	{GPIOA, LL_GPIO_PIN_3}, {GPIOA, LL_GPIO_PIN_4}, {GPIOA, LL_GPIO_PIN_5}
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	{GPIOA, GPIO3}, {GPIOA, GPIO4}, {GPIOA, GPIO5}
  #else
	{GPIOA, 3U}, {GPIOA, 4U}, {GPIOA, 5U}
  #endif
};
const GpioPortPin_t MATRIX_KEYPAD_COLUMNS[] = {
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	{GPIOA, LL_GPIO_PIN_2}, {GPIOA, LL_GPIO_PIN_1}, {GPIOA, LL_GPIO_PIN_0}
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	{GPIOA, GPIO2}, {GPIOA, GPIO1}, {GPIOA, GPIO0}
  #else
	{GPIOA, 2U}, {GPIOA, 1U}, {GPIOA, 0U}
  #endif
};
#endif
#endif
