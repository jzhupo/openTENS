#if defined(OPENTENS_USE_ESP32_IDF) || defined(OPENTENS_USE_ESP32_ARDUINO)
#else

#include <stddef.h>
#include <string.h>
#if defined(OPENTENS_USE_STM32_CUBE_LL)
#include <stm32f1xx_ll_usart.h>
#include <stm32f1xx_ll_dma.h>
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
#include <libopencm3/cm3/nvic.h>
#include <libopencm3/cm3/systick.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/usart.h>
#include <libopencm3/stm32/dma.h>
#elif defined(OPENTENS_USE_STM32_ARDUINO)
#include <stm32f1xx_ll_usart.h>
#endif

#include "channel.hpp"
#include "stm32_waveform.hpp"


constexpr size_t WAVEFORM_COUNT = sizeof(WAVEFORM_LISTS) / sizeof(WAVEFORM_LISTS[0]);
static_assert(WAVEFORM_COUNT > 0, "WAVEFORM_LISTS must contain at least one waveform");
static_assert(sizeof(WAVEFORM_NAMES) / sizeof(WAVEFORM_NAMES[0]) == WAVEFORM_COUNT, "Pulse name count mismatch");
static_assert(sizeof(WAVEFORM_SIZES) / sizeof(WAVEFORM_SIZES[0]) == WAVEFORM_COUNT, "Pulse size count mismatch");
static uint8_t waveform_index = 0;
static uint32_t stm32_random_salt = 1;

const Waveform_t *randomizeWaveform(void) {
	stm32_random_salt ^= stm32_random_salt << 13;
	stm32_random_salt ^= stm32_random_salt >> 17;
	stm32_random_salt ^= stm32_random_salt << 5;
	return WAVEFORM_LISTS[stm32_random_salt % WAVEFORM_COUNT];
}


