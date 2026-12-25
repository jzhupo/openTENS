#include <string.h>
#if defined(OPENTENS_USE_ESP32_IDF)
  #include <esp_rom_sys.h>
  #include <esp_random.h>
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
  #include <libopencm3/stm32/rcc.h>
  #include <libopencm3/cm3/nvic.h>
#elif defined(OPENTENS_USE_HC32_DDL)
  #include <bt.h>
  #include <adt.h>
  #include <gpio.h>
#endif

#include "channel.hpp"
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
  #include "dg_lab.hpp"
#endif


#if 1
constexpr uint32_t BOOST_PWM_MAX_DUTY = 128U; // 8 位 PWM 最大占空比 50%
#else
constexpr uint32_t BOOST_PWM_MAX_DUTY = (70U * 255U) / 100U; // 8 位 PWM 最大占空比 70%
#endif

constexpr uint16_t INTER_GAP_WIDTH_US = 350U; // 正负脉冲相间延迟固定为 350us
constexpr uint16_t MIN_REST_CYCLE_US  = 350U; // 周期末尾最小保护空闲时间为 350us

constexpr uint8_t RANDOM_PLAY_ROUNDS = 2U;


// 实例化通道A
Channel_t channel_A = {
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.timer = nullptr,
#endif
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	.timer_mutex = portMUX_INITIALIZER_UNLOCKED,
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	.timer_config = {},
#endif
	.waveform = nullptr,
	.mirror = nullptr,
	.section_elapsed_ms = 0U,
	.pulse_phase = PHASE_POS_PULSE,
	.pulse_period_ms = 0U,
	.pos_pulse_width_us = 0U,
	.neg_pulse_width_us = 0U,
	.global_intensity = 10U,
	.section_index = 0U,
	.waveform_round = 0U,
	.running = false,
	.random = false,
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	.pin_boost = BOOST_A_PIN,
	.ledc_boost = LEDC_CHANNEL_0,
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	.ledc_boost = BOOST_A_CHANNEL,
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.pin_boost = BOOST_A_PIN,
	.ledc_boost = BOOST_A_CHANNEL,
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	.pin_boost = BOOST_A_PIN,
#elif defined(OPENTENS_USE_HC32_DDL)
	.pin_boost = BOOST_A_PIN,
#endif
	.pin_in1 = IN1_A_PIN,
	.pin_in2 = IN2_A_PIN,
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	.raw_waveform = "",
#endif
};

// 实例化通道B
Channel_t channel_B = {
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.timer = nullptr,
#endif
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	.timer_mutex = portMUX_INITIALIZER_UNLOCKED,
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	.timer_config = {},
#endif
	.waveform = nullptr,
	.mirror = nullptr,
	.section_elapsed_ms = 0U,
	.pulse_phase = PHASE_POS_PULSE,
	.pulse_period_ms = 0U,
	.pos_pulse_width_us = 0U,
	.neg_pulse_width_us = 0U,
	.global_intensity = 10U,
	.section_index = 0U,
	.waveform_round = 0U,
	.running = false,
	.random = false,
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	.pin_boost = BOOST_B_PIN,
	.ledc_boost = LEDC_CHANNEL_1,
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	.ledc_boost = BOOST_B_CHANNEL,
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS) || defined(OPENTENS_USE_STM32_CHIBIOS)
	.pin_boost = BOOST_B_PIN,
	.ledc_boost = BOOST_B_CHANNEL,
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	.pin_boost = BOOST_B_PIN,
#elif defined(OPENTENS_USE_HC32_DDL)
	.pin_boost = BOOST_B_PIN,
#endif
	.pin_in1 = IN1_B_PIN,
	.pin_in2 = IN2_B_PIN,
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	.raw_waveform = "",
#endif
};

#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
SemaphoreHandle_t waveform_mutex = nullptr;
Waveform_t waveform_a = {};
Waveform_t waveform_b = {};
Waveform_t waveform_x = {};
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
static const PWMConfig pwm_config = {
	.frequency = 3600000U,
	.period = 144U,
	.callback = nullptr,
	.channels = {
		{
			.mode = PWM_OUTPUT_ACTIVE_HIGH,
			.callback = nullptr,
		},
		{
			.mode = PWM_OUTPUT_DISABLED,
			.callback = nullptr,
		},
		{
			.mode = PWM_OUTPUT_DISABLED,
			.callback = nullptr,
		},
		{
			.mode = PWM_OUTPUT_ACTIVE_HIGH,
			.callback = nullptr,
		},
	},
	.cr2 = 0,
	.bdtr = 0,
	.dier = 0,
};
#elif defined(OPENTENS_USE_STM32_ARDUINO)
static HardwareTimer tim2_instance(TIM2);
#endif

// Called inside the channel critical section; ESP32 callers also hold waveform_mutex.
static void updateChannelWaveform(Channel_t *channel, const Waveform_t *waveform) {
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	Waveform_t *target = (channel == &channel_A) ? &waveform_a : &waveform_b;
	*target = *waveform;
	for (size_t i = 0U; i < target->section_count; ++i) {
		target->sections[i].pulses = target->pulses_pool + (waveform->sections[i].pulses - waveform->pulses_pool);
	}
	channel->waveform = target;
#else
	channel->waveform = waveform;
#endif
	channel->section_index = 0U;
	channel->section_elapsed_ms = 0U;
	channel->waveform_round = 0U;
	channel->pulse_phase = PHASE_POS_PULSE;
}

static void IRAM_ATTR updatePulsePeriod(Channel_t *channel) {
	// 有效性检查放在 parseWaveform
	const Section_t *section_data = &channel->waveform->sections[channel->section_index];
	const uint32_t section_elapsed_ms = channel->section_elapsed_ms;
	uint16_t unit_index = static_cast<uint16_t>(section_elapsed_ms / section_data->unit_time_ms);
	if (unit_index >= section_data->unit_count) {
		unit_index = section_data->unit_count - 1U;
	}

	// unit_elapsed_ms ÷ unit_time_ms = pulse_index ÷ pulse_count
	const uint32_t unit_elapsed_ms = section_elapsed_ms % section_data->unit_time_ms;
	uint16_t pulse_index = static_cast<uint16_t>(
		(unit_elapsed_ms * section_data->pulse_count) / section_data->unit_time_ms);
	if (pulse_index >= section_data->pulse_count) {
		pulse_index = section_data->pulse_count - 1U;
	}

	channel->pos_pulse_width_us = section_data->pulses[pulse_index].width_us;
	channel->neg_pulse_width_us = channel->pos_pulse_width_us;

	// 插值计算
	int16_t period_delta = 0;
	const int32_t period_diff = static_cast<int32_t>(section_data->period_end_ms)
		- static_cast<int32_t>(section_data->period_start_ms);

	if (period_diff == 0) {
	} else if (section_data->frequency_mode == 2U) {
		// 节内渐变
		period_delta = static_cast<int16_t>(period_diff
			* static_cast<int32_t>(section_elapsed_ms)
			/ static_cast<int32_t>(section_data->section_time_ms));
	} else if (section_data->frequency_mode == 3U) {
		// 元内渐变
		period_delta = static_cast<int16_t>(period_diff
			* static_cast<int32_t>(unit_elapsed_ms)
			/ static_cast<int32_t>(section_data->unit_time_ms));
	} else if (section_data->frequency_mode == 4U) {
		// 元间渐变
		if (section_data->unit_count > 1U) {
			period_delta = static_cast<int16_t>(period_diff
				* static_cast<int32_t>(unit_index)
				/ static_cast<int32_t>(section_data->unit_count - 1U));
		}
	}

	const int16_t base_period_ms = section_data->period_start_ms + period_delta;
	if (channel->waveform->speed_factor == 0U || channel->waveform->speed_factor == 1U) {
		channel->pulse_period_ms = base_period_ms;
	} else {
		channel->pulse_period_ms = base_period_ms / channel->waveform->speed_factor;
	}
	const uint32_t total_active_pulse_us = channel->pos_pulse_width_us
		+ INTER_GAP_WIDTH_US + channel->neg_pulse_width_us + MIN_REST_CYCLE_US;
	const uint16_t min_period_ms = static_cast<uint16_t>((total_active_pulse_us + 999UL) / 1000UL);
	if (channel->pulse_period_ms < min_period_ms) {
		channel->pulse_period_ms = min_period_ms;
	}
}

