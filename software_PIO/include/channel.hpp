#pragma once

// 硬件引脚分配
#if defined(OPENTENS_USE_ESP32_IDF)
  #include <string>
  #include <vector>
  #include <freertos/FreeRTOS.h>
  #include <freertos/semphr.h>
  #include <driver/gpio.h>
  #include <driver/ledc.h>
  #include <driver/gptimer.h>
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
  #include <string>
  #include <vector>
  #include <Arduino.h>
  #include <freertos/semphr.h>
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
  #include <stm32f1xx_ll_gpio.h>
  #include "stm32_cube_ll.hpp"
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
  #include <libopencm3/cm3/cortex.h>
  #include <libopencm3/stm32/gpio.h>
  #include <libopencm3/stm32/timer.h>
#elif defined(OPENTENS_USE_STM32_CMSIS)
  #include <stm32f1xx.h>
#elif defined(OPENTENS_USE_STM32_ARDUINO)
  #include <Arduino.h>
  #include <HardwareTimer.h>
  #include <stm32f1xx_ll_gpio.h>
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
  #include <hal.h>
#elif defined(OPENTENS_USE_HC32_DDL)
  #include <stdint.h>
  #include <stddef.h>
  #include <ddl.h>
  #include <gpio.h>
#elif defined(__TINYC__)
  #include <stddef.h>
  #include <stdint.h>
  #ifndef __cplusplus
    #include <stdbool.h>
    #define nullptr NULL
    #define constexpr static const
  #endif
#else
  #error "Unsupported framework"
#endif


typedef struct {
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	GPIO_TypeDef  *port;
	uint32_t       mask;
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	uint32_t       port;
	uint16_t       mask;
#elif defined(OPENTENS_USE_STM32_CMSIS)
	GPIO_TypeDef  *port;
	uint8_t        pos;
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	ioportid_t     port;
	iopadid_t      pos;
#elif defined(OPENTENS_USE_HC32_DDL)
	en_gpio_port_t port;
	en_gpio_pin_t  pos;
#endif
} GpioPortPin_t;


#if defined(ARDUINO_LOLIN_C3_MINI)
  // ESP32-C3 (RISC-V架构)
  #include "cfg_esp32c3.hpp"
#elif defined(ARDUINO_LOLIN32_LITE)
  // ESP32 (Xtensa架构)
  #include "cfg_esp32.hpp"
#elif defined(ARDUINO_BLUEPILL_F103C6)
  // STM32F103C6T6 (ARM架构)
  #include "cfg_stm32.hpp"
#elif defined(HC32L13xKxxx)
  // HC32L136K8TA (ARM架构)
  #include "cfg_hc32.hpp"
#elif defined(__TINYC__)
  // Tiny C Compiler in Windows (x86_64架构)
#else
  #error "Unsupported board"
#endif

#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
  #define ENTER_CRITICAL_LOCK(mux)   portENTER_CRITICAL_ISR(&(mux))
  #define EXIT_CRITICAL_LOCK(mux)    portEXIT_CRITICAL_ISR(&(mux))
  #define ENTER_CRITICAL_NORMAL(mux) portENTER_CRITICAL(&(mux))
  #define EXIT_CRITICAL_NORMAL(mux)  portEXIT_CRITICAL(&(mux))
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
  #define ENTER_CRITICAL_LOCK(mux)   cm_disable_interrupts()
  #define EXIT_CRITICAL_LOCK(mux)    cm_enable_interrupts()
  #define ENTER_CRITICAL_NORMAL(mux) cm_disable_interrupts()
  #define EXIT_CRITICAL_NORMAL(mux)  cm_enable_interrupts()
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
  #define ENTER_CRITICAL_LOCK(mux) osalSysLockFromISR()
  #define EXIT_CRITICAL_LOCK(mux) osalSysUnlockFromISR()
  #define ENTER_CRITICAL_NORMAL(mux) osalSysLock()
  #define EXIT_CRITICAL_NORMAL(mux) osalSysUnlock()
#else
  #define ENTER_CRITICAL_LOCK(mux)   __disable_irq()
  #define EXIT_CRITICAL_LOCK(mux)    __enable_irq()
  #define ENTER_CRITICAL_NORMAL(mux) __disable_irq()
  #define EXIT_CRITICAL_NORMAL(mux)  __enable_irq()
