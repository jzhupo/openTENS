#pragma once

// 通道A boost PWM
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t BOOST_A_PIN = GPIO_NUM_7;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    BOOST_A_PIN = 7;
#endif

// 通道A H桥正向
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t IN1_A_PIN = GPIO_NUM_6; 
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    IN1_A_PIN = 6;
#endif

// 通道A H桥反向
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t IN2_A_PIN = GPIO_NUM_5;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    IN2_A_PIN = 5;
#endif


// 通道B boost PWM
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t BOOST_B_PIN = GPIO_NUM_3;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    BOOST_B_PIN = 3;
#endif

// 通道B H桥正向
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t IN1_B_PIN = GPIO_NUM_1;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    IN1_B_PIN = 1;
#endif

// 通道B H桥反向
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t IN2_B_PIN = GPIO_NUM_0;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    IN2_B_PIN = 0;
#endif


// 板载LED
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t LED_PIN = GPIO_NUM_8;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    LED_PIN = 8;
#endif
