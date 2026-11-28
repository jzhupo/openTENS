# List of all the board related files.
BOARDSRC = $(CHIBIOS)/config/boards/BLUEPILL_F103C6/board.c

# Required include directories
BOARDINC = $(CHIBIOS)/config/boards/BLUEPILL_F103C6

# Shared variables
ALLCSRC += $(BOARDSRC)
ALLINC += $(BOARDINC)