static bool IRAM_ATTR updatePulseCounter(Channel_t *channel) {
	const uint32_t this_section_time_ms = channel->waveform->sections[channel->section_index].section_time_ms;
	channel->section_elapsed_ms = channel->section_elapsed_ms + channel->pulse_period_ms;

	if (channel->section_elapsed_ms < this_section_time_ms) {
		return false;
	}
	// 达到或超过该小节总时间，无缝切入下一小节
	channel->section_elapsed_ms -= this_section_time_ms;
	channel->section_index = channel->section_index + 1U;
	if (channel->section_index >= channel->waveform->section_count) {
		channel->section_index = 0U;
		if (channel->waveform_round < UINT8_MAX) {
			channel->waveform_round = channel->waveform_round + 1U;
		}
	}
	const uint32_t next_section_time_ms = channel->waveform->sections[channel->section_index].section_time_ms;
	// 从长小节切到短小节，或异常 frequency_A/B
	if (channel->section_elapsed_ms >= next_section_time_ms) {
		channel->section_elapsed_ms %= next_section_time_ms;
	}

	// 整轮波形是否结束
	return (channel->section_index == 0U);
}


// GPIO控制
static inline __attribute__((always_inline)) void IRAM_ATTR updatePinBridge(Channel_t *channel, bool pin1, bool pin2) {
	if (channel == nullptr) {
		return;
	}
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO)
#else
	if ((channel->pin_in1.port == channel->pin_in2.port) && !pin1 && !pin2) {
#if defined(OPENTENS_USE_STM32_CUBE_LL)
		LL_GPIO_ResetOutputPin(channel->pin_in1.port, channel->pin_in1.mask | channel->pin_in2.mask);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
		gpio_clear(channel->pin_in1.port, channel->pin_in1.mask | channel->pin_in2.mask);
#elif defined(OPENTENS_USE_STM32_CMSIS)
		WRITE_REG(channel->pin_in1.port->BRR, (1U << channel->pin_in1.pos) | (1U << channel->pin_in2.pos));
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
		palClearPort(channel->pin_in1.port, PAL_PORT_BIT(channel->pin_in1.pos) | PAL_PORT_BIT(channel->pin_in2.pos));
#elif defined(OPENTENS_USE_HC32_DDL)
		Gpio_ClrPort(channel->pin_in1.port, (1U << channel->pin_in1.pos) | (1U << channel->pin_in2.pos));
#endif
	} else
#endif
	{
		if (!pin1) {
			updatePinOutput(channel->pin_in1, false);
		}
		if (!pin2) {
			updatePinOutput(channel->pin_in2, false);
		}
		if (pin1) {
			updatePinOutput(channel->pin_in1, true);
		}
		if (pin2) {
			updatePinOutput(channel->pin_in2, true);
		}
	}
}

static void IRAM_ATTR updatePinBoost(Channel_t *channel, bool enable) {
	if (channel == nullptr) {
		return;
	}
	uint32_t final_duty = 0U;
	if (enable && channel->running) {
		if (channel->global_intensity >= 100U) {
			final_duty = BOOST_PWM_MAX_DUTY;
		} else if (channel->global_intensity > 0U) {
#if 1
			final_duty = BOOST_PWM_MAX_DUTY + channel->global_intensity - 100U;
#else
			// 二次衰减法，让每一档 out (1~178) 的增加幅度，随着in (1~100) 的升高而减小，
			// 并且还要确保每一档都有物理变化。
			// 理想 out = 178 - 1.01 * (100 - in) - 0.007878 * (100 - in)^2
			// 近似 out = 178 - (100 - in) - (100 - in)^2 / 128
			const uint32_t diff1 = 100U - channel->global_intensity;
			const uint32_t diff2 = (diff1 * diff1) >> 7;
			final_duty = BOOST_PWM_MAX_DUTY - diff1 - diff2;
#endif
		}
	}
#if defined(OPENTENS_USE_ESP32_IDF)
	ledc_set_duty(LEDC_LOW_SPEED_MODE, channel->ledc_boost, final_duty);
	ledc_update_duty(LEDC_LOW_SPEED_MODE, channel->ledc_boost);
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	ledcWriteChannel(channel->ledc_boost, final_duty);
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	if (channel->ledc_boost == LL_TIM_CHANNEL_CH1) {
		LL_TIM_OC_SetCompareCH1(TIM3, (final_duty * 144U) >> 8);
	} else if (channel->ledc_boost == LL_TIM_CHANNEL_CH2) {
		LL_TIM_OC_SetCompareCH2(TIM3, (final_duty * 144U) >> 8);
	} else if (channel->ledc_boost == LL_TIM_CHANNEL_CH3) {
		LL_TIM_OC_SetCompareCH3(TIM3, (final_duty * 144U) >> 8);
	} else if (channel->ledc_boost == LL_TIM_CHANNEL_CH4) {
		LL_TIM_OC_SetCompareCH4(TIM3, (final_duty * 144U) >> 8);
	}
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	timer_set_oc_value(TIM3, channel->ledc_boost, (final_duty * 144U) >> 8);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	if (channel->ledc_boost == 1) {
		WRITE_REG(TIM3->CCR1, (final_duty * 144U) >> 8);
	} else if (channel->ledc_boost == 2) {
		WRITE_REG(TIM3->CCR2, (final_duty * 144U) >> 8);
	} else if (channel->ledc_boost == 3) {
		WRITE_REG(TIM3->CCR3, (final_duty * 144U) >> 8);
	} else if (channel->ledc_boost == 4) {
		WRITE_REG(TIM3->CCR4, (final_duty * 144U) >> 8);
	}
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	analogWrite(channel->pin_boost, final_duty);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	pwmEnableChannelI(&PWMD3, channel->ledc_boost - 1U, (final_duty * 144U) >> 8);
#elif defined(OPENTENS_USE_HC32_DDL)
	if (channel == &channel_B) {
		Bt_M23_CCR_Set(TIM1, BtCCR0B, static_cast<uint16_t>((final_duty * 480U) >> 8));
	} else {
		Bt_M23_CCR_Set(TIM1, BtCCR0A, static_cast<uint16_t>((final_duty * 480U) >> 8));
	}
#endif
}


