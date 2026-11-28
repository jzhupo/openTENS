#include "hal.h"

/*
 * Application entry point.
 */
int main(void) {

  /*
   * System initializations.
   * - HAL initialization, this also initializes the configured device drivers
   *   and performs the board-specific initializations.
   */
  halInit();

  /*
   * Enabling interrupts, initialization done.
   */
  osalSysEnable();

  /*
   * Normal main() thread activity, in this demo it just performs
   * a shell respawn upon its termination.
   */
  while (true) {
    palSetPad(GPIOC, GPIOC_LED);       /* Orange.  */
    osalThreadSleepMilliseconds(500);
    palClearPad(GPIOC, GPIOC_LED);     /* Orange.  */
    osalThreadSleepMilliseconds(500);
  }
}
