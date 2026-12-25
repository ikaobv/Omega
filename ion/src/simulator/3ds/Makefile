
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
  driver/display.cpp \
  driver/language.cpp \
  driver/led.cpp \
  driver/usb.cpp \
  driver/battery.cpp \
  driver/common.cpp \
)

ion_src += ion/src/shared/collect_registers.cpp

# Remove the dummies re-implemented above and the SDL simulator
ion_src := $(filter-out \
  $(addprefix ion/src/shared/dummy/, \
    battery.cpp \
    display.cpp \
    led.cpp \
    stereo.cpp \
    usb.cpp \
  ) \
  $(addprefix ion/src/simulator/shared/, \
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
  ), $(ion_src))