// 硬件定时器
static void IRAM_ATTR updateTimerPeriod(Channel_t *channel, uint64_t period_us) {
	if (period_us == 0ULL) {
		period_us = 1ULL;
	}
#if defined(OPENTENS_USE_ESP32_IDF)
	gptimer_alarm_config_t alarm_cfg = {};
	alarm_cfg.alarm_count = period_us;
	alarm_cfg.reload_count = 0;
	alarm_cfg.flags.auto_reload_on_alarm = true;
	gptimer_set_raw_count(channel->timer, 0);
	gptimer_set_alarm_action(channel->timer, &alarm_cfg);
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	timerWrite(channel->timer, 0);
	timerAlarm(channel->timer, period_us, true, 0);
#elif defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS)
	// TIM2 时钟为 72MHz，PSC 和 ARR 都是 16 位。
	const uint64_t timer_cycles = period_us * 72ULL;
	// 选择能容纳目标周期的最小分频系数。
	const uint32_t divider = static_cast<uint32_t>((timer_cycles + (1ULL << 16) - 1ULL) >> 16);
	// 向上取整，避免实际等待短于目标等待。
	const uint32_t ticks = static_cast<uint32_t>((timer_cycles + divider - 1ULL) / divider);
	const uint32_t prescaler = divider - 1U;
	const uint32_t reload = ticks - 1U;
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_TIM_SetPrescaler(TIM2, prescaler);
	LL_TIM_SetAutoReload(TIM2, reload);
  #elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	timer_set_prescaler(TIM2, prescaler);
	timer_set_period(TIM2, reload);
  #elif defined(OPENTENS_USE_STM32_CMSIS)
	WRITE_REG(TIM2->PSC, prescaler);
	WRITE_REG(TIM2->ARR, reload);
  #endif
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	channel->timer->setOverflow(static_cast<uint32_t>(period_us), MICROSEC_FORMAT);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	// 调用者必须持有 OSAL 锁。当前波形等待范围为 1us～2.6s。
	// TIM2 的 16 位 ARR 最多支持 65536 次计数；GPT 的整数 frequency
	// 必须整除定时器时钟，因此选择能容纳等待且整除时钟的最小分频系数。
	const uint32_t clock_hz = channel->timer->clock;
	const uint64_t timer_cycles = period_us * clock_hz / 1000000ULL;
	uint32_t divider = static_cast<uint32_t>((timer_cycles + (1ULL << 16) - 1ULL) >> 16);
	while (clock_hz % divider != 0U) {
		divider++;
	}
	const gptfreq_t frequency = clock_hz / divider;
	const gptcnt_t ticks = (gptcnt_t)((timer_cycles + divider - 1ULL) / divider);

	if (channel->timer->state != GPT_READY) {
		gptStopTimerI(channel->timer);
	}
	if (channel->timer_config.frequency != frequency) {
		channel->timer_config.frequency = frequency;
		// 停止计时后驱动为 GPT_READY。gptStart() 会自行加锁，不能在
		// 当前中断/锁内调用；使用本项目 STM32 GPT 底层接口重配频率。
		gpt_lld_start(channel->timer);
	}
	// 向上取整后的等待只触发一次中断，不再分段续接。
	gptStartOneShotI(channel->timer, ticks);
#elif defined(OPENTENS_USE_HC32_DDL)
	en_adt_cnt_ckdiv_t divider;
	uint64_t ticks;
	if (period_us <= 1365ULL) {
		divider = AdtClkPClk0;
		ticks   = 48ULL * period_us;
	} else if (period_us <= 87381ULL) {
		divider = AdtClkPClk0Div64;
		ticks   = (48ULL * period_us + (1ULL << 6) - 1U) >> 6;
	} else {
		divider = AdtClkPClk0Div1024;
		ticks   = (48ULL * period_us + (1ULL << 10) - 1U) >> 10;
	}
	if (ticks > 65536ULL) {
		ticks = 65536ULL;
	}
	const uint16_t reload = ticks - 1U;
	M0P_ADTIM4->GCONR_f.CKDIV = static_cast<uint32_t>(divider);
	Adt_SetPeriod(M0P_ADTIM4, reload);
	Adt_ClearCount(M0P_ADTIM4);
#endif
	// 触发软件更新事件 (UG)，让新的 PSC 和 ARR 立即加载进硬件影子寄存器并清零计数器 CNT
	// 注意：UG 事件会置位 UIF 中断标志，必须在紧接着的一行立刻 ClearFlag，防止误触发中断！
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_TIM_GenerateEvent_UPDATE(TIM2);
	__DSB();
	LL_TIM_ClearFlag_UPDATE(TIM2);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	timer_generate_event(TIM2, TIM_EGR_UG);
	__asm__ volatile("dsb");
	timer_clear_flag(TIM2, TIM_SR_UIF);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	WRITE_REG(TIM2->EGR, TIM_EGR_UG);
	__DSB();
	WRITE_REG(TIM2->SR, ~TIM_SR_UIF);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	channel->timer->refresh();
	__DSB();
	__HAL_TIM_CLEAR_IT(channel->timer->getHandle(), TIM_IT_UPDATE);
#elif defined(OPENTENS_USE_HC32_DDL)
	Adt_ClearAllIrqFlag(M0P_ADTIM4);
	__DSB();
	NVIC_ClearPendingIRQ(ADTIM4_IRQn);
#endif
	static_cast<void>(channel);
}

