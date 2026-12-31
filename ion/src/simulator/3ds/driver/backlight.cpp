#include <ion/backlight.h>

#include <3ds.h>
#include "backlight.h"

/* gsp::Lcd changes the backlight right away, but not the settings of the
 * console: put the original value back when leaving the application. */

static constexpr u32 k_minLuminance = 0x10;
static constexpr u32 k_maxLuminance = 0xAC;
static constexpr u32 k_screens = GSPLCD_SCREEN_BOTH;

static bool sIsAvailable = false;
static u32 sConsoleLuminance = 0;
static uint8_t sBrightness = Ion::Backlight::MaxBrightness;
static bool sIsChosenByUser = false;
static aptHookCookie sHook;

static uint8_t brightnessForLuminance(u32 luminance) {
  constexpr u32 range = k_maxLuminance - k_minLuminance;
  return ((luminance - k_minLuminance) * Ion::Backlight::MaxBrightness + range / 2) / range;
}

static u32 luminanceForBrightness(uint8_t brightness) {
  return k_minLuminance + brightness * (k_maxLuminance - k_minLuminance) / Ion::Backlight::MaxBrightness;
}

static bool readConsoleLuminance() {
  // Old models can't tell it. Then, never change it.
  u32 luminance = 0;
  if (R_FAILED(GSPLCD_GetBrightness(GSPLCD_SCREEN_BOTTOM, &luminance)) || luminance < k_minLuminance || luminance > k_maxLuminance) {
    return false;
  }
  sConsoleLuminance = luminance;
  return true;
}

static void apply() {
  if (sIsAvailable && sIsChosenByUser) {
    GSPLCD_SetBrightnessRaw(k_screens, luminanceForBrightness(sBrightness));
  }
}

static void restore() {
  if (sIsAvailable && sIsChosenByUser) {
    GSPLCD_SetBrightnessRaw(k_screens, sConsoleLuminance);
  }
}

static bool hasConsoleLuminanceChanged() {
  u32 previousLuminance = sConsoleLuminance;
  return readConsoleLuminance() && sConsoleLuminance != previousLuminance;
}

static void aptHookCallback(APT_HookType hook, void *) {
  switch (hook) {
    case APTHOOK_ONSUSPEND:
      restore();
      break;
    case APTHOOK_ONRESTORE:
      // If it was changed in the HOME menu, keep that one
      if (hasConsoleLuminanceChanged()) {
        sBrightness = brightnessForLuminance(sConsoleLuminance);
        sIsChosenByUser = false;
      }
      apply();
      break;
    case APTHOOK_ONWAKEUP:
      apply();
      break;
    default:
      break;
  }
}

namespace Ion {
namespace Simulator {
namespace BacklightDriver {

void init() {
  srvSetBlockingPolicy(true); // Don't wait if there are too many sessions
  Result result = gspLcdInit();
  srvSetBlockingPolicy(false);
  if (R_FAILED(result)) {
    return;
  }
  sIsAvailable = readConsoleLuminance();
  if (!sIsAvailable) {
    gspLcdExit();
    return;
  }
  sBrightness = brightnessForLuminance(sConsoleLuminance);
  aptHook(&sHook, aptHookCallback, nullptr);
}

void quit() {
  if (sIsAvailable) {
    restore();
    aptUnhook(&sHook);
    gspLcdExit();
    sIsAvailable = false;
  }
}

}
}

namespace Backlight {

uint8_t brightness() {
  return sBrightness;
}

void setBrightness(uint8_t b) {
  // This is also called after each key
  if (b != sBrightness) {
    sBrightness = b;
    sIsChosenByUser = true;
    apply();
  }
}

void init() {
}

bool isInitialized() {
  return true;
}

void shutdown() {
}

}
}