#endif
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
#else
  #define IRAM_ATTR
#endif

#define WAVEFORM_MAX_SECTION_COUNT 10U
// 加速揉搓.pulse
#define WAVEFORM_MAX_PULSE_COUNT   700U
#define WAVEFORM_MAX_STRING_LENGTH 6144U

#if !defined(__TINYC__)
// PWM 载波频率 25kHz
constexpr uint32_t BOOST_PWM_FREQ = 25000U;
// 8 位分辨率 (0~255)
  #if defined(OPENTENS_USE_ESP32_IDF)
constexpr ledc_timer_bit_t BOOST_PWM_RESOLUTION = LEDC_TIMER_8_BIT;
  #else
constexpr uint8_t          BOOST_PWM_RESOLUTION = 8U;
  #endif
#endif

typedef enum
{
	PHASE_POS_PULSE,   // 正向脉冲 (IN1=1, IN2=0)
	PHASE_INTER_GAP,   // 相间去极化延迟 (IN1=0, IN2=0)
	PHASE_NEG_PULSE,   // 反向脉冲 (IN1=0, IN2=1)
	PHASE_REST_CYCLE,  // 脉冲周期空闲等待 (IN1=0, IN2=0)
	PHASE_SLEEP_START, // 整轮小节完成后的单次大休眠阶段 (IN1=0, IN2=0, PWM=0)
	PHASE_SLEEP_END,   // 休眠结束唤醒阶段 (恢复PWM并瞬时fall-through进正向脉冲)
} PulsePhase_t;

typedef struct {
	uint16_t width_us; // 脉冲宽度: 1.5us * intensity
} Pulse_t;

typedef struct {
	const Pulse_t *pulses;    // 脉冲元列表，动态或静态指向 pulses_pool
	uint32_t section_time_ms; // 小节目标总时长 (ms)
	uint32_t unit_time_ms;    // 单组脉冲元时长 (ms)
	uint16_t period_start_ms; // 起始周期 (ms)
	uint16_t period_end_ms;   // 终止周期 (ms)
	uint16_t unit_count;      // 小节内脉冲元的循环轮数 (向上取整)
	uint16_t pulse_count;     // 每组脉冲元内的脉冲个数
	uint8_t  frequency_mode;  // 频率模式
} Section_t;

typedef struct {
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO) || defined(__TINYC__)
	Section_t sections[WAVEFORM_MAX_SECTION_COUNT];  // 小节列表
	Pulse_t   pulses_pool[WAVEFORM_MAX_PULSE_COUNT]; // 统一的扁平化脉冲数组
#else
	const Section_t *sections;
#endif
	uint8_t pulse_section_pause_time; // 休息时长
	uint8_t speed_factor;             // 播放速度因子
	uint8_t frequency_balance;        // 通道平衡参数
	uint8_t section_count;            // 实际有效小节数量
} Waveform_t;

typedef struct Channel {
#if defined(OPENTENS_USE_ESP32_IDF)
	gptimer_handle_t timer;
	portMUX_TYPE     timer_mutex;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	hw_timer_t      *timer;
	portMUX_TYPE     timer_mutex;
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	HardwareTimer   *timer;
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	GPTDriver       *timer;
	GPTConfig        timer_config;
#endif
	const Waveform_t *waveform;
	struct Channel   *mirror;

	volatile uint32_t       section_elapsed_ms; // 实时累加当前小节已经播放的绝对物理时长 (ms)
	volatile PulsePhase_t   pulse_phase;       // 状态机枚举 (4B, 需放 4B 组消除对齐 padding)
	volatile uint16_t       pulse_period_ms;    // 当前脉冲总周期 (ms)
	volatile uint16_t       pos_pulse_width_us; // 正向脉冲宽度 (us)
	volatile uint16_t       neg_pulse_width_us; // 反向脉冲宽度 (us)
	volatile uint8_t        global_intensity;   // 全局输出刺激强度 (0~100%)
	volatile uint8_t        section_index;      // 当前正在执行的小节索引
	volatile uint8_t        waveform_round;     // 完成次数，用来切换列表
	volatile bool           running;            // 通道输出使能开关
	volatile bool           random;             // 随机切换列表开关

#if defined(OPENTENS_USE_ESP32_IDF)
	gpio_num_t     pin_boost;  // boost PWM引脚
	ledc_channel_t ledc_boost; // boost PWM通道
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	uint8_t        pin_boost;
	uint8_t        ledc_boost;
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	uint32_t       ledc_boost;
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	GpioPortPin_t  pin_boost;
	tim_oc_id      ledc_boost;
#elif defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	GpioPortPin_t  pin_boost;
	uint32_t       ledc_boost;
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	uint8_t        pin_boost;
#elif defined(OPENTENS_USE_HC32_DDL)
	GpioPortPin_t  pin_boost;
#endif
#if defined(OPENTENS_USE_ESP32_IDF)
	gpio_num_t    pin_in1; // H桥正向驱动引脚
	gpio_num_t    pin_in2; // H桥反向驱动引脚
#elif defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO)
	uint8_t       pin_in1;
	uint8_t       pin_in2;
#elif !defined(__TINYC__)
	GpioPortPin_t pin_in1;
	GpioPortPin_t pin_in2;
#endif

#if defined(OPENTENS_USE_ESP32_IDF)
	std::string raw_waveform;
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	String      raw_waveform; // 网页端波形配置镜像字符串
#endif
} Channel_t;