static void IRAM_ATTR handleTimer(Channel_t *channel) {
	ENTER_CRITICAL_LOCK(channel->timer_mutex);

	if (!channel->running) {
		updatePinBridge(channel, false, false);
		updatePinBoost(channel, false);
		updatePinBridge(channel->mirror, false, false);
		updatePinBoost(channel->mirror, false);
		EXIT_CRITICAL_LOCK(channel->timer_mutex);
		return;
	}

	if (channel->random &&
		(channel->waveform_round >= RANDOM_PLAY_ROUNDS) &&
		(channel->pulse_phase == PHASE_POS_PULSE ||
		channel->pulse_phase == PHASE_SLEEP_END ||
		channel->pulse_phase == PHASE_REST_CYCLE)) {
		updatePinBridge(channel, false, false);
		updatePinBridge(channel->mirror, false, false);
		updatePinBoost(channel, false);
		updatePinBoost(channel->mirror, false);
		channel->pulse_phase = PHASE_REST_CYCLE;
		updateTimerPeriod(channel, 1000000ULL);
		EXIT_CRITICAL_LOCK(channel->timer_mutex);
		return;
	}

	switch (channel->pulse_phase) {
		case PHASE_SLEEP_END:
			updatePinBoost(channel, true);
			updatePinBoost(channel->mirror, true);
			[[fallthrough]];

		case PHASE_POS_PULSE:
			if (channel->pos_pulse_width_us > 0) {
				updatePinBridge(channel, true, false);
				updatePinBridge(channel->mirror, true, false);
				channel->pulse_phase = PHASE_INTER_GAP;
				updateTimerPeriod(channel, channel->pos_pulse_width_us);
				break;
			}
			[[fallthrough]];

		case PHASE_INTER_GAP:
			updatePinBridge(channel, false, false);
			updatePinBridge(channel->mirror, false, false);
			if (channel->neg_pulse_width_us > 0) {
				channel->pulse_phase = PHASE_NEG_PULSE;
			} else {
				channel->pulse_phase = PHASE_REST_CYCLE;
			}
			updateTimerPeriod(channel, INTER_GAP_WIDTH_US);
			break;

		case PHASE_NEG_PULSE:
			if (channel->neg_pulse_width_us > 0) {
				updatePinBridge(channel, false, true);
				updatePinBridge(channel->mirror, false, true);
				channel->pulse_phase = PHASE_REST_CYCLE;
				updateTimerPeriod(channel, channel->neg_pulse_width_us);
				break;
			}
			[[fallthrough]];

		case PHASE_REST_CYCLE:
			updatePinBridge(channel, false, false);
			updatePinBridge(channel->mirror, false, false);
			{
				const bool is_round_finished = updatePulseCounter(channel);
				if (is_round_finished && (channel->waveform->pulse_section_pause_time > 0)) {
					channel->pulse_phase = PHASE_SLEEP_START;
				} else {
					channel->pulse_phase = PHASE_POS_PULSE;
				}

				const uint64_t total_cycle_us = static_cast<uint64_t>(channel->pulse_period_ms) * 1000ULL;
				const uint64_t active_h_bridge_us = static_cast<uint64_t>(channel->pos_pulse_width_us)
					+ static_cast<uint64_t>(INTER_GAP_WIDTH_US) + static_cast<uint64_t>(channel->neg_pulse_width_us);

				uint64_t remaining_us = static_cast<uint64_t>(MIN_REST_CYCLE_US);
				if (total_cycle_us > active_h_bridge_us + MIN_REST_CYCLE_US) {
					remaining_us = total_cycle_us - active_h_bridge_us;
				}
				updatePulsePeriod(channel);
				updateTimerPeriod(channel, remaining_us);
			}
			break;

		case PHASE_SLEEP_START:
			updatePinBoost(channel, false);
			updatePinBoost(channel->mirror, false);
			channel->pulse_phase = PHASE_SLEEP_END;
			{
				const uint64_t sleep_us = static_cast<uint64_t>(
					channel->waveform->pulse_section_pause_time) * 100000ULL;
				updateTimerPeriod(channel, sleep_us);
			}
			break;

		default:
			break;
	}

	EXIT_CRITICAL_LOCK(channel->timer_mutex);
}


// 通道A 定时器中断入口
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO)
void IRAM_ATTR onTimerChA(void) {
	handleTimer(&channel_A);
}
#elif defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_CMSIS)
extern "C" void TIM2_IRQHandler(void) {
  #if defined(OPENTENS_USE_STM32_CUBE_LL)
	if (LL_TIM_IsActiveFlag_UPDATE(TIM2) != 0) {
		LL_TIM_ClearFlag_UPDATE(TIM2);
  #elif defined(OPENTENS_USE_STM32_CMSIS)
	if (READ_BIT(TIM2->SR, TIM_SR_UIF) != 0) {
		WRITE_REG(TIM2->SR, ~TIM_SR_UIF);
  #endif
		handleTimer(&channel_A);
	}
}
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
extern "C" void tim2_isr(void) {
	if (timer_get_flag(TIM2, TIM_SR_UIF)) {
		timer_clear_flag(TIM2, TIM_SR_UIF);
		handleTimer(&channel_A);
	}
}
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
static void onTimerChA(GPTDriver *timer) {
	handleTimer(&channel_A);
	static_cast<void>(timer);
}
#elif defined(OPENTENS_USE_HC32_DDL)
extern "C" void Tim4_IRQHandler(void) {
	if (Adt_GetIrqFlag(M0P_ADTIM4, AdtOVFIrq) == TRUE) {
		Adt_ClearAllIrqFlag(M0P_ADTIM4);
		handleTimer(&channel_A);
	}
}
#endif


// 通道B 定时器中断入口
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
void IRAM_ATTR onTimerChB(void) {
	handleTimer(&channel_B);
}
#endif


// 开启时钟
void initClock(void) {
#if defined(OPENTENS_USE_STM32_LIBOPENCM3)
	rcc_periph_clock_enable(RCC_GPIOA);
	rcc_periph_clock_enable(RCC_GPIOB);
	rcc_periph_clock_enable(RCC_GPIOC);
	rcc_periph_clock_enable(RCC_TIM2);
	rcc_periph_clock_enable(RCC_TIM3);
	__asm__ volatile("dsb");
#elif defined(OPENTENS_USE_STM32_CMSIS)
	SET_BIT(RCC->APB2ENR, RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN);
	SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM2EN | RCC_APB1ENR_TIM3EN);
	static_cast<void>(READ_REG(RCC->APB2ENR));
	static_cast<void>(READ_REG(RCC->APB1ENR));
#elif defined(OPENTENS_USE_HC32_DDL)
	Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
	Sysctrl_SetPeripheralGate(SysctrlPeripheralBaseTim, TRUE);
	Sysctrl_SetPeripheralGate(SysctrlPeripheralAdvTim, TRUE);
#endif
}

// LED
void initLedGpio(void) {
#if defined(OPENTENS_USE_ESP32_IDF)
	gpio_config_t led_conf = {};
	led_conf.pin_bit_mask = (1ULL << LED_PIN);
	led_conf.mode = GPIO_MODE_OUTPUT;
	ESP_ERROR_CHECK(gpio_config(&led_conf));
	gpio_set_level(LED_PIN, 1);
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	pinMode(LED_PIN, OUTPUT);
	digitalWrite(LED_PIN, HIGH);
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	// stm32_cube_ll.cpp MX_GPIO_Init() 已经处理
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	gpio_set(LED_PIN.port, LED_PIN.mask);
	gpio_set_mode(LED_PIN.port, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, LED_PIN.mask);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	// LED PC13 位于CRH，偏移20，CNF=00, MODE=10，2MHz通用推挽输出
	WRITE_REG(LED_PIN.port->BSRR, (1U << LED_PIN.pos));
	CmsisGpioSetMode(LED_PIN, 0b00, 0b10);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	pinMode(LED_PIN, OUTPUT);
	digitalWrite(LED_PIN, HIGH);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	palSetPad(LED_PIN.port, LED_PIN.pos);
	palSetPadMode(LED_PIN.port, LED_PIN.pos, PAL_MODE_OUTPUT_PUSHPULL);
#endif
}