#if defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS)
static volatile uint32_t g_system_ticks = 0;
#if defined(OPENTENS_USE_STM32_LIBOPENCM3)
extern "C" void sys_tick_handler(void) {
#else
extern "C" void SysTick_Handler(void) {
#endif
	g_system_ticks = g_system_ticks + 1;
}
#endif

static inline uint32_t getSysTickCount(void) {
#if defined(OPENTENS_USE_STM32_CHIBIOS)
	return static_cast<uint32_t>(static_cast<uint64_t>(osalOsGetSystemTimeX()) * 1000U / OSAL_ST_FREQUENCY);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	return millis();
#else
	return g_system_ticks;
#endif
}


static inline bool updatePinInput(const gpio_stm32_t pin) {
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	return LL_GPIO_IsInputPinSet(pin.port, pin.mask) != 0;
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	return gpio_get(pin.port, pin.mask) != 0;
#elif defined(OPENTENS_USE_STM32_CMSIS)
	return READ_BIT(pin.port->IDR, pin.mask) != 0;
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	return (palReadPort(pin.port) & pin.mask) != 0;
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	return digitalRead(pin.pin) == HIGH;
#endif
}


constexpr uint32_t BLE_SERIAL_BAUDRATE = 115200U;

typedef enum : uint8_t {
	BLE_SERIAL_DISABLED = 0,
	BLE_SERIAL_WAIT_READY,
	BLE_SERIAL_DISCONNECTED,
	BLE_SERIAL_CONNECTED,
} BleSerialState_t;

typedef struct {
	size_t tx_length;
	size_t line_length;
	uint32_t rx_last_tick;
	uint32_t tx_pending_tick;
	uint16_t last_error;
#if defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS)
	volatile uint16_t rx_ring_head;
	volatile uint16_t rx_ring_tail;
	char rx_ring_buffer[128];
#endif
	char command[160];
	char tx_buffer[512];
	BleSerialState_t state;
	bool tx_dma_active;
	bool tx_overflow;
	bool line_discarding;
} BleSerial_t;
static BleSerial_t ble_serial;

#if defined(OPENTENS_USE_STM32_CHIBIOS)
static const stm32_dma_stream_t *ble_serial_tx_dma_stream;
static const SerialConfig ble_serial_config = {BLE_SERIAL_BAUDRATE, 0, 0, USART_CR3_DMAT};
static volatile uint32_t ble_serial_tx_dma_flags;
static void bleSerialDmaCallback(void *, uint32_t flags) {
	ble_serial_tx_dma_flags = flags;
}
#elif defined(OPENTENS_USE_STM32_ARDUINO)
static DMA_HandleTypeDef ble_serial_tx_dma_instance;
#endif

#if defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS)
#if defined(OPENTENS_USE_STM32_LIBOPENCM3)
extern "C" void usart1_isr(void) {
#else
extern "C" void USART1_IRQHandler(void) {
#endif
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	const bool rx_error =
		LL_USART_IsActiveFlag_ORE(USART1) != 0 ||
		LL_USART_IsActiveFlag_FE(USART1) != 0 ||
		LL_USART_IsActiveFlag_NE(USART1) != 0 ||
		LL_USART_IsActiveFlag_PE(USART1) != 0;
	const bool received = LL_USART_IsActiveFlag_RXNE(USART1) != 0;
	const char c = LL_USART_ReceiveData8(USART1);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	const bool rx_error =
		usart_get_flag(USART1, USART_SR_ORE) ||
		usart_get_flag(USART1, USART_SR_FE) ||
		usart_get_flag(USART1, USART_SR_NE) ||
		usart_get_flag(USART1, USART_SR_PE);
	const bool received = usart_get_flag(USART1, USART_SR_RXNE);
	const char c = usart_recv(USART1);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	const uint32_t sr = READ_REG(USART1->SR);
	const bool rx_error = (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) != 0;
	const bool received = (sr & USART_SR_RXNE) != 0;
	const char c = READ_REG(USART1->DR);
#endif
	if (rx_error || !received) {
		return;
	}
	const uint16_t next = (ble_serial.rx_ring_head + 1) % sizeof(ble_serial.rx_ring_buffer);
	if (next != ble_serial.rx_ring_tail) {
		ble_serial.rx_ring_buffer[ble_serial.rx_ring_head] = c;
		ble_serial.rx_ring_head = next;
	}
}
#endif

static void bleSerialDmaStop(void) {
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_USART_DisableDMAReq_TX(USART1);
	LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_4);
	LL_DMA_ClearFlag_GI4(DMA1);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	usart_disable_tx_dma(USART1);
	dma_disable_channel(DMA1, DMA_CHANNEL4);
	dma_clear_interrupt_flags(DMA1, DMA_CHANNEL4, DMA_GIF);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	CLEAR_BIT(USART1->CR3, USART_CR3_DMAT);
	CLEAR_BIT(DMA1_Channel4->CCR, DMA_CCR_EN);
	WRITE_REG(DMA1->IFCR, DMA_IFCR_CGIF4);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	if (ble_serial_tx_dma_stream != nullptr) {
		dmaStreamDisable(ble_serial_tx_dma_stream);
	}
	ble_serial_tx_dma_flags = 0;
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	if (ble_serial_tx_dma_instance.Instance != nullptr) {
		LL_USART_DisableDMAReq_TX(USART1);
		if (HAL_DMA_GetState(&ble_serial_tx_dma_instance) == HAL_DMA_STATE_BUSY) {
			// Also restores READY and unlocks the handle for the next transfer.
			HAL_DMA_Abort(&ble_serial_tx_dma_instance);
		} else {
			__HAL_DMA_DISABLE(&ble_serial_tx_dma_instance);
			__HAL_DMA_CLEAR_FLAG(&ble_serial_tx_dma_instance, __HAL_DMA_GET_GI_FLAG_INDEX(&ble_serial_tx_dma_instance));
		}
	}
#endif
	ble_serial.tx_dma_active = false;
	ble_serial.tx_length = 0;
	ble_serial.tx_overflow = false;
}

static void bleSerialSetup(void) {
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	// DMA clock and channel configuration are set up in stm32_cube_ll.cpp.
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	rcc_periph_clock_enable(RCC_DMA1);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	SET_BIT(RCC->AHBENR, RCC_AHBENR_DMA1EN);
	static_cast<void>(READ_REG(RCC->AHBENR));
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	if (ble_serial_tx_dma_stream == nullptr) {
		ble_serial_tx_dma_stream = dmaStreamAlloc(STM32_DMA_STREAM_ID(1, 4), 12, bleSerialDmaCallback, nullptr);
	}
	if (ble_serial_tx_dma_stream == nullptr) {
		ble_serial.state = BLE_SERIAL_DISABLED;
		return;
	}
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	__HAL_RCC_DMA1_CLK_ENABLE();
#endif
	// Stop DMA before resetting the buffer it may be reading.
	bleSerialDmaStop();
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_DMA_SetPeriphAddress(DMA1, LL_DMA_CHANNEL_4, LL_USART_DMA_GetRegAddr(USART1));
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	dma_channel_reset(DMA1, DMA_CHANNEL4);
	dma_set_peripheral_address(DMA1, DMA_CHANNEL4, reinterpret_cast<uint32_t>(&USART_DR(USART1)));
	dma_set_read_from_memory(DMA1, DMA_CHANNEL4);
	dma_enable_memory_increment_mode(DMA1, DMA_CHANNEL4);
	dma_set_peripheral_size(DMA1, DMA_CHANNEL4, DMA_CCR_PSIZE_8BIT);
	dma_set_memory_size(DMA1, DMA_CHANNEL4, DMA_CCR_MSIZE_8BIT);
	dma_set_priority(DMA1, DMA_CHANNEL4, DMA_CCR_PL_LOW);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	WRITE_REG(DMA1_Channel4->CCR, DMA_CCR_DIR | DMA_CCR_MINC);
	WRITE_REG(DMA1_Channel4->CPAR, reinterpret_cast<uint32_t>(&USART1->DR));
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	dmaStreamSetPeripheral(ble_serial_tx_dma_stream, &SD1.usart->DR);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	ble_serial_tx_dma_instance.Instance = DMA1_Channel4;
	ble_serial_tx_dma_instance.Init.Direction = DMA_MEMORY_TO_PERIPH;
	ble_serial_tx_dma_instance.Init.Mode = DMA_NORMAL;
	ble_serial_tx_dma_instance.Init.PeriphInc = DMA_PINC_DISABLE;
	ble_serial_tx_dma_instance.Init.MemInc = DMA_MINC_ENABLE;
	ble_serial_tx_dma_instance.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	ble_serial_tx_dma_instance.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
	ble_serial_tx_dma_instance.Init.Priority = DMA_PRIORITY_LOW;
	if (HAL_DMA_Init(&ble_serial_tx_dma_instance) != HAL_OK) {
		ble_serial_tx_dma_instance.Instance = nullptr;
		ble_serial.state = BLE_SERIAL_DISABLED;
		return;
	}
	__HAL_DMA_DISABLE_IT(&ble_serial_tx_dma_instance, DMA_IT_TC | DMA_IT_HT | DMA_IT_TE);
	// HAL_DMA_Start() sets the peripheral address and transfer length.
#endif
	ble_serial = {};
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	// USART1 is initialized by MX_USART1_UART_Init().
	LL_USART_EnableIT_RXNE(USART1);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	rcc_periph_clock_enable(RCC_GPIOA);
	rcc_periph_clock_enable(RCC_USART1);
	gpio_set_mode(GPIOA, GPIO_MODE_OUTPUT_50_MHZ, GPIO_CNF_OUTPUT_ALTFN_PUSHPULL, GPIO9);
	gpio_set_mode(GPIOA, GPIO_MODE_INPUT, GPIO_CNF_INPUT_FLOAT, GPIO10);
	usart_set_baudrate(USART1, BLE_SERIAL_BAUDRATE);
	usart_set_databits(USART1, 8);
	usart_set_stopbits(USART1, USART_STOPBITS_1);
	usart_set_parity(USART1, USART_PARITY_NONE);
	usart_set_flow_control(USART1, USART_FLOWCONTROL_NONE);
	usart_set_mode(USART1, USART_MODE_TX_RX);
	usart_enable_rx_interrupt(USART1);
	nvic_set_priority(NVIC_USART1_IRQ, 10 << 4);
	nvic_enable_irq(NVIC_USART1_IRQ);
	usart_enable(USART1);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	SET_BIT(RCC->APB2ENR, RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN);
	static_cast<void>(READ_REG(RCC->APB2ENR));
	MODIFY_REG(GPIOA->CRH, GPIO_CRH_CNF9 | GPIO_CRH_MODE9 | GPIO_CRH_CNF10 | GPIO_CRH_MODE10,
		GPIO_CRH_CNF9_1 | GPIO_CRH_MODE9 | GPIO_CRH_CNF10_0);
	WRITE_REG(USART1->BRR, (72000000U + BLE_SERIAL_BAUDRATE / 2U) / BLE_SERIAL_BAUDRATE);
	WRITE_REG(USART1->CR2, 0);
	WRITE_REG(USART1->CR3, 0);
	WRITE_REG(USART1->CR1, USART_CR1_UE | USART_CR1_RXNEIE | USART_CR1_TE | USART_CR1_RE);
	NVIC_SetPriority(USART1_IRQn, 10);
	NVIC_EnableIRQ(USART1_IRQn);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	palSetPadMode(GPIOA, 9, PAL_MODE_STM32_ALTERNATE_PUSHPULL);
	palSetPadMode(GPIOA, 10, PAL_MODE_INPUT);
	sdStart(&SD1, &ble_serial_config);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	Serial1.setRx(PA10);
	Serial1.setTx(PA9);
	Serial1.begin(BLE_SERIAL_BAUDRATE);
	NVIC_SetPriority(USART1_IRQn, 10);
#endif

	ble_serial.state = BLE_SERIAL_WAIT_READY;
}

static int bleSerialRead(void) {
#if defined(OPENTENS_USE_STM32_CUBE_LL) || defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS)
	if (ble_serial.rx_ring_head == ble_serial.rx_ring_tail) {
		return -1;
	}
	const char c = ble_serial.rx_ring_buffer[ble_serial.rx_ring_tail];
	ble_serial.rx_ring_tail = (ble_serial.rx_ring_tail + 1) % sizeof(ble_serial.rx_ring_buffer);
	return static_cast<unsigned char>(c);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	const msg_t value = sdGetTimeout(&SD1, TIME_IMMEDIATE);
	return value < 0 ? -1 : static_cast<int>(value);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	return Serial1.available() ? Serial1.read() : -1;
#endif
}

static void bleSerialTransmitLoop(void) {
	if (ble_serial.state == BLE_SERIAL_DISABLED) {
		return;
	}
	if (ble_serial.tx_dma_active) {
#if defined(OPENTENS_USE_STM32_CUBE_LL)
		const bool failed = LL_DMA_IsActiveFlag_TE4(DMA1) != 0;
		const bool finished = LL_DMA_IsActiveFlag_TC4(DMA1) != 0;
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
		const bool failed = dma_get_interrupt_flag(DMA1, DMA_CHANNEL4, DMA_TEIF);
		const bool finished = dma_get_interrupt_flag(DMA1, DMA_CHANNEL4, DMA_TCIF);
#elif defined(OPENTENS_USE_STM32_CMSIS)
		const uint32_t flags = READ_REG(DMA1->ISR);
		const bool failed = (flags & DMA_ISR_TEIF4) != 0;
		const bool finished = (flags & DMA_ISR_TCIF4) != 0;
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
		const uint32_t flags = ble_serial_tx_dma_flags;
		const bool failed = (flags & STM32_DMA_ISR_TEIF) != 0;
		const bool finished = (flags & STM32_DMA_ISR_TCIF) != 0;
#elif defined(OPENTENS_USE_STM32_ARDUINO)
		const bool failed = __HAL_DMA_GET_FLAG(&ble_serial_tx_dma_instance,
			__HAL_DMA_GET_TE_FLAG_INDEX(&ble_serial_tx_dma_instance)) != RESET;
		const bool finished = __HAL_DMA_GET_FLAG(&ble_serial_tx_dma_instance,
			__HAL_DMA_GET_TC_FLAG_INDEX(&ble_serial_tx_dma_instance)) != RESET;
#endif
		if (!failed && !finished && getSysTickCount() - ble_serial.tx_pending_tick < 1000U) {
			return;
		}
		bleSerialDmaStop();
		return;
	}
	if (ble_serial.tx_length == 0U) {
		return;
	}
	if (getSysTickCount() - ble_serial.tx_pending_tick >= 1000U) {
		bleSerialDmaStop();
		return;
	}
	// The previous transfer was stopped before constructing this buffer.
	__asm volatile ("dmb" ::: "memory");
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_DMA_SetMemoryAddress(DMA1, LL_DMA_CHANNEL_4, reinterpret_cast<uint32_t>(ble_serial.tx_buffer));
	LL_DMA_SetDataLength(DMA1, LL_DMA_CHANNEL_4, ble_serial.tx_length);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	dma_set_memory_address(DMA1, DMA_CHANNEL4, reinterpret_cast<uint32_t>(ble_serial.tx_buffer));
	dma_set_number_of_data(DMA1, DMA_CHANNEL4, static_cast<uint16_t>(ble_serial.tx_length));
#elif defined(OPENTENS_USE_STM32_CMSIS)
	WRITE_REG(DMA1_Channel4->CMAR, reinterpret_cast<uint32_t>(ble_serial.tx_buffer));
	WRITE_REG(DMA1_Channel4->CNDTR, ble_serial.tx_length);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	dmaStreamSetMemory0(ble_serial_tx_dma_stream, ble_serial.tx_buffer);
	dmaStreamSetTransactionSize(ble_serial_tx_dma_stream, ble_serial.tx_length);
	dmaStreamSetMode(ble_serial_tx_dma_stream,
		STM32_DMA_CR_DIR_M2P | STM32_DMA_CR_MINC | STM32_DMA_CR_PL(0) | STM32_DMA_CR_TCIE | STM32_DMA_CR_TEIE);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	if (HAL_DMA_Start(&ble_serial_tx_dma_instance, reinterpret_cast<uint32_t>(ble_serial.tx_buffer),
		LL_USART_DMA_GetRegAddr(USART1), ble_serial.tx_length) != HAL_OK) {
		return;
	}
#endif
	ble_serial.tx_dma_active = true;
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_DMA_EnableChannel(DMA1, LL_DMA_CHANNEL_4);
	LL_USART_EnableDMAReq_TX(USART1);
#elif defined(OPENTENS_USE_STM32_LIBOPENCM3)
	dma_enable_channel(DMA1, DMA_CHANNEL4);
	usart_enable_tx_dma(USART1);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	SET_BIT(DMA1_Channel4->CCR, DMA_CCR_EN);
	SET_BIT(USART1->CR3, USART_CR3_DMAT);
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
	dmaStreamEnable(ble_serial_tx_dma_stream);
#elif defined(OPENTENS_USE_STM32_ARDUINO)
	LL_USART_EnableDMAReq_TX(USART1);
#endif
}

static void bleSerialPrint(const char *text) {
	if (ble_serial.state == BLE_SERIAL_DISABLED || ble_serial.state == BLE_SERIAL_WAIT_READY || ble_serial.tx_overflow) {
		return;
	}
	const size_t length = strlen(text);
	if (ble_serial.tx_length == 0U) {
		ble_serial.tx_pending_tick = getSysTickCount();
	}
	if (length > sizeof(ble_serial.tx_buffer) - ble_serial.tx_length) {
		ble_serial.tx_length = 0U;
		ble_serial.last_error = 500U;
		ble_serial.tx_overflow = true;
		return;
	}
	memcpy(ble_serial.tx_buffer + ble_serial.tx_length, text, length);
	ble_serial.tx_length += length;
}

static const char *bleSerialFormatUnsigned(unsigned value, char (&text)[11]) {
	static_assert(sizeof(unsigned) == 4, "Decimal buffer requires 32-bit unsigned");
	char *cursor = text + sizeof(text) - 1;
	*cursor = '\0';
	do {
		*--cursor = static_cast<char>('0' + value % 10U);
		value /= 10U;
	} while (value != 0);
	return cursor;
}

static void bleSerialPrint(unsigned value) {
	char text[11];
	bleSerialPrint(bleSerialFormatUnsigned(value, text));
}

static void bleSerialPrintError(uint16_t value) {
	bleSerialPrint("ERROR:");
	bleSerialPrint(static_cast<unsigned>(value));
	bleSerialPrint("\n");
}

static void bleSerialPrintJson(const char *text) {
	bleSerialPrint("\"");
	if (text != nullptr) {
		while (*text != '\0') {
			const unsigned char c = static_cast<unsigned char>(*text++);
			char escaped[7];
			if (c == '"' || c == '\\') {
				escaped[0] = '\\';
				escaped[1] = c;
				escaped[2] = '\0';
			} else if (c < 0x20) {
				static const char hex[] = "0123456789abcdef";
				escaped[0] = '\\';
				escaped[1] = 'u';
				escaped[2] = '0';
				escaped[3] = '0';
				escaped[4] = hex[c >> 4];
				escaped[5] = hex[c & 0x0F];
				escaped[6] = '\0';
			} else {
				escaped[0] = c;
				escaped[1] = '\0';
			}
			bleSerialPrint(escaped);
		}
	}
	bleSerialPrint("\"");
}

static bool bleSerialQueryValue(const char *query, const char *key, const char *value) {
	const size_t k = strlen(key), v = strlen(value);
	while ((query != nullptr) && (*query != '\0')) {
		const char *end = strchr(query, '&');
		const size_t n = end ? static_cast<size_t>(end - query) : strlen(query);
		if (n == k + v + 1 && !strncmp(query, key, k) && query[k] == '=' && !strncmp(query+k+1, value, v)) {
			return true;
		}
		query = end ? end+1 : nullptr;
	}
	return false;
}

static void bleSerialHandle(void) {
	// HC-03D:		IM_READY\r\n,	IM_CONN:CID\r\n,			IM_DISC:CID\r\n
	// MX-01P:		+READY\r\n,		+CONNECTED:TYPE,MAC\r\n,	+DISCONN:TYPE,MAC\r\n
	// DX32-PS1AT:	IM_READY\r\n,	IM_CONN:CID\r\n,			IM_DISC:CID\r\n
	if (!strcmp(ble_serial.command, "IM_READY") || !strcmp(ble_serial.command, "+READY") ||
		!strncmp(ble_serial.command, "IM_DISC:", 8) || !strncmp(ble_serial.command, "+DISCONN:", 9)) {
		bleSerialDmaStop();
		ble_serial.last_error = 0U;
		if (channel_A.running) {
			// 模块重启、断开后停止播放
			handleStop(&channel_A);
		}
		ble_serial.state = BLE_SERIAL_DISCONNECTED;
		return;
	}
	if (!strncmp(ble_serial.command, "IM_CONN:", 8) || !strncmp(ble_serial.command, "+CONNECTED:", 11)) {
		ble_serial.state = BLE_SERIAL_CONNECTED;
		return;
	}
	if (ble_serial.state != BLE_SERIAL_CONNECTED) {
		return;
	}
	// 蓝牙连接后会进入透传模式
	if (ble_serial.tx_length != 0U) {
		// Keep parsing module notifications while the reply buffer is in use.
		// Reject another request without changing the DMA source buffer.
		ble_serial.last_error = 503U;
		return;
	}
	if (!strcmp(ble_serial.command, "/status")) {
		bleSerialPrint("{\"channel_A\":{\"running\":");
		bleSerialPrint(channel_A.running ? "true" : "false");
		bleSerialPrint(",\"random\":");
		bleSerialPrint(channel_A.random ? "true" : "false");
		bleSerialPrint(",\"intensity\":");
		bleSerialPrint(channel_A.global_intensity);
		bleSerialPrint(",\"waveform\":");
		if (channel_A.random) {
			bleSerialPrint("\"\"");
		} else {
			bleSerialPrint(waveform_index);
		}
		bleSerialPrint(",\"mirror\":");
		bleSerialPrint((channel_A.mirror != nullptr) ? "true" : "false");
		bleSerialPrint("},\"channel_B\":{\"running\":");
		bleSerialPrint(channel_B.running ? "true" : "false");
		bleSerialPrint(",\"random\":");
		bleSerialPrint((channel_A.mirror != nullptr && channel_A.random) ? "true" : "false");
		bleSerialPrint(",\"intensity\":");
		bleSerialPrint(channel_B.global_intensity);
		bleSerialPrint(",\"waveform\":");
		if (channel_A.random) {
			bleSerialPrint("\"\"");
		} else {
			bleSerialPrint(waveform_index);
		}
		bleSerialPrint("}}\n");
	} else if (!strcmp(ble_serial.command, "/list")) {
		bleSerialPrint("[");
		for (size_t i = 0; i < WAVEFORM_COUNT; i++) {
			if (i != 0) {
				bleSerialPrint(",");
			}
			bleSerialPrint("{\"name\":");
			bleSerialPrintJson(WAVEFORM_NAMES[i]);
			bleSerialPrint(",\"size\":");
			bleSerialPrint(WAVEFORM_SIZES[i]);
			bleSerialPrint("}");
		}
		bleSerialPrint("]\n");
	} else if (!strncmp(ble_serial.command, "/control?", 9)) {
		const char *q = ble_serial.command + 9;
		Channel_t *channel;
		if (bleSerialQueryValue(q, "channel", "A") || bleSerialQueryValue(q, "channel", "a")) {
			channel = &channel_A;
		} else if (bleSerialQueryValue(q, "channel", "B") || bleSerialQueryValue(q, "channel", "b")) {
			channel = &channel_B;
		} else {
			ble_serial.last_error = 400U;
			return;
		}
		if (channel == &channel_B &&
			(bleSerialQueryValue(q, "action", "start") ||
			 bleSerialQueryValue(q, "action", "stop") ||
			 bleSerialQueryValue(q, "action", "random"))) {
			ble_serial.last_error = 403U;
			return;
		}
		if (bleSerialQueryValue(q, "action", "start")) {
			size_t index = WAVEFORM_COUNT;
			if (!channel->random) {
				for (size_t i = 0; i < WAVEFORM_COUNT; i++) {
					char value[11];
					if (bleSerialQueryValue(q, "index", bleSerialFormatUnsigned(static_cast<unsigned>(i), value))) {
						index = i;
						break;
					}
				}
				if (index == WAVEFORM_COUNT) {
					ble_serial.last_error = 400U;
					return;
				}
			}
			const Waveform_t *waveform = channel->random ? nullptr : WAVEFORM_LISTS[index];
			if (!handleStart(channel, waveform)) {
				ble_serial.last_error = 503U;
				return;
			}
			if (!channel->random) {
				waveform_index = index;
			}
		} else if (bleSerialQueryValue(q, "action", "random") || bleSerialQueryValue(q, "action", "mirror")) {
			const bool random = bleSerialQueryValue(q, "action", "random");
			bool enable;
			if (bleSerialQueryValue(q, "enable", "1")) {
				enable = true;
			} else if (bleSerialQueryValue(q, "enable", "0")) {
				enable = false;
			} else {
				ble_serial.last_error = 400U;
				return;
			}
			const bool success = random ? handleRandomPlay(channel, enable) : handleMirror(enable);
			if (!success) {
				ble_serial.last_error = 500U;
				return;
			}
		} else if (bleSerialQueryValue(q, "action", "stop")) {
			handleStop(channel);
		} else if (bleSerialQueryValue(q, "action", "plus")) {
			handleIntensity(channel, true);
		} else if (bleSerialQueryValue(q, "action", "minus")) {
			handleIntensity(channel, false);
		} else {
			ble_serial.last_error = 400U;
			return;
		}
		bleSerialPrint("OK\n");
	} else {
		ble_serial.last_error = 404U;
	}
}

static void bleSerialReceiveLoop(uint32_t now) {
	if (ble_serial.state == BLE_SERIAL_DISABLED) {
		return;
	}
	if ((ble_serial.tx_length == 0U) && (ble_serial.last_error != 0U)) {
		// Allow the deferred reply after discarding an overflowing response.
		ble_serial.tx_overflow = false;
		bleSerialPrintError(ble_serial.last_error);
		ble_serial.last_error = 0U;
	}
	if (((ble_serial.line_length != 0) || ble_serial.line_discarding) && (now - ble_serial.rx_last_tick > 5000)) {
		ble_serial.line_length = 0;
		ble_serial.line_discarding = false;
		ble_serial.last_error = 408U;
		return;
	}
	for (size_t received = 0; received < 128U; ++received) {
		const int c = bleSerialRead();
		if (c < 0) {
			break;
		}
		ble_serial.rx_last_tick = now;
		if (c == '\r') {
			continue;
		}
		if (c == '\n') {
			if (ble_serial.line_discarding) {
				ble_serial.last_error = 400U;
			} else if (ble_serial.line_length != 0) {
				ble_serial.command[ble_serial.line_length] = 0;
				bleSerialHandle();
			}
			ble_serial.line_length = 0;
			ble_serial.line_discarding = false;
			return;
		}
		if (ble_serial.line_discarding) {
			continue;
		}
		if (c == 0) {
			ble_serial.line_discarding = true;
		} else if (ble_serial.line_length < sizeof(ble_serial.command) - 1) {
			ble_serial.command[ble_serial.line_length++] = c;
		} else {
			ble_serial.line_discarding = true;
		}
	}
}


#if 0
constexpr uint32_t MATRIX_KEYPAD_FILTER_TICK = 25;
constexpr uint8_t MATRIX_KEYPAD_ROW_COUNT = sizeof(MATRIX_KEYPAD_ROWS) / sizeof(MATRIX_KEYPAD_ROWS[0]);
constexpr uint8_t MATRIX_KEYPAD_COLUMN_COUNT = sizeof(MATRIX_KEYPAD_COLUMNS) / sizeof(MATRIX_KEYPAD_COLUMNS[0]);

typedef enum : uint8_t {
	MATRIX_KEYPAD_SCANNING_COLUMN,
	MATRIX_KEYPAD_SCANNING_ROW,
	MATRIX_KEYPAD_DEBOUNCING_PRESS,
	MATRIX_KEYPAD_WAITING_RELEASE,
	MATRIX_KEYPAD_DEBOUNCING_RELEASE
} MatrixKeypadState_t;

typedef struct {
	const gpio_stm32_t *rows;
	const gpio_stm32_t *columns;
	uint32_t start_tick;
	MatrixKeypadState_t state;
	uint8_t row_count;
	uint8_t column_count;
	uint8_t scan_column;
	uint8_t scan_row;
	uint8_t active_row;
} MatrixKeypad_t;
static MatrixKeypad_t matrix_keypad;

static void matrixKeypadSetup(void) {
	matrix_keypad = {};
	matrix_keypad.rows = MATRIX_KEYPAD_ROWS;
	matrix_keypad.columns = MATRIX_KEYPAD_COLUMNS;
	matrix_keypad.row_count = MATRIX_KEYPAD_ROW_COUNT;
	matrix_keypad.column_count = MATRIX_KEYPAD_COLUMN_COUNT;
	matrix_keypad.state = MATRIX_KEYPAD_SCANNING_COLUMN;
#if defined(OPENTENS_USE_STM32_CUBE_LL)
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_GPIOA);
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
	LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_0|LL_GPIO_PIN_1|LL_GPIO_PIN_2);
	GPIO_InitStruct.Pin = LL_GPIO_PIN_0|LL_GPIO_PIN_1|LL_GPIO_PIN_2;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	GPIO_InitStruct.Pin = LL_GPIO_PIN_3|LL_GPIO_PIN_4|LL_GPIO_PIN_5;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#else
	for (const auto &pin : MATRIX_KEYPAD_COLUMNS) {
  #if defined(OPENTENS_USE_STM32_LIBOPENCM3)
		gpio_set(pin.port, pin.mask);
		gpio_set_mode(pin.port, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_OPENDRAIN, pin.mask);
  #elif defined(OPENTENS_USE_STM32_CMSIS)
		WRITE_REG(pin.port->BSRR, pin.mask);
		stm32PinMode(pin.port, pin.mask, 0b01, 0b10);
  #elif defined(OPENTENS_USE_STM32_CHIBIOS)
		palSetPort(pin.port, pin.mask);
		palSetGroupMode(pin.port, pin.mask, 0, PAL_MODE_OUTPUT_OPENDRAIN);
  #elif defined(OPENTENS_USE_STM32_ARDUINO)
		pinMode(pin.pin, OUTPUT_OPEN_DRAIN);
		digitalWrite(pin.pin, HIGH);
  #endif
	}
	for (const auto &pin : MATRIX_KEYPAD_ROWS) {
  #if defined(OPENTENS_USE_STM32_LIBOPENCM3)
		gpio_set(pin.port, pin.mask);
		gpio_set_mode(pin.port, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PULL_UPDOWN, pin.mask);
  #elif defined(OPENTENS_USE_STM32_CMSIS)
		WRITE_REG(pin.port->BSRR, pin.mask);
		stm32PinMode(pin.port, pin.mask, 0b10, 0b00);
  #elif defined(OPENTENS_USE_STM32_CHIBIOS)
		palSetGroupMode(pin.port, pin.mask, 0, PAL_MODE_INPUT_PULLUP);
  #elif defined(OPENTENS_USE_STM32_ARDUINO)
		pinMode(pin.pin, INPUT_PULLUP);
  #endif
	}
