/**
 * @file    hal_flash_device.h
 * @brief   Zetta ZD25WD20C serial flash driver header.
 *
 * @addtogroup ZETTA_ZD25WD
 * @{
 */

#ifndef HAL_FLASH_DEVICE_H
#define HAL_FLASH_DEVICE_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    Device capabilities
 * @{
 */
#define SNOR_DEVICE_SUPPORTS_XIP            FALSE
/* MSB first, SPI Mode 0 or Mode 3. Configure the actual clock on the bus. */
#define ZD25WD_MAX_FAST_FREQUENCY           104000000U
#define ZD25WD_READ_NORMAL                  0U
#define ZD25WD_READ_FAST                    1U
#define ZD25WD_READ_DUAL_OUTPUT             2U
#define ZD25WD_READ_DUAL_IO                 3U
/* Dummy values count clocks after the address and optional mode byte. */
#define ZD25WD_FAST_READ_DUMMY_CYCLES        8U
#define ZD25WD_DUAL_OUTPUT_DUMMY_CYCLES      8U
#define ZD25WD_DUAL_IO_DUMMY_CYCLES          0U
#define ZD25WD_POWER_UP_WAIT_US             300U
#define ZD25WD_RELEASE_POWER_DOWN_WAIT_US   8U
#define ZD25WD_PAGE_PROGRAM_MAX_MS          3U
#define ZD25WD_ERASE_MAX_MS                 20U
/** @} */

/**
 * @name    Device identification
 * @{
 */
/* Define ZD25WD_MANUFACTURER_ID to also check the optional manufacturer byte. */
#define ZD25WD_MEMORY_TYPE_ID                 0x40U
#define ZD25WD_CAPACITY_ID                    0x12U
/** @} */

/**
 * @name    Command codes, SPI mode
 * @{
 */
#define ZD25WD_CMD_READ                       0x03U
#define ZD25WD_CMD_FAST_READ                  0x0BU
#define ZD25WD_CMD_DUAL_OUTPUT_READ           0x3BU
#define ZD25WD_CMD_DUAL_IO_READ               0xBBU
#define ZD25WD_CMD_CONTINUOUS_READ_RESET      0xFFU
/* M5:M4 != 10 keeps the BBH instruction required for every transaction. */
#define ZD25WD_DUAL_IO_MODE_BYTE             0xFFU
#define ZD25WD_CMD_PAGE_PROGRAM               0x02U
#define ZD25WD_CMD_WRITE_ENABLE               0x06U
#define ZD25WD_CMD_READ_STATUS_REGISTER       0x05U
#define ZD25WD_CMD_SECTOR_ERASE               0x20U
#define ZD25WD_CMD_BULK_ERASE                 0xC7U
#define ZD25WD_CMD_READ_ID                    0x9FU
#define ZD25WD_CMD_RELEASE_POWER_DOWN         0xABU
/** @} */

/**
 * @name    Status register bits
 * @{
 */
#define ZD25WD_STATUS_BUSY                    0x01U
#define ZD25WD_STATUS_WRITE_ENABLE            0x02U
/** @} */

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @brief   Enables yielding during program status polling.
 */
#if !defined(ZD25WD_NICE_WAITING) || defined(__DOXYGEN__)
#define ZD25WD_NICE_WAITING                   TRUE
#endif

/**
 * @brief   Page program timeout, including margin above the 3ms device maximum.
 */
#if !defined(ZD25WD_PROGRAM_TIMEOUT) || defined(__DOXYGEN__)
#define ZD25WD_PROGRAM_TIMEOUT                5U
#endif

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(ZD25WD_READ_MODE)
#define ZD25WD_READ_MODE                    ZD25WD_READ_NORMAL
#endif

#if ZD25WD_READ_MODE > ZD25WD_READ_DUAL_IO
#error "invalid ZD25WD_READ_MODE"
#endif

#if (SNOR_BUS_DRIVER == SNOR_BUS_DRIVER_SPI) && \
    (ZD25WD_READ_MODE >= ZD25WD_READ_DUAL_OUTPUT)
#error "Dual operations require the WSPI bus driver"
#endif

#if ZD25WD_READ_MODE == ZD25WD_READ_NORMAL
#define ZD25WD_MAX_SPI_FREQUENCY            55000000U
#else
#define ZD25WD_MAX_SPI_FREQUENCY            ZD25WD_MAX_FAST_FREQUENCY
#endif

#if SNOR_BUS_DRIVER == SNOR_BUS_DRIVER_WSPI
/* Identification, status, erase and program remain single-line. */
#define SNOR_WSPI_CFG_CMD                   (WSPI_CFG_CMD_SIZE_8 | \
                                             WSPI_CFG_CMD_MODE_ONE_LINE)
#define SNOR_WSPI_CFG_CMD_ADDR              (SNOR_WSPI_CFG_CMD | \
                                             WSPI_CFG_ADDR_MODE_ONE_LINE | \
                                             WSPI_CFG_ADDR_SIZE_24)
#define SNOR_WSPI_CFG_CMD_DATA              (SNOR_WSPI_CFG_CMD | \
                                             WSPI_CFG_DATA_MODE_ONE_LINE)
#define SNOR_WSPI_CFG_CMD_ADDR_DATA         (SNOR_WSPI_CFG_CMD_ADDR | \
                                             WSPI_CFG_DATA_MODE_ONE_LINE)
#endif

#if SNOR_SPI_4BYTES_ADDRESS == TRUE
#error "ZD25WD20C driver requires 24-bit SPI addresses"
#endif

#if SNOR_BUFFER_SIZE < 3
#error "ZD25WD20C driver requires SNOR_BUFFER_SIZE >= 3"
#endif

#if ZD25WD_PROGRAM_TIMEOUT < ZD25WD_PAGE_PROGRAM_MAX_MS
#error "ZD25WD_PROGRAM_TIMEOUT must be at least 3ms"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if !defined(__DOXYGEN__)
extern flash_descriptor_t snor_descriptor;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void snor_device_init(SNORDriver *devp);
  flash_error_t snor_device_read(SNORDriver *devp, flash_offset_t offset,
                                 size_t n, uint8_t *rp);
  flash_error_t snor_device_program(SNORDriver *devp, flash_offset_t offset,
                                    size_t n, const uint8_t *pp);
  flash_error_t snor_device_start_erase_all(SNORDriver *devp);
  flash_error_t snor_device_start_erase_sector(SNORDriver *devp,
                                               flash_sector_t sector);
  flash_error_t snor_device_verify_erase(SNORDriver *devp,
                                         flash_sector_t sector);
  flash_error_t snor_device_query_erase(SNORDriver *devp, uint32_t *msec);
  flash_error_t snor_device_read_sfdp(SNORDriver *devp, flash_offset_t offset,
                                      size_t n, uint8_t *rp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_FLASH_DEVICE_H */

/** @} */