// Boost PWM timer
void initBoostTimer(void) {
#if defined(OPENTENS_USE_ESP32_IDF)
	ledc_timer_config_t ledc_timer = {};
	ledc_timer.speed_mode = LEDC_LOW_SPEED_MODE;
	ledc_timer.duty_resolution = BOOST_PWM_RESOLUTION;
	ledc_timer.timer_num = LEDC_TIMER_0;
	ledc_timer.freq_hz = BOOST_PWM_FREQ;
	ledc_timer.clk_cfg = LEDC_AUTO_CLK;
	ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	// 不需要
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	// stm32_cubemx.cpp MX_TIM3_Init() 已经处理
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	// TIM3
	rcc_periph_reset_pulse(RST_TIM3);
	timer_set_mode(TIM3, TIM_CR1_CKD_CK_INT, TIM_CR1_CMS_EDGE, TIM_CR1_DIR_UP);
	timer_set_prescaler(TIM3, 19); // 72MHz ÷ (19 + 1) = 3.6MHz
	timer_set_period(TIM3, 143); // 3.6MHz ÷ (143 + 1) = 25kHz
#elif defined(OPENTENS_USE_STM32_CMSIS)
	// TIM3
	SET_BIT(RCC->APB1RSTR, RCC_APB1RSTR_TIM3RST);
	CLEAR_BIT(RCC->APB1RSTR, RCC_APB1RSTR_TIM3RST);
	CLEAR_BIT(TIM3->CR1, (TIM_CR1_CKD | TIM_CR1_CMS | TIM_CR1_DIR));
	WRITE_REG(TIM3->PSC, 19);
	WRITE_REG(TIM3->ARR, 143);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	pwmStart(&PWMD3, &pwm_config);
#elif defined(OPENTENS_USE_HC32_DDL)
	stc_bt_mode23_cfg_t tim1_cfg;
	DDL_ZERO_STRUCT(tim1_cfg);
	// TIM1 为模式 23 (锯齿波 PWM 模式)
	tim1_cfg.enWorkMode   = BtWorkMode2;
	tim1_cfg.enCT         = BtTimer;
	tim1_cfg.enPRS        = BtPCLKDiv4;
	tim1_cfg.enCntDir     = BtCntUp;
	tim1_cfg.enPWMTypeSel = BtIndependentPWM;
	tim1_cfg.enPWM2sSel   = BtSinglePointCmp;
	tim1_cfg.bOneShot     = FALSE;
	Bt_Mode23_Init(TIM1, &tim1_cfg);

	// 48 MHz / 4 / 480 = 25 kHz.
	Bt_M23_ARRSet(TIM1, 480U - 1U, TRUE);
	Bt_M23_CCR_Set(TIM1, BtCCR0A, 0U);
	Bt_M23_CCR_Set(TIM1, BtCCR0B, 0U);

	stc_bt_m23_compare_cfg_t tim1_cmp_cfg;
	DDL_ZERO_STRUCT(tim1_cmp_cfg);
	// 配置 TIM1 通道 CH0A 为 PWM1 模式正极性输出
	tim1_cmp_cfg.enCH0ACmpCtrl   = BtPWMMode1;
	tim1_cmp_cfg.enCH0APolarity  = BtPortPositive;
	tim1_cmp_cfg.bCh0ACmpBufEn   = TRUE;
	tim1_cmp_cfg.enCh0ACmpIntSel = BtCmpIntNone;
	tim1_cmp_cfg.enCH0BCmpCtrl   = BtPWMMode1;
	tim1_cmp_cfg.enCH0BPolarity  = BtPortPositive;
	tim1_cmp_cfg.bCH0BCmpBufEn   = TRUE;
	tim1_cmp_cfg.enCH0BCmpIntSel = BtCmpIntNone;
	Bt_M23_PortOutput_Cfg(TIM1, &tim1_cmp_cfg);

	// 使能 TIM1 PWM 主输出并启动计数
	Bt_M23_EnPWM_Output(TIM1, TRUE, FALSE);
	Bt_M23_Run(TIM1);
#endif
}

// H桥 GPIO
void initBridgeGpio(Channel_t *channel) {
	if (channel == nullptr) {
		return;
	}
#if defined(OPENTENS_USE_ESP32_IDF)
	gpio_config_t io_conf = {};
	io_conf.pin_bit_mask = (1ULL << channel->pin_in1) | (1ULL << channel->pin_in2);
	io_conf.mode         = GPIO_MODE_OUTPUT;
	io_conf.pull_up_en   = GPIO_PULLUP_DISABLE;
	io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
	io_conf.intr_type    = GPIO_INTR_DISABLE;
	ESP_ERROR_CHECK(gpio_config(&io_conf));
	updatePinBridge(channel, false, false);
#elif defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO)
	pinMode(channel->pin_in1, OUTPUT);
	pinMode(channel->pin_in2, OUTPUT);
	updatePinBridge(channel, false, false);
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	// stm32_cube_ll.cpp MX_GPIO_Init() 已经处理
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	updatePinBridge(channel, false, false);
	gpio_set_mode(channel->pin_in1.port, GPIO_MODE_OUTPUT_50_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, channel->pin_in1.mask);
	gpio_set_mode(channel->pin_in2.port, GPIO_MODE_OUTPUT_50_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, channel->pin_in2.mask);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	updatePinBridge(channel, false, false);
	// IN1_A: PB10, 50MHz push-pull output
	CmsisGpioSetMode(channel->pin_in1, 0b00, 0b11);
	// IN2_A: PB11, 50MHz push-pull output
	CmsisGpioSetMode(channel->pin_in2, 0b00, 0b11);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	updatePinBridge(channel, false, false);
	palSetPadMode(channel->pin_in1.port, channel->pin_in1.pos, PAL_MODE_OUTPUT_PUSHPULL);
	palSetPadMode(channel->pin_in2.port, channel->pin_in2.pos, PAL_MODE_OUTPUT_PUSHPULL);
#elif defined(OPENTENS_USE_HC32_DDL)
	stc_gpio_cfg_t cfg;
	DDL_ZERO_STRUCT(cfg);
	cfg.enDir = GpioDirOut;
	cfg.enDrv = GpioDrvH;
	cfg.enOD  = GpioOdDisable;
	Gpio_Init(channel->pin_in1.port, channel->pin_in1.pos, &cfg);
	Gpio_Init(channel->pin_in2.port, channel->pin_in2.pos, &cfg);
	updatePinBridge(channel, false, false);
#endif
}