#endif
}

static void matrixKeypadHandle(uint8_t key) {
	if (key == 1 || key == 4) {
		handleIntensity(&channel_A, key == 1);
	} else if (key == 2 || key == 5) {
		handleIntensity(&channel_B, key == 2);
	} else if (key == 3) {
		handleMirror(channel_A.mirror == nullptr);
	} else if (key == 6) {
		const bool running = channel_A.running;
		const bool enable = !channel_A.random;
		handleStop(&channel_A);
		handleRandomPlay(&channel_A, enable);
		if (running) {
			handleStart(&channel_A, enable ? nullptr : WAVEFORM_LISTS[waveform_index]);
		}
	} else if (key == 7 || key == 8) {
		if (channel_A.running) {
			if (!channel_A.random) {
				if (key == 7) {
					waveform_index = (waveform_index + WAVEFORM_COUNT - 1) % WAVEFORM_COUNT;
				} else {
					waveform_index = (waveform_index + 1) % WAVEFORM_COUNT;
				}
			}
			handleStop(&channel_A);
		}
		const Waveform_t *waveform_ptr = channel_A.random ? nullptr : WAVEFORM_LISTS[waveform_index];
		handleStart(&channel_A, waveform_ptr);
	} else if (key == 9) {
		handleStop(&channel_A);
	}
}

