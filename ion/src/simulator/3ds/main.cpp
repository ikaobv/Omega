#include "main.h"
#include "display.h"
#include "platform.h"
#include "stereo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include <ion.h>
#include <ion/timing.h>
#include <ion/events.h>

#include <3ds.h>

#include "driver/backlight.h"
#include "driver/common.h"

uint64_t Ion::Timing::millis() {
  return osGetTime();
}

void Ion::Timing::msleep(uint32_t ms) {
  // svcSleepThread takes nanoseconds
  svcSleepThread(static_cast<s64>(ms) * 1000000);
}

int main(int argc, char * argv[]) {
  Ion::Simulator::Main::init();

  std::vector<const char *> arguments(argv, argv + argc);
  if (arguments.empty()) {
    /* There are no arguments when launched from the HOME menu, and ion_main
     * skips the first one. */
    arguments.push_back("omega");
  }

  const char * language = IonSimulatorGetLanguageCode();
  if (language != nullptr) {
    arguments.push_back("--language");
    arguments.push_back(language);
  }

  ion_main(arguments.size(), &arguments[0]);
  Ion::Simulator::Main::quit();

  return 0;
}

namespace Ion {
namespace Simulator {
namespace Main {

static bool sNeedsRefresh = false;
static bool sExitRequested = false;

void init() {
  // Run at 804 MHz with the L2 cache on New 3DS. No effect on other models.
  osSetSpeedupEnable(true);
  gfxInitDefault();
  cfguInit();
  Ion::Simulator::CommonDriver::init();
  ptmuInit();
  BacklightDriver::init();
  Stereo::init();
  relayout();
}

void relayout() {
  int windowWidth = 800;
  int windowHeight = 240;

  // Keep original aspect ration in screen_only mode.
  /*
  float scale = (float)(Ion::Display::Width) / (float)(Ion::Display::Height);
  if ((float)(windowHeight) * scale > float(windowWidth)) {
    sScreenRect.w = windowWidth;
    sScreenRect.h = (int)((float)(windowWidth) / scale);
  } else {
    sScreenRect.w = (int)((float)(windowHeight) * scale);
    sScreenRect.h = windowHeight;
  }

  sScreenRect.x = (windowWidth - sScreenRect.w) / 2;
  sScreenRect.y = (windowHeight - sScreenRect.h) / 2;
  */

  setNeedsRefresh();
}

void setNeedsRefresh() {
  sNeedsRefresh = true;
}

void refresh() {
  if (!sNeedsRefresh) {
    return;
  }

  Display::draw();
  
  sNeedsRefresh = false;
}

void requestExit() {
  sExitRequested = true;
}

bool isExitRequested() {
  return sExitRequested;
}

void quit() {
  BacklightDriver::quit();
  Stereo::quit();
  ptmuExit();
  cfguExit();
  Ion::Simulator::CommonDriver::deinit();
  gfxExit();
}

}
}
}