// boost PWM GPIO
void initBoostGpio(Channel_t *channel) {
	if (channel == nullptr) {
		return;
	}
#if defined(OPENTENS_USE_ESP32_IDF)
	ledc_channel_config_t ledc_channel = {};
	ledc_channel.gpio_num   = channel->pin_boost;
	ledc_channel.speed_mode = LEDC_LOW_SPEED_MODE;
	ledc_channel.channel    = channel->ledc_boost;
	ledc_channel.timer_sel  = LEDC_TIMER_0;
	ledc_channel.duty       = 0;
	ledc_channel.hpoint     = 0;
	ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	ledcAttachChannel(channel->pin_boost, BOOST_PWM_FREQ, BOOST_PWM_RESOLUTION, channel->ledc_boost);
	ledcWriteChannel(channel->ledc_boost, 0);
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_TIM_CC_EnableChannel(TIM3, channel->ledc_boost);
	LL_TIM_EnableCounter(TIM3);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	// PWM: A = PB1 / TIM3_CH4, B = PA6 / TIM3_CH1
	// 占空比 0
	timer_set_oc_value(TIM3, channel->ledc_boost, 0);
	timer_set_oc_mode(TIM3, channel->ledc_boost, TIM_OCM_PWM1);
	timer_enable_oc_preload(TIM3, channel->ledc_boost);
	// 50MHz复用推挽输出
	gpio_set_mode(channel->pin_boost.port, GPIO_MODE_OUTPUT_50_MHZ,
		GPIO_CNF_OUTPUT_ALTFN_PUSHPULL, channel->pin_boost.mask);
	timer_enable_oc_output(TIM3, channel->ledc_boost);
	timer_enable_break_main_output(TIM3);
	timer_enable_counter(TIM3);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	// PWM: A = PB1 / TIM3_CH4, B = PA6 / TIM3_CH1
	// 占空比 0
	if (channel->ledc_boost == 1) {
		WRITE_REG(TIM3->CCR1, 0);
		MODIFY_REG(TIM3->CCMR1, TIM_CCMR1_CC1S | TIM_CCMR1_OC1M,
			TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE);
	} else if (channel->ledc_boost == 2) {
		WRITE_REG(TIM3->CCR2, 0);
		MODIFY_REG(TIM3->CCMR1, TIM_CCMR1_CC2S | TIM_CCMR1_OC2M,
			TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2PE);
	} else if (channel->ledc_boost == 3) {
		WRITE_REG(TIM3->CCR3, 0);
		MODIFY_REG(TIM3->CCMR2, TIM_CCMR2_CC3S | TIM_CCMR2_OC3M,
			TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3PE);
	} else if (channel->ledc_boost == 4) {
		WRITE_REG(TIM3->CCR4, 0);
		MODIFY_REG(TIM3->CCMR2, TIM_CCMR2_CC4S | TIM_CCMR2_OC4M,
			TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4PE);
	}
	// Boost PWM: CNF=10, MODE=11
	CmsisGpioSetMode(channel->pin_boost, 0b10, 0b11);
	// 开启通道输出并使能高级定时器主输出
	if (channel->ledc_boost == 1) {
		SET_BIT(TIM3->CCER, TIM_CCER_CC1E);
	} else if (channel->ledc_boost == 2) {
		SET_BIT(TIM3->CCER, TIM_CCER_CC2E);
	} else if (channel->ledc_boost == 3) {
		SET_BIT(TIM3->CCER, TIM_CCER_CC3E);
	} else if (channel->ledc_boost == 4) {
		SET_BIT(TIM3->CCER, TIM_CCER_CC4E);
	}
	SET_BIT(TIM3->BDTR, TIM_BDTR_MOE);
	SET_BIT(TIM3->CR1, TIM_CR1_CEN);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	analogWriteFrequency(BOOST_PWM_FREQ);
	analogWriteResolution(BOOST_PWM_RESOLUTION);
	pinMode(channel->pin_boost, OUTPUT);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	pwmEnableChannel(&PWMD3, channel->ledc_boost - 1U, 0);
	palSetPadMode(channel->pin_boost.port, channel->pin_boost.pos, PAL_MODE_STM32_ALTERNATE_PUSHPULL);
#elif defined(OPENTENS_USE_HC32_DDL)
	// TIM1_CHA 复用推挽输出
	stc_gpio_cfg_t cfg;
	DDL_ZERO_STRUCT(cfg);
	cfg.enDir = GpioDirOut;
	cfg.enDrv = GpioDrvH;
	cfg.enOD  = GpioOdDisable;
	Gpio_Init(channel->pin_boost.port, channel->pin_boost.pos, &cfg);
	Gpio_SetAfMode(channel->pin_boost.port, channel->pin_boost.pos, GpioAf3);
#endif
}

void setupGPIO(Channel_t *channel) {
	if (channel == nullptr) {
		initClock();
		initLedGpio();
		initBoostTimer();
	} else {
		initBridgeGpio(channel);
		initBoostGpio(channel);
	}
}

#if defined(OPENTENS_USE_ESP32_IDF)
static bool IRAM_ATTR gptimer_isr_trampoline(gptimer_handle_t timer,
	const gptimer_alarm_event_data_t *edata, void *user_ctx) {
	static_cast<void>(timer);
	static_cast<void>(edata);
	void (*cb)(void) = reinterpret_cast<void (*)(void)>(user_ctx);
	if (cb != nullptr) {
		cb();
	}
	return false;
}
#endif

void setupTimer(Channel_t *channel, void (*userFunc)(void)) {
#if defined(OPENTENS_USE_ESP32_IDF)
	gptimer_config_t timer_config = {};
	timer_config.clk_src       = GPTIMER_CLK_SRC_DEFAULT;
	timer_config.direction     = GPTIMER_COUNT_UP;
	timer_config.resolution_hz = 1000000; // 1MHz, 1 tick = 1us
	timer_config.intr_priority = 1;
	ESP_ERROR_CHECK(gptimer_new_timer(&timer_config, &channel->timer));

	gptimer_event_callbacks_t cbs = {};
	cbs.on_alarm = gptimer_isr_trampoline;
	ESP_ERROR_CHECK(gptimer_register_event_callbacks(channel->timer, &cbs, reinterpret_cast<void *>(userFunc)));
	ESP_ERROR_CHECK(gptimer_enable(channel->timer));
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	channel->timer = timerBegin(1000000);
	if (channel->timer != nullptr) {
		timerAttachInterrupt(channel->timer, userFunc);
	}
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	// MX_TIM2_Init() 已经处理
	LL_TIM_ClearFlag_UPDATE(TIM2);
	LL_TIM_EnableIT_UPDATE(TIM2);
	static_cast<void>(channel);
	static_cast<void>(userFunc);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	rcc_periph_reset_pulse(RST_TIM2);
	//timer_set_mode(TIM2, TIM_CR1_CKD_CK_INT, TIM_CR1_CMS_EDGE, TIM_CR1_DIR_UP);
	timer_enable_preload(TIM2);
	timer_clear_flag(TIM2, TIM_SR_UIF);
	timer_enable_irq(TIM2, TIM_DIER_UIE);
	nvic_set_priority(NVIC_TIM2_IRQ, 3U << 4);
	nvic_enable_irq(NVIC_TIM2_IRQ);
	static_cast<void>(channel);
	static_cast<void>(userFunc);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	SET_BIT(RCC->APB1RSTR, RCC_APB1RSTR_TIM2RST);
	CLEAR_BIT(RCC->APB1RSTR, RCC_APB1RSTR_TIM2RST);
	//CLEAR_BIT(TIM2->CR1, (TIM_CR1_CKD | TIM_CR1_CMS | TIM_CR1_DIR));
	SET_BIT(TIM2->CR1, TIM_CR1_ARPE);
	WRITE_REG(TIM2->SR, ~TIM_SR_UIF);
	SET_BIT(TIM2->DIER, TIM_DIER_UIE);
	NVIC_SetPriority(TIM2_IRQn, 3U);
	NVIC_EnableIRQ(TIM2_IRQn);
	static_cast<void>(channel);
	static_cast<void>(userFunc);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	channel->timer = &tim2_instance;
	channel->timer->attachInterrupt(userFunc);
	channel->timer->setInterruptPriority(3U, 0);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	channel->timer = &GPTD2;
	channel->timer_config = {1000000U, onTimerChA, 0, 0};
	// GPT 保留配置指针，通道实例中的配置在整个运行期间有效。
	if (gptStart(channel->timer, &channel->timer_config) != MSG_OK) {
		osalSysHalt("GPT configuration failed");
	}
	static_cast<void>(userFunc);
#elif defined(OPENTENS_USE_HC32_DDL)
	stc_adt_basecnt_cfg_t adt_cfg;
	DDL_ZERO_STRUCT(adt_cfg);
	adt_cfg.enCntMode   = AdtSawtoothMode;
	adt_cfg.enCntDir    = AdtCntUp;
	adt_cfg.enCntClkDiv = AdtClkPClk0;
	Adt_Init(M0P_ADTIM4, &adt_cfg);
	Adt_ClearAllIrqFlag(M0P_ADTIM4);
	Adt_CfgIrq(M0P_ADTIM4, AdtOVFIrq, TRUE);
	EnableNvic(ADTIM4_IRQn, IrqLevel1, TRUE);
	static_cast<void>(channel);
	static_cast<void>(userFunc);
#endif
}


