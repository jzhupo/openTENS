#include "hal.h"

/**
 * @brief   PAL setup.
 * @details Digital I/O ports static configuration as defined in @p board.h.
 *          This variable is used by the HAL when initializing the PAL driver.
 */
#if HAL_USE_PAL || defined(__DOXYGEN__)
const PALConfig pal_default_config =
{
  .PAData = {0x00000000U, 0x44444444U, 0x44444444U},
  .PBData = {0x00000000U, 0x44444444U, 0x44444444U},
  .PCData = {0x00002000U, 0x44444444U, 0x44244444U},
  .PDData = {0x00000000U, 0x44444444U, 0x44444444U}
};
#endif

/*
 * Early initialization code.
 * This initialization must be performed just after stack setup and before
 * any other initialization.
 */
void __early_init(void) {

  stm32_clock_init();
}

/*
 * Board-specific initialization code.
 */
void boardInit(void) {
}
