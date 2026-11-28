# List of all the Zetta ZD25WD20C device files.
SNORSRC := $(CHIBIOS)/os/hal/lib/complex/serial_nor/hal_serial_nor.c \
           $(CHIBIOS)/config/devices/zetta_zd25wd/hal_flash_device.c

# Required include directories
SNORINC := $(CHIBIOS)/os/hal/lib/complex/serial_nor \
           $(CHIBIOS)/config/devices/zetta_zd25wd

# Shared variables
ALLCSRC += $(SNORSRC)
ALLINC  += $(SNORINC)