#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
Channel_t *getChannelByKey(const char *key_id) {
	if (key_id == nullptr) {
		return nullptr;
	}
	if (strcmp(key_id, "A") == 0 || strcmp(key_id, "a") == 0) {
		return &channel_A;
	}
	if (strcmp(key_id, "B") == 0 || strcmp(key_id, "b") == 0) {
		return &channel_B;
	}
	return nullptr;
}
#endif


// 通道独立启停控制
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
bool handleStart(Channel_t *channel, const char *input_waveform)
#else
bool handleStart(Channel_t *channel, const Waveform_t *input_waveform)
#endif
{
	// 通道未停止，不允许启动新波形，避免错误输入导致struct解析中断而损坏
	if (channel == nullptr || channel->running) {
		return false;
	}
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	channel->raw_waveform = channel->random ? "" : input_waveform;
#else
	if (channel == &channel_B) {
		// 通道B不允许独立启动，必须由通道A镜像控制
		return false;
	}
#endif
	const Waveform_t *waveform;
	if (channel->random) {
		waveform = randomizeWaveform();
	} else {
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
		if (!parseWaveform(&waveform_x, input_waveform)) {
			return false;
		}
		waveform = &waveform_x;
#else
		waveform = input_waveform;
#endif
	}
	if (waveform == nullptr) {
		return false;
	}
	ENTER_CRITICAL_NORMAL(channel->timer_mutex);
	updateChannelWaveform(channel, waveform);
	EXIT_CRITICAL_NORMAL(channel->timer_mutex);
	if (!handleResume(channel)) {
		return false;
	}
	return true;
}

bool handleResume(Channel_t *channel) {
	if (channel == nullptr) {
		return false;
	}
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO) || defined(OPENTENS_USE_STM32_CHIBIOS)
	if (channel->timer == nullptr) {
		return false;
	}
#endif
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
#else
	if (channel == &channel_B) {
		// 通道B不允许独立启动，必须由通道A镜像控制
		return false;
	}
#endif
	if (channel->waveform == nullptr || channel->waveform->section_count == 0U) {
		return false;
	}

	ENTER_CRITICAL_NORMAL(channel->timer_mutex);
	// handleMirror 后从一个完整脉冲重新开始
	channel->waveform_round = 0U;
	channel->pulse_phase = PHASE_POS_PULSE;
	updatePulsePeriod(channel);
	// boost PWM
	channel->running = true;
	updatePinBoost(channel, true);
	if (channel->mirror != nullptr) {
		channel->mirror->running = true;
		updatePinBoost(channel->mirror, true);
	}
	// 硬件定时器
	updateTimerPeriod(channel, INTER_GAP_WIDTH_US);
#if defined(OPENTENS_USE_ESP32_IDF)
	gptimer_start(channel->timer);
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	timerStart(channel->timer);
#elif defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_TIM_SetCounter(TIM2, 0);
	LL_TIM_ClearFlag_UPDATE(TIM2);
	LL_TIM_EnableCounter(TIM2);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	timer_set_counter(TIM2, 0);
	timer_clear_flag(TIM2, TIM_SR_UIF);
	timer_enable_counter(TIM2);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	CLEAR_REG(TIM2->CNT);
	WRITE_REG(TIM2->SR, ~TIM_SR_UIF);
	SET_BIT(TIM2->CR1, TIM_CR1_CEN);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	channel->timer->setCount(0);
	channel->timer->resume();
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	// updateTimerPeriod() already started the GPT one-shot under the OSAL lock.
#elif defined(OPENTENS_USE_HC32_DDL)
	Adt_ClearCount(M0P_ADTIM4);
	Adt_ClearAllIrqFlag(M0P_ADTIM4);
	Adt_StartCount(M0P_ADTIM4);
#endif
	EXIT_CRITICAL_NORMAL(channel->timer_mutex);

	return true;
}

static inline __attribute__((always_inline)) void delayUs(uint32_t us) {
	if (us == 0U) {
		return;
	}
#if defined(OPENTENS_USE_ESP32_IDF)
	esp_rom_delay_us(us);
#elif defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO)
	delayMicroseconds(us);
#elif defined(OPENTENS_USE_HC32_DDL)
	// HCLK is 48 MHz.
	uint32_t loops = us * 12U;
	__asm volatile (
		".syntax unified \n"
		"1: \n"
		"nop \n"
		"subs %0, %0, #1 \n"
		"bne 1b \n"
		: "+l" (loops)
		:
		: "cc"
	);
#else
	// 72MHz 下，使用 subs(1周期) + bne(2周期) 汇编循环
	// 每次循环固定消耗 3 个时钟周期。1微秒需要 72/3 = 24 次循环。
	uint32_t loops = us * 24U;
	__asm__ volatile(
		"1: \n"
		"subs %[loops], #1 \n"
		"bne 1b \n"
		: [loops] "+r"(loops)
		:
		: "cc"
	);
#endif
}

bool handleStop(Channel_t *channel) {
	if (channel == nullptr || !channel->running) {
		return false;
	}
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO) || defined(OPENTENS_USE_STM32_CHIBIOS)
	if (channel->timer == nullptr) {
		return false;
	}
#endif
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
#else
	if (channel == &channel_B) {
		// 通道B不允许独立停止，必须由通道A镜像控制
		return false;
	}
