/**
 * @file    hal_flash_device.c
 * @brief   Zetta ZD25WD20C serial flash driver code.
 *
 * @addtogroup ZETTA_ZD25WD
 * @{
 */

#include "hal.h"
#include "hal_serial_nor.h"

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#define FLASH_SIZE                          (256U * 1024U)
#define PAGE_SIZE                           256U
#define PAGE_MASK                           (PAGE_SIZE - 1U)
#define SECTOR_SIZE                         4096U

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   ZD25WD20C descriptor, populated after successful identification.
 */
flash_descriptor_t snor_descriptor = {
  .attributes       = FLASH_ATTR_ERASED_IS_ONE | FLASH_ATTR_REWRITABLE,
  .page_size        = PAGE_SIZE,
  .sectors_count    = 0U,
  .sectors          = NULL,
  .sectors_size     = SECTOR_SIZE,
  .address          = 0U,
  .size             = 0U
};

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

static flash_error_t zd25wd_poll_status(SNORDriver *devp) {
  systime_t start = osalOsGetSystemTimeX();

  do {
#if ZD25WD_NICE_WAITING == TRUE
    osalThreadSleepMilliseconds(1);
#endif
    /* Read status command.*/
    bus_cmd_receive(devp->config->busp, ZD25WD_CMD_READ_STATUS_REGISTER,
                    1U, devp->nocache->buf);
    if ((devp->nocache->buf[0] & ZD25WD_STATUS_BUSY) == 0U) {
      return FLASH_NO_ERROR;
    }
  } while (osalTimeDiffX(start, osalOsGetSystemTimeX()) <
           OSAL_MS2I(ZD25WD_PROGRAM_TIMEOUT));

  return FLASH_ERROR_PROGRAM;
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

void snor_device_init(SNORDriver *devp) {

  snor_descriptor.size = 0U;
  snor_descriptor.sectors_count = 0U;

  /* Wait for power-up, then release deep power-down before reading ID.*/
  /* Add one tick so tick phase cannot shorten the specified minimum wait. */
  osalThreadSleep(OSAL_US2I(ZD25WD_POWER_UP_WAIT_US) + 1U);
  bus_cmd(devp->config->busp, ZD25WD_CMD_RELEASE_POWER_DOWN);
  osalThreadSleep(OSAL_US2I(ZD25WD_RELEASE_POWER_DOWN_WAIT_US) + 1U);
  bus_cmd_receive(devp->config->busp, ZD25WD_CMD_READ_ID,
                  3U, devp->nocache->buf);

  /* Leave the descriptor empty on mismatch so setupFlash() can fail.*/
  if (
#if defined(ZD25WD_MANUFACTURER_ID)
      devp->nocache->buf[0] == ZD25WD_MANUFACTURER_ID &&
#endif
      devp->nocache->buf[1] == ZD25WD_MEMORY_TYPE_ID &&
      devp->nocache->buf[2] == ZD25WD_CAPACITY_ID) {
    snor_descriptor.size = FLASH_SIZE;
    snor_descriptor.sectors_count = FLASH_SIZE / SECTOR_SIZE;
  }
}

flash_error_t snor_device_read(SNORDriver *devp, flash_offset_t offset,
                               size_t n, uint8_t *rp) {

#if ZD25WD_READ_MODE == ZD25WD_READ_NORMAL
  bus_cmd_addr_receive(devp->config->busp, ZD25WD_CMD_READ, offset, n, rp);
#elif ZD25WD_READ_MODE == ZD25WD_READ_FAST
  bus_cmd_addr_dummy_receive(devp->config->busp, ZD25WD_CMD_FAST_READ,
                             offset, ZD25WD_FAST_READ_DUMMY_CYCLES, n, rp);
#else
  wspi_command_t *cmdp = &devp->nocache->cmd;

  cmdp->addr = offset;
  cmdp->alt = ZD25WD_DUAL_IO_MODE_BYTE;
#if ZD25WD_READ_MODE == ZD25WD_READ_DUAL_OUTPUT
  cmdp->cfg = SNOR_WSPI_CFG_CMD_ADDR | WSPI_CFG_DATA_MODE_TWO_LINES;
  cmdp->cmd = ZD25WD_CMD_DUAL_OUTPUT_READ;
  cmdp->dummy = ZD25WD_DUAL_OUTPUT_DUMMY_CYCLES;
#else
  /* BBH: dual-line address, mode byte (four clocks), then data without
     extra dummy clocks. The mode byte disables continuous read.*/
  cmdp->cfg = SNOR_WSPI_CFG_CMD | WSPI_CFG_ADDR_MODE_TWO_LINES |
              WSPI_CFG_ADDR_SIZE_24 | WSPI_CFG_ALT_MODE_TWO_LINES |
              WSPI_CFG_ALT_SIZE_8 | WSPI_CFG_DATA_MODE_TWO_LINES;
  cmdp->cmd = ZD25WD_CMD_DUAL_IO_READ;
  cmdp->dummy = ZD25WD_DUAL_IO_DUMMY_CYCLES;
#endif
  wspiReceive(devp->config->busp, cmdp, n, rp);
#endif

  return FLASH_NO_ERROR;
}

flash_error_t snor_device_program(SNORDriver *devp, flash_offset_t offset,
                                  size_t n, const uint8_t *pp) {

  /* Data is programmed page by page.*/
  while (n > 0U) {
    flash_error_t err;

    /* Data size that can be written in a single program page operation.*/
    size_t chunk = (size_t)(((offset | PAGE_MASK) + 1U) - offset);
    if (chunk > n) {
      chunk = n;
    }

    /* Enabling write operation.*/
    bus_cmd(devp->config->busp, ZD25WD_CMD_WRITE_ENABLE);

    /* Page program command.*/
    bus_cmd_addr_send(devp->config->busp, ZD25WD_CMD_PAGE_PROGRAM, offset,
                      chunk, pp);

    /* Wait for status and check errors.*/
    err = zd25wd_poll_status(devp);
    if (err != FLASH_NO_ERROR) {
      return err;
    }
    /* Next page.*/
    offset += chunk;
    pp     += chunk;
    n      -= chunk;
  }

  return FLASH_NO_ERROR;
}

flash_error_t snor_device_start_erase_all(SNORDriver *devp) {

  /* Enabling write operation.*/
  bus_cmd(devp->config->busp, ZD25WD_CMD_WRITE_ENABLE);

  /* Bulk erase command.*/
  bus_cmd(devp->config->busp, ZD25WD_CMD_BULK_ERASE);

  return FLASH_NO_ERROR;
}

flash_error_t snor_device_start_erase_sector(SNORDriver *devp,
                                             flash_sector_t sector) {
  flash_offset_t offset = (flash_offset_t)(sector * SECTOR_SIZE);

  /* Enabling write operation.*/
  bus_cmd(devp->config->busp, ZD25WD_CMD_WRITE_ENABLE);

  /* Sector erase command.*/
  bus_cmd_addr(devp->config->busp, ZD25WD_CMD_SECTOR_ERASE, offset);

  return FLASH_NO_ERROR;
}

flash_error_t snor_device_verify_erase(SNORDriver *devp,
                                       flash_sector_t sector) {
  flash_offset_t offset;
  size_t n;

  /* Read command.*/
  offset = (flash_offset_t)(sector * SECTOR_SIZE);
  n = SECTOR_SIZE;
  while (n > 0U) {
    uint8_t *p;
    size_t chunk = n < SNOR_BUFFER_SIZE ? n : SNOR_BUFFER_SIZE;

    snor_device_read(devp, offset, chunk, devp->nocache->buf);

    /* Checking for erased state of current buffer.*/
    for (p = devp->nocache->buf; p < &devp->nocache->buf[chunk]; p++) {
      if (*p != 0xFFU) {
        return FLASH_ERROR_VERIFY;
      }
    }

    offset += chunk;
    n -= chunk;
  }

  return FLASH_NO_ERROR;
}

flash_error_t snor_device_query_erase(SNORDriver *devp, uint32_t *msec) {

  /* Read status register.*/
  bus_cmd_receive(devp->config->busp, ZD25WD_CMD_READ_STATUS_REGISTER,
                  1U, devp->nocache->buf);

  /* If the WIP bit is one (busy), the operation is still in progress.*/
  if ((devp->nocache->buf[0] & ZD25WD_STATUS_BUSY) != 0U) {
    /* Recommended delay before polling again.*/
    if (msec != NULL) {
      *msec = 1U;
    }
    return FLASH_BUSY_ERASING;
  }

  return FLASH_NO_ERROR;
}

flash_error_t snor_device_read_sfdp(SNORDriver *devp, flash_offset_t offset,
                                   size_t n, uint8_t *rp) {

  /* The ZD25WD20C command table does not define an SFDP read command. */
  (void)devp;
  (void)offset;
  (void)n;
  (void)rp;
  return FLASH_ERROR_UNIMPLEMENTED;
}

/** @} */