static void matrixKeypadLoop(const uint32_t now) {
	switch (matrix_keypad.state) {
	case MATRIX_KEYPAD_SCANNING_COLUMN:
		updatePinOutput(matrix_keypad.columns[matrix_keypad.scan_column], false);
		matrix_keypad.scan_row = 0;
		matrix_keypad.start_tick = now;
		matrix_keypad.state = MATRIX_KEYPAD_SCANNING_ROW;
		break;

	case MATRIX_KEYPAD_SCANNING_ROW:
		if (static_cast<decltype(now)>(now - matrix_keypad.start_tick) < 1) {
			return;
		}
		if (!updatePinInput(matrix_keypad.rows[matrix_keypad.scan_row])) {
			matrix_keypad.active_row = matrix_keypad.scan_row;
			matrix_keypad.start_tick = now;
			matrix_keypad.state = MATRIX_KEYPAD_DEBOUNCING_PRESS;
			return;
		}
		++matrix_keypad.scan_row;
		if (matrix_keypad.scan_row < matrix_keypad.row_count) {
			return;
		}
		updatePinOutput(matrix_keypad.columns[matrix_keypad.scan_column], true);
		matrix_keypad.scan_column = (matrix_keypad.scan_column + 1) % matrix_keypad.column_count;
		matrix_keypad.state = MATRIX_KEYPAD_SCANNING_COLUMN;
		break;

	case MATRIX_KEYPAD_DEBOUNCING_PRESS:
		if (updatePinInput(matrix_keypad.rows[matrix_keypad.active_row])) {
			matrix_keypad.state = MATRIX_KEYPAD_SCANNING_COLUMN;
		} else if (static_cast<decltype(now)>(now - matrix_keypad.start_tick) >= MATRIX_KEYPAD_FILTER_TICK) {
			matrix_keypad.state = MATRIX_KEYPAD_WAITING_RELEASE;
			const uint8_t key = static_cast<uint8_t>(matrix_keypad.active_row * matrix_keypad.column_count + matrix_keypad.scan_column + 1);
			matrixKeypadHandle(key);
			return;
		}
		break;

	case MATRIX_KEYPAD_WAITING_RELEASE:
		if (updatePinInput(matrix_keypad.rows[matrix_keypad.active_row])) {
			matrix_keypad.start_tick = now;
			matrix_keypad.state = MATRIX_KEYPAD_DEBOUNCING_RELEASE;
		}
		break;

	case MATRIX_KEYPAD_DEBOUNCING_RELEASE:
		if (!updatePinInput(matrix_keypad.rows[matrix_keypad.active_row])) {
			matrix_keypad.state = MATRIX_KEYPAD_WAITING_RELEASE;
		} else if (static_cast<decltype(now)>(now - matrix_keypad.start_tick) >= MATRIX_KEYPAD_FILTER_TICK) {
			updatePinOutput(matrix_keypad.columns[matrix_keypad.scan_column], true);
			matrix_keypad.scan_column = (matrix_keypad.scan_column + 1) % matrix_keypad.column_count;
			matrix_keypad.state = MATRIX_KEYPAD_SCANNING_COLUMN;
		}
		break;

	default:
		for (uint8_t column = 0; column < matrix_keypad.column_count; ++column) {
			updatePinOutput(matrix_keypad.columns[column], true);
		}
		matrix_keypad.scan_column = 0;
		matrix_keypad.scan_row = 0;
		matrix_keypad.active_row = 0;
		matrix_keypad.start_tick = now;
		matrix_keypad.state = MATRIX_KEYPAD_SCANNING_COLUMN;
		break;
	}

	return;
}
#endif


