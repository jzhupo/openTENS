# List of all the Winbond W25Q128JVSIQ device files.
SNORSRC := $(CHIBIOS)/os/hal/lib/complex/serial_nor/hal_serial_nor.c \
           $(CHIBIOS)/config/devices/winbond_w25q/hal_flash_device.c

# Required include directories
SNORINC := $(CHIBIOS)/os/hal/lib/complex/serial_nor \
           $(CHIBIOS)/config/devices/winbond_w25q

# Shared variables
ALLCSRC += $(SNORSRC)
ALLINC  += $(SNORINC)
