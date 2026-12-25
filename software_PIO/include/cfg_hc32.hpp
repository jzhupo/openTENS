#pragma once

// 通道A boost PWM
constexpr GpioPortPin_t BOOST_A_PIN = {
	.port = GpioPortA,
	.pos  = GpioPin0,
};

// 通道A H桥正向
constexpr GpioPortPin_t IN1_A_PIN = {
	.port = GpioPortA,
	.pos  = GpioPin11,
};

// 通道A H桥反向
constexpr GpioPortPin_t IN2_A_PIN = {
	.port = GpioPortA,
	.pos  = GpioPin12,
};

constexpr GpioPortPin_t BOOST_B_PIN = {
	.port = GpioPortA,
	.pos  = GpioPin1,
};

constexpr GpioPortPin_t IN1_B_PIN = {
	.port = GpioPortA,
	.pos  = GpioPin2,
};

constexpr GpioPortPin_t IN2_B_PIN = {
	.port = GpioPortA,
	.pos  = GpioPin3,
};