void setupSTM32(void) {
	bleSerialSetup();
#if 0
	matrixKeypadSetup();
#endif

	stm32_random_salt = getSysTickCount();
	if (stm32_random_salt == 0) {
		stm32_random_salt = 1;
	}
}

void loopSTM32(void) {
	const uint32_t now = getSysTickCount();
#if 0
	matrixKeypadLoop(now);
#endif
	randomPlayLoop(&channel_A);
	bleSerialTransmitLoop();
	bleSerialReceiveLoop(now);
	updatePinOutput(LED_PIN, !channel_A.running);
#if defined(OPENTENS_USE_STM32_LIBOPENCM3)
	__asm volatile ("wfi" ::: "memory");
#else
	__WFI();
#endif
}

#if defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS)
static void systick_setup(void) {
	// 最低优先级
#if defined(OPENTENS_USE_STM32_LIBOPENCM3)
	nvic_set_priority(NVIC_SYSTICK_IRQ, 15 << 4);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	NVIC_SetPriority(SysTick_IRQn, 15);
#endif
	// HCLK = 72MHz，设定 1ms 产生一次 tick：72000000 / 1000 = 72000
#if defined(OPENTENS_USE_STM32_LIBOPENCM3)
	systick_set_clocksource(STK_CSR_CLKSOURCE_AHB);
	systick_set_reload(72000 - 1);
	systick_counter_enable();
	systick_interrupt_enable();
#elif defined(OPENTENS_USE_STM32_CMSIS)
	WRITE_REG(SysTick->LOAD, 72000 - 1); // 72MHz / 1000 = 72000 个 tick = 1ms
	CLEAR_REG(SysTick->VAL); // 清当前计数值
	WRITE_REG(SysTick->CTRL,
		SysTick_CTRL_CLKSOURCE_Msk // 时钟源 = HCLK
		| SysTick_CTRL_TICKINT_Msk // 计数到 0 时产生中断
		| SysTick_CTRL_ENABLE_Msk); // 启动
#endif
}
#endif

