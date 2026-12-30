
ion_src += $(addprefix ion/src/simulator/3ds/, \
  main.cpp \
  callback.cpp \
  clipboard.cpp \
  display.cpp \
  framebuffer.cpp \
  telemetry_init.cpp \
  keyboard.cpp \
  events_keyboard.cpp \
  events.cpp \
  stereo.cpp \
  touch_keyboard.cpp \
  qr_decoder.cpp \
  qr_scanner.cpp \
  driver/display.cpp \
  driver/language.cpp \
  driver/led.cpp \
  driver/usb.cpp \
  driver/battery.cpp \
  driver/common.cpp \
)

ion_src += ion/src/shared/collect_registers.cpp

SFLAGS += -DION_TOUCH_KEYBOARD=1

# The Python scripts are kept on the SD card, see apps/code/script_files.h
SFLAGS += -DION_SCRIPT_FILES=1 -DION_SCRIPT_FILES_DIRECTORY='"sdmc:/3ds/delta-integrale/scripts"'

# See ION_QR_SCANNER in build/platform.simulator.3ds.mak
SFLAGS += -DION_QR_SCANNER=1
ion_src += $(addprefix ion/src/external/quirc/, \
  decode.c \
  identify.c \
  quirc.c \
  version_db.c \
)

# Remove the dummy drivers and the SDL simulator files that are re-implemented
# for the 3DS.
sdl_simu_needs_to_be_removed += $(addprefix ion/src/shared/dummy/, \
  battery.cpp \
  display.cpp \
  led.cpp \
  stereo.cpp \
  usb.cpp \
)

sdl_simu_needs_to_be_removed += $(addprefix ion/src/simulator/shared/, \
  clipboard.cpp \
  display.cpp \
  events.cpp \
  events_platform.cpp \
  framebuffer.cpp \
  keyboard.cpp \
  layout.cpp \
  main.cpp \
  timing.cpp \
  window.cpp \
)

ion_src := $(filter-out $(sdl_simu_needs_to_be_removed),$(ion_src))
