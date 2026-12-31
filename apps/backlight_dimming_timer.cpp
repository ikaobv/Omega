#include "backlight_dimming_timer.h"

BacklightDimmingTimer::BacklightDimmingTimer() :
  Timer(k_idleBeforeDimmingDuration/Timer::TickDuration)
{
}

bool BacklightDimmingTimer::fire() {
#ifndef _3DS
  /* The 3D graphs are moved without any key, and the console has its own power
   * saving mode. */
  Ion::Backlight::setBrightness(k_dimBacklightBrightness);
#endif
  return false;
}