#if defined(OPENTENS_USE_STM32_LIBOPENCM3) || defined(OPENTENS_USE_STM32_CMSIS)
extern "C" int main(void) {
	// HSE 外部 8MHz 晶振，x9 倍频至 72MHz
#if defined(OPENTENS_USE_STM32_LIBOPENCM3)
	rcc_clock_setup_pll(&rcc_hse_configs[RCC_CLOCK_HSE8_72MHZ]);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	SET_BIT(RCC->CR, RCC_CR_HSEON);
	while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == 0) {
	}

	WRITE_REG(FLASH->ACR, FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2);
	SET_BIT(RCC->CFGR, RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9);
	SET_BIT(RCC->CFGR, RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1);
	SET_BIT(RCC->CR, RCC_CR_PLLON);
	while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == 0) {
	}

	SET_BIT(RCC->CFGR, RCC_CFGR_SW_PLL);
	while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
	}

	SystemCoreClockUpdate();
#endif
	// Disable JTAG while retaining SWD.
#if defined(OPENTENS_USE_STM32_LIBOPENCM3)
	rcc_periph_clock_enable(RCC_AFIO);
	gpio_primary_remap(AFIO_MAPR_SWJ_CFG_JTAG_OFF_SW_ON, 0);
#elif defined(OPENTENS_USE_STM32_CMSIS)
	SET_BIT(RCC->APB2ENR, RCC_APB2ENR_AFIOEN);
	static_cast<void>(READ_REG(RCC->APB2ENR));
	MODIFY_REG(AFIO->MAPR, AFIO_MAPR_SWJ_CFG, AFIO_MAPR_SWJ_CFG_JTAGDISABLE);
