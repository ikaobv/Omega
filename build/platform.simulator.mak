USE_LIBA = 0
ION_KEYBOARD_LAYOUT = layout_B2
EPSILON_GETOPT = 1

SFLAGS += -fPIE

TARGET ?= $(HOST)

BUILD_DIR := $(BUILD_DIR)/$(TARGET)

include build/platform.simulator.$(TARGET).mak

# Set by the targets whose screen is wider than the one of the calculators
ifdef ION_DISPLAY_WIDTH
  SFLAGS += -DION_DISPLAY_WIDTH=$(ION_DISPLAY_WIDTH)
endif
