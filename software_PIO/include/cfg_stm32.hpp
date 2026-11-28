#pragma once

// 通道A boost PWM, PB1 (TIM3_CH4)
#if defined(OPENTENS_USE_STM32_ARDUINO)
constexpr uint8_t      BOOST_A_PIN = PB1;
#else
constexpr gpio_stm32_t BOOST_A_PIN = {
	.port = GPIOB,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_1,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO1,
  #elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.mask = 1UL << 1,
  #endif
};

  #if defined(OPENTENS_USE_STM32_CUBE_LL)
constexpr uint32_t  BOOST_A_CHANNEL = LL_TIM_CHANNEL_CH4;
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
constexpr tim_oc_id BOOST_A_CHANNEL = TIM_OC4;
  #elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
constexpr uint32_t  BOOST_A_CHANNEL = 4;
  #endif
#endif

// 通道A H桥正向 PB10
constexpr gpio_stm32_t IN1_A_PIN = {
	.port = GPIOB,
#if defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_ARDUINO)
	.mask = LL_GPIO_PIN_10,
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO10,
#elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.mask = 1UL << 10,
#endif
#if defined(OPENTENS_USE_STM32_ARDUINO)
	.pin = PB10,
#endif
};

// 通道A H桥反向 PB11
constexpr gpio_stm32_t IN2_A_PIN = {
	.port = GPIOB,
#if defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_ARDUINO)
	.mask = LL_GPIO_PIN_11,
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO11,
#elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.mask = 1UL << 11,
#endif
#if defined(OPENTENS_USE_STM32_ARDUINO)
	.pin = PB11,
#endif
};


// 通道B boost PWM, PA6 (TIM3_CH1)
#if defined(OPENTENS_USE_STM32_ARDUINO)
constexpr uint8_t      BOOST_B_PIN = PA6;
#else
constexpr gpio_stm32_t BOOST_B_PIN = {
	.port = GPIOA,
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_6,
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO6,
  #elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.mask = 1UL << 6,
  #endif
};

  #if defined(OPENTENS_USE_STM32_CUBE_LL)
constexpr uint32_t  BOOST_B_CHANNEL = LL_TIM_CHANNEL_CH1;
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
constexpr tim_oc_id BOOST_B_CHANNEL = TIM_OC1;
  #elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
constexpr uint32_t  BOOST_B_CHANNEL = 1;
  #endif
#endif

// 通道B H桥正向 PA7
constexpr gpio_stm32_t IN1_B_PIN = {
	.port = GPIOA,
#if defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_ARDUINO)
	.mask = LL_GPIO_PIN_7,
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO7,
#elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.mask = 1UL << 7,
#endif
#if defined(OPENTENS_USE_STM32_ARDUINO)
	.pin = PA7,
#endif
};

// 通道B H桥反向 PB0
constexpr gpio_stm32_t IN2_B_PIN = {
    .port = GPIOB,
#if defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_ARDUINO)
	.mask = LL_GPIO_PIN_0,
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO0,
#elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
    .mask = 1U << 0,
#endif
#if defined(OPENTENS_USE_STM32_ARDUINO)
    .pin = PB0,
#endif
};

// LED, PC13
#if defined(OPENTENS_USE_STM32_ARDUINO)
constexpr uint8_t      LED_PIN = PC13;
#else
constexpr gpio_stm32_t LED_PIN = {
	.port = GPIOC,
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	.mask = LL_GPIO_PIN_13,
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	.mask = GPIO13,
#elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.mask = 1UL << 13,
#endif
};
#endif


#if 0
// 3x3 matrix keypad: rows are inputs, columns are open-drain outputs.
#if defined(OPENTENS_USE_STM32_ARDUINO)
constexpr gpio_stm32_t MATRIX_KEYPAD_ROWS[] = {
	{GPIOA, 1U << 3, PA3}, {GPIOA, 1U << 4, PA4}, {GPIOA, 1U << 5, PA5}
};
constexpr gpio_stm32_t MATRIX_KEYPAD_COLUMNS[] = {
	{GPIOA, 1U << 2, PA2}, {GPIOA, 1U << 1, PA1}, {GPIOA, 1U << 0, PA0}
};
#else
constexpr gpio_stm32_t MATRIX_KEYPAD_ROWS[] = {
	{GPIOA, 1U << 3}, {GPIOA, 1U << 4}, {GPIOA, 1U << 5}
};
constexpr gpio_stm32_t MATRIX_KEYPAD_COLUMNS[] = {
	{GPIOA, 1U << 2}, {GPIOA, 1U << 1}, {GPIOA, 1U << 0}
};
#endif
#endif