#endif
	systick_setup();

	setupGPIO(nullptr);
	setupGPIO(&channel_A);
	setupGPIO(&channel_B);
	setupTimer(&channel_A, nullptr);
	setupSTM32();

	while (true) {
		loopSTM32();
	}
	return 0;
}
#elif defined(OPENTENS_USE_STM32_CHIBIOS)
extern "C" int main(void) {
	halInit();
	// Disable JTAG and keep SWD enabled; halInit() enables the AFIO clock.
	MODIFY_REG(AFIO->MAPR, AFIO_MAPR_SWJ_CFG, AFIO_MAPR_SWJ_CFG_JTAGDISABLE);
	osalSysEnable();

	setupGPIO(nullptr);
	setupGPIO(&channel_A);
	setupGPIO(&channel_B);
	setupTimer(&channel_A, nullptr);
	setupSTM32();

	while (true) {
		loopSTM32();
	}
	return 0;
}
#elif defined(OPENTENS_USE_STM32_ARDUINO)
namespace std {
	void __throw_bad_function_call(void) {
		while (true) {
		}
	}
}
void setup(void) {
	__HAL_RCC_AFIO_CLK_ENABLE();
	// Disable JTAG while retaining SWD.
	__HAL_AFIO_REMAP_SWJ_NOJTAG();

	setupGPIO(nullptr);
	setupGPIO(&channel_A);
	setupGPIO(&channel_B);
	setupTimer(&channel_A, &onTimerChA);
	setupSTM32();
}
void loop(void) {
	loopSTM32();
}
#endif

#endif//OPENTENS_USE_STM32_*
