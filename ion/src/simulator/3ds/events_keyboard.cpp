#include "main.h"
#include "platform.h"
#include "stereo.h"
#include "touch_keyboard.h"
#include "driver/common.h"

#include <assert.h>
#include <ion/events.h>
#include <string.h>

#include <3ds.h>

static bool was_plugged = false;

namespace Ion {
namespace Events {


Event getPlatformEvent() {
  Event result = None;

  if (!aptMainLoop()) {
    Simulator::Main::requestExit();
  }
  if (Simulator::Main::isExitRequested()) {
    return Termination;
  }
  
  if (Ion::Simulator::CommonDriver::isPlugged() && !was_plugged) {
    was_plugged = true;
    return USBPlug;
  }
  
  if (!Ion::Simulator::CommonDriver::isPlugged() && was_plugged) {
    was_plugged = false;
  }
  

  result = Simulator::TouchKeyboard::popPendingEvent();
  if (result != None) {
    return result;
  }

  if (Simulator::Stereo::popPendingInput()) {
    result = AnalogInput;
  }
  
  return result;
}

}
}
