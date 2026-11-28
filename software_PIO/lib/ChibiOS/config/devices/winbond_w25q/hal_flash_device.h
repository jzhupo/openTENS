/**
 * @file    hal_flash_device.h
 * @brief   Winbond W25Q128JVSIQ serial flash driver header.
 *
 * @addtogroup WINBOND_W25Q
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
/* MSB first, SPI Mode 0 or Mode 3. Fast modes: 104MHz at 2.7V,
   133MHz at 3.0V. The bus configuration must set the actual clock. */
#define W25Q_MAX_FAST_FREQUENCY             104000000U
#define W25Q_MAX_FAST_FREQUENCY_3V          133000000U
#define W25Q_READ_NORMAL                    0U
#define W25Q_READ_FAST                      1U
#define W25Q_READ_DUAL_OUTPUT               2U
#define W25Q_READ_DUAL_IO                   3U
#define W25Q_READ_QUAD_OUTPUT               4U
#define W25Q_READ_QUAD_IO                   5U
/* Dummy values count clocks after the address and optional mode byte. */
#define W25Q_FAST_READ_DUMMY_CYCLES         8U
#define W25Q_DUAL_OUTPUT_DUMMY_CYCLES       8U
#define W25Q_DUAL_IO_DUMMY_CYCLES           0U
#define W25Q_QUAD_OUTPUT_DUMMY_CYCLES       8U
#define W25Q_QUAD_IO_DUMMY_CYCLES           4U
/* FxH mode byte keeps each I/O read transaction instruction-prefixed. */
#define W25Q_IO_MODE_BYTE                   0xFFU
#define W25Q_POWER_UP_WAIT_US               20U
#define W25Q_POWER_UP_WRITE_WAIT_MS         5U
#define W25Q_RELEASE_POWER_DOWN_WAIT_US     3U
#define W25Q_STATUS_WRITE_MAX_MS            15U
#define W25Q_STATUS_VOLATILE_WRITE_WAIT_NS  50U
#define W25Q_PAGE_PROGRAM_MAX_MS            3U
#define W25Q_SECTOR_ERASE_MAX_MS            400U
#define W25Q_CHIP_ERASE_MAX_MS              200000U
/** @} */

/**
 * @name    Device identification
 * @{
 */
#define W25Q_MANUFACTURER_ID                0xEFU
#define W25Q_MEMORY_TYPE_ID                 0x40U
#define W25Q_CAPACITY_ID                    0x18U
/** @} */

/**
 * @name    Command codes, SPI mode
 * @{
 */
#define W25Q_CMD_READ                       0x03U
#define W25Q_CMD_FAST_READ                  0x0BU
#define W25Q_CMD_DUAL_OUTPUT_READ           0x3BU
#define W25Q_CMD_DUAL_IO_READ               0xBBU
#define W25Q_CMD_QUAD_OUTPUT_READ           0x6BU
#define W25Q_CMD_QUAD_IO_READ               0xEBU
#define W25Q_CMD_QUAD_PAGE_PROGRAM          0x32U
#define W25Q_CMD_READ_STATUS_REGISTER_2     0x35U
#define W25Q_CMD_PAGE_PROGRAM               0x02U
#define W25Q_CMD_WRITE_ENABLE               0x06U
#define W25Q_CMD_VOLATILE_STATUS_WRITE_ENABLE 0x50U
#define W25Q_CMD_WRITE_STATUS_REGISTER      0x01U
#define W25Q_CMD_WRITE_STATUS_REGISTER_2    0x31U
#define W25Q_CMD_WRITE_STATUS_REGISTER_3    0x11U
#define W25Q_CMD_READ_STATUS_REGISTER       0x05U
#define W25Q_CMD_READ_STATUS_REGISTER_3     0x15U
#define W25Q_CMD_SECTOR_ERASE               0x20U
#define W25Q_CMD_BULK_ERASE                 0xC7U
#define W25Q_CMD_READ_ID                    0x9FU
#define W25Q_CMD_RELEASE_POWER_DOWN         0xABU
#define W25Q_CMD_READ_SFDP                  0x5AU
/** @} */

/**
 * @name    Status register bits
 * @{
 */
#define W25Q_STATUS_BUSY                    0x01U
#define W25Q_STATUS_WRITE_ENABLE            0x02U
#define W25Q_STATUS_BLOCK_PROTECT           0x1CU
#define W25Q_STATUS_TOP_BOTTOM              0x20U
#define W25Q_STATUS_SECTOR_PROTECT          0x40U
#define W25Q_STATUS_REGISTER_PROTECT        0x80U
#define W25Q_STATUS_2_SRL                   0x01U
#define W25Q_STATUS_2_QE                    0x02U
#define W25Q_STATUS_2_LB1                   0x08U
#define W25Q_STATUS_2_LB2                   0x10U
#define W25Q_STATUS_2_LB3                   0x20U
#define W25Q_STATUS_2_CMP                   0x40U
#define W25Q_STATUS_2_SUSPEND               0x80U
/* LB1-LB3 are OTP: once set they cannot be cleared. Preserve SRL and LB
   when changing QE. W25Q128JVSIQ has QE factory-fixed to one. */
/* Non-volatile status writes use 06H then 01H/31H/11H and poll BUSY
   for up to 15ms. Volatile writes use 50H then 01H/31H/11H, leave WEL
   and BUSY zero, and take tSHSL2 (50ns); reset restores non-volatile bits. */
/** @} */

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @brief   Enables yielding during program status polling.
 */
#if !defined(W25Q_NICE_WAITING) || defined(__DOXYGEN__)
#define W25Q_NICE_WAITING                   TRUE
#endif

/**
 * @brief   Page program timeout, including margin above the 3ms device maximum.
 */
#if !defined(W25Q_PROGRAM_TIMEOUT) || defined(__DOXYGEN__)
#define W25Q_PROGRAM_TIMEOUT                5U
#endif

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/* Multiline modes require WSPI. SIQ has QE factory-fixed to one;
   initialization verifies QE without writing status or OTP lock bits. */
#if !defined(W25Q_READ_MODE)
#define W25Q_READ_MODE                      W25Q_READ_NORMAL
#endif

#if !defined(W25Q_QUAD_PROGRAM)
#define W25Q_QUAD_PROGRAM                   FALSE
#endif

#if W25Q_READ_MODE > W25Q_READ_QUAD_IO
#error "invalid W25Q_READ_MODE"
#endif

#if (SNOR_BUS_DRIVER == SNOR_BUS_DRIVER_SPI) && \
    ((W25Q_READ_MODE >= W25Q_READ_DUAL_OUTPUT) || W25Q_QUAD_PROGRAM)
#error "Dual/Quad operations require the WSPI bus driver"
#endif

#if W25Q_READ_MODE == W25Q_READ_NORMAL
#define W25Q_MAX_SPI_FREQUENCY              50000000U
#else
#define W25Q_MAX_SPI_FREQUENCY              W25Q_MAX_FAST_FREQUENCY
#endif

#if SNOR_BUS_DRIVER == SNOR_BUS_DRIVER_WSPI
/* Status, identification, erase and ordinary program remain single-line. */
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
#error "W25Q128JVSIQ driver requires 24-bit SPI addresses"
#endif

#if SNOR_BUFFER_SIZE < 3
#error "W25Q128JVSIQ driver requires SNOR_BUFFER_SIZE >= 3"
#endif

#if W25Q_PROGRAM_TIMEOUT < W25Q_PAGE_PROGRAM_MAX_MS
#error "W25Q_PROGRAM_TIMEOUT must be at least 3ms"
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