#endif

	ENTER_CRITICAL_NORMAL(channel->timer_mutex);
	channel->running = false;
	if (channel->mirror != nullptr) {
		channel->mirror->running = false;
	}
	// 关 STM32 硬件定时器
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_TIM_DisableCounter(TIM2);
	LL_TIM_ClearFlag_UPDATE(TIM2);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	timer_disable_counter(TIM2);
	timer_clear_flag(TIM2, TIM_SR_UIF);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	CLEAR_BIT(TIM2->CR1, TIM_CR1_CEN);
	WRITE_REG(TIM2->SR, ~TIM_SR_UIF);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	channel->timer->pause();
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	gptStopTimerI(channel->timer);
#elif defined(OPENTENS_USE_HC32_DDL)
	Adt_StopCount(M0P_ADTIM4);
	Adt_ClearAllIrqFlag(M0P_ADTIM4);
#endif
	EXIT_CRITICAL_NORMAL(channel->timer_mutex);

	// boost PWM 停止充电
#if defined(OPENTENS_USE_STM32_CHIBIOS)
	osalSysLock();
#endif
	updatePinBoost(channel, false);
	updatePinBoost(channel->mirror, false);
#if defined(OPENTENS_USE_STM32_CHIBIOS)
	osalSysUnlock();
#endif

	// 关 ESP32 硬件定时器
#if defined(OPENTENS_USE_ESP32_IDF)
	gptimer_stop(channel->timer);
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
	timerStop(channel->timer);
#endif

	// H桥释放残余
	delayUs(1000000U / BOOST_PWM_FREQ);
	for (int i = 0; i < 100; i++) {
		if (i % 2 == 0) {
			updatePinBridge(channel, true, false);
			updatePinBridge(channel->mirror, true, false);
		} else {
			updatePinBridge(channel, false, true);
			updatePinBridge(channel->mirror, false, true);
		}
		delayUs(2);
	}
	updatePinBridge(channel, false, false);
	updatePinBridge(channel->mirror, false, false);
	return true;
}

void handleIntensity(Channel_t *channel, bool up) {
	if (channel == nullptr) {
		return;
	}
	const bool mirroring = channel == &channel_B && channel == channel_A.mirror;
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	if (mirroring) {
		ENTER_CRITICAL_NORMAL(channel_A.timer_mutex);
	}
#endif
	ENTER_CRITICAL_NORMAL(channel->timer_mutex);
	if (up && (channel->global_intensity < 100U)) {
		channel->global_intensity = channel->global_intensity + 1U;
	}
	if (!up && (channel->global_intensity > 0U)) {
		channel->global_intensity = channel->global_intensity - 1U;
	}
	if (mirroring) {
		const bool sleeping = (channel_A.pulse_phase == PHASE_SLEEP_START) ||
			(channel_A.pulse_phase == PHASE_SLEEP_END) ||
			(channel_A.random && (channel_A.waveform_round >= RANDOM_PLAY_ROUNDS) && (channel_A.pulse_phase == PHASE_REST_CYCLE));
		updatePinBoost(channel, channel_A.running && !sleeping);
	} else {
		const bool sleeping = (channel->pulse_phase == PHASE_SLEEP_START) ||
			(channel->pulse_phase == PHASE_SLEEP_END) ||
			(channel->random && (channel->waveform_round >= RANDOM_PLAY_ROUNDS) && (channel->pulse_phase == PHASE_REST_CYCLE));
		updatePinBoost(channel, channel->running && !sleeping);
	}
	EXIT_CRITICAL_NORMAL(channel->timer_mutex);
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	if (mirroring) {
		EXIT_CRITICAL_NORMAL(channel_A.timer_mutex);
	}
#endif
}

bool handleMirror(bool enable) {
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO) || defined(OPENTENS_USE_STM32_ARDUINO)
	if (channel_A.timer == nullptr) {
		return false;
	}
#endif
	bool timer_ready = true;
	bool channel_ready = true;
	const bool running = channel_A.running;
	if (running) {
		handleStop(&channel_A);
	}
	handleStop(&channel_B);
	if (!enable) {
		channel_A.mirror = nullptr;
	}
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	channel_B.raw_waveform = "";
	if (enable) {
		if (channel_B.timer != nullptr) {
#if defined(OPENTENS_USE_ESP32_IDF)
			ESP_ERROR_CHECK(gptimer_disable(channel_B.timer));
			ESP_ERROR_CHECK(gptimer_del_timer(channel_B.timer));
#elif defined(OPENTENS_USE_ESP32_ARDUINO)
			timerEnd(channel_B.timer);
#endif
			channel_B.timer = nullptr;
		}
	} else {
		if (channel_B.timer == nullptr) {
			setupTimer(&channel_B, &onTimerChB);
			timer_ready = channel_B.timer != nullptr;
		}
	}
#endif
	if (enable) {
		channel_A.mirror = &channel_B;
	}
	if (running) {
		channel_ready = handleResume(&channel_A);
	}
	return timer_ready && channel_ready;
}


bool handleRandomPlay(Channel_t *channel, bool enable) {
	if (channel == nullptr || channel->running) {
		return false;
	}
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	channel->raw_waveform = "";
#else
	if (channel == &channel_B) {
		return false;
	}
#endif
	ENTER_CRITICAL_NORMAL(channel->timer_mutex);
	channel->random = enable;
	EXIT_CRITICAL_NORMAL(channel->timer_mutex);
	return true;
}

void randomPlayLoop(Channel_t *channel) {
	if (channel == nullptr) {
		return;
	}
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	xSemaphoreTake(waveform_mutex, portMAX_DELAY);
	if (channel->timer == nullptr || (channel == &channel_B && channel == channel_A.mirror)) {
		xSemaphoreGive(waveform_mutex);
		return;
	}
#else
	if (channel == &channel_B) {
		return;
	}
#endif
	ENTER_CRITICAL_NORMAL(channel->timer_mutex);
	const bool next = channel->running &&
		channel->random &&
		(channel->waveform_round >= RANDOM_PLAY_ROUNDS) &&
		(channel->pulse_phase == PHASE_REST_CYCLE);
	EXIT_CRITICAL_NORMAL(channel->timer_mutex);
	if (next) {
		const Waveform_t *waveform = randomizeWaveform();
		if ((waveform != nullptr) && (waveform->section_count > 0U)) {
			ENTER_CRITICAL_NORMAL(channel->timer_mutex);
			const bool next2 = channel->running &&
				channel->random &&
				(channel->waveform_round >= RANDOM_PLAY_ROUNDS) &&
				(channel->pulse_phase == PHASE_REST_CYCLE);
			if (next2) {
				updateChannelWaveform(channel, waveform);
				updatePulsePeriod(channel);
				updatePinBoost(channel, true);
				updatePinBoost(channel->mirror, true);
				updateTimerPeriod(channel, INTER_GAP_WIDTH_US);
			}
			EXIT_CRITICAL_NORMAL(channel->timer_mutex);
		}
	}
#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
	xSemaphoreGive(waveform_mutex);
#endif
}
