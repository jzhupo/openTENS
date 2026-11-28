#pragma once

// 通道A boost PWM
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t BOOST_A_PIN = GPIO_NUM_32;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    BOOST_A_PIN = 32;
#endif

// 通道A H桥正向
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t IN1_A_PIN = GPIO_NUM_33; 
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    IN1_A_PIN = 33;
#endif

// 通道A H桥反向
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t IN2_A_PIN = GPIO_NUM_25;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    IN2_A_PIN = 25;
#endif


// 通道B boost PWM
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t BOOST_B_PIN = GPIO_NUM_26;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    BOOST_B_PIN = 26;
#endif

// 通道B H桥正向
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t IN1_B_PIN = GPIO_NUM_27;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    IN1_B_PIN = 27;
#endif

// 通道B H桥反向
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t IN2_B_PIN = GPIO_NUM_14;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    IN2_B_PIN = 14;
#endif


// 板载LED
#if defined(OPENTENS_USE_ESP32_IDF)
constexpr gpio_num_t LED_PIN = GPIO_NUM_22;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
constexpr uint8_t    LED_PIN = 22;
#endif