#if defined(OPENTENS_USE_ESP32_IDF)
inline __attribute__((always_inline)) void IRAM_ATTR updatePinOutput(const gpio_num_t pin, const bool high) {
	gpio_set_level(pin, high ? 1 : 0);
}
#elif defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO)
inline __attribute__((always_inline)) void IRAM_ATTR updatePinOutput(const uint8_t pin, const bool high) {
	digitalWrite(pin, high ? HIGH : LOW);
}
#elif !defined(__TINYC__)
inline __attribute__((always_inline)) void updatePinOutput(const GpioPortPin_t pin, const bool high) {
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	if (high) {
		LL_GPIO_SetOutputPin(pin.port, pin.mask);
	} else {
		LL_GPIO_ResetOutputPin(pin.port, pin.mask);
	}
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	if (high) {
		gpio_set(pin.port, pin.mask);
	} else {
		gpio_clear(pin.port, pin.mask);
	}
  #elif defined(OPENTENS_USE_STM32_CMSIS)
	if (high) {
		WRITE_REG(pin.port->BSRR, (1U << pin.pos));
	} else {
		WRITE_REG(pin.port->BRR, (1U << pin.pos));
	}
  #elif defined(OPENTENS_USE_STM32_CHIBIOS)
	if (high) {
		palSetPad(pin.port, pin.pos);
	} else {
		palClearPad(pin.port, pin.pos);
	}
  #elif defined(OPENTENS_USE_HC32_DDL)
	if (high) {
		Gpio_SetIO(pin.port, pin.pos);
	} else {
		Gpio_ClrIO(pin.port, pin.pos);
	}
  #endif
}
#endif


extern Channel_t channel_A;
extern Channel_t channel_B;

#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
extern void onTimerChA(void);
extern void onTimerChB(void);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
extern void onTimerChA(void);
#endif

extern void setupTimer(Channel_t *channel, void (*userFunc)(void));
extern void setupGPIO(Channel_t *channel);

#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
extern bool handleStart(Channel_t *channel, const char *input_waveform);
#else
extern bool handleStart(Channel_t *channel, const Waveform_t *input_waveform);
#endif
extern bool handleStop(Channel_t *channel);
extern bool handleResume(Channel_t *channel);
extern void handleIntensity(Channel_t *channel, bool up);
extern bool handleMirror(bool enable);

extern bool handleRandomPlay(Channel_t *channel, bool enable);
extern void randomPlayLoop(Channel_t *channel);
extern const Waveform_t *randomizeWaveform(void);

#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
extern Waveform_t waveform_x;
extern SemaphoreHandle_t waveform_mutex;
extern bool parseWaveform(Waveform_t *target, const char *source);
extern Channel_t *getChannelByKey(const char *key_id);
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
extern void setupSTM32(void);
extern void loopSTM32(void);
#elif defined(OPENTENS_USE_STM32_CMSIS)
extern void CmsisGpioSetMode(GpioPortPin_t pin, uint8_t cnf, uint8_t mode);
#endif
