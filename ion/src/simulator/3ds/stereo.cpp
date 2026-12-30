#include "stereo.h"
#include "main.h"
#include <ion/stereo.h>
#include <3ds.h>
#include <algorithm>
#include <cmath>

static bool sHasCStick = false;
static bool sAnalogInputEnabled = false;
static bool sPendingInput = false;
static bool sAnimationEnabled = false;
static u64 sLastFrameTime = 0;
static float sLastSeparation = 0.0f;

static KDRect sRect = KDRectZero;
static const KDColor * sLeft = nullptr;
static const KDColor * sRight = nullptr;

static float normalizedAxis(int value) {
  constexpr int k_deadZone = 20;
  constexpr int k_maximum = 150;
  if (std::abs(value) <= k_deadZone) {
    return 0.0f;
  }
  float magnitude = std::min(1.0f, static_cast<float>(std::abs(value) - k_deadZone) / (k_maximum - k_deadZone));
  return value > 0 ? magnitude : -magnitude;
}

namespace Ion {
namespace Stereo {

float separation() {
  return osGet3DSliderState();
}

void show(KDRect rect, const KDColor * left, const KDColor * right) {
  sRect = rect;
  sLeft = left;
  sRight = right;
  Simulator::Main::setNeedsRefresh();
}

void hide() {
  sLeft = nullptr;
  sRight = nullptr;
  Simulator::Main::setNeedsRefresh();
}

void setAnalogInputEnabled(bool enabled) {
  sAnalogInputEnabled = enabled;
  sPendingInput = false;
  sLastSeparation = separation();
}

bool setAnimationEnabled(bool enabled) {
  sAnimationEnabled = enabled;
  return true;
}

Sticks sticks() {
  circlePosition circle;
  hidCircleRead(&circle);
  Sticks result = {normalizedAxis(circle.dx), normalizedAxis(circle.dy), 0.0f};
  if (sHasCStick) {
    irrstCstickRead(&circle);
    result.zoom = normalizedAxis(circle.dy);
  }
  return result;
}

}
}

namespace Ion {
namespace Simulator {
namespace Stereo {

void init() {
  // The C-stick only exists on New 3DS models
  bool isNew3DS = false;
  APT_CheckNew3DS(&isNew3DS);
  sHasCStick = isNew3DS && R_SUCCEEDED(irrstInit());
}

void quit() {
  if (sHasCStick) {
    irrstExit();
    sHasCStick = false;
  }
}

bool isShown() {
  return sRight != nullptr;
}

KDRect rect() {
  return sRect;
}

const KDColor * leftPixels() {
  return sLeft;
}

const KDColor * rightPixels() {
  return sRight;
}

void scan() {
  if (!sAnalogInputEnabled) {
    return;
  }
  if (sHasCStick) {
    irrstScanInput();
  }
  Ion::Stereo::Sticks s = Ion::Stereo::sticks();
  float separation = Ion::Stereo::separation();
  bool sliderMoved = std::fabs(separation - sLastSeparation) > 0.01f
    || ((separation == 0.0f) != (sLastSeparation == 0.0f));
  if (sliderMoved || s.rotateX != 0.0f || s.rotateY != 0.0f || s.zoom != 0.0f) {
    sLastSeparation = separation;
    sPendingInput = true;
  }
  constexpr u64 k_frameDuration = 30; // Milliseconds
  if (sAnimationEnabled && osGetTime() - sLastFrameTime >= k_frameDuration) {
    sLastFrameTime = osGetTime();
    sPendingInput = true;
  }
}

bool hasPendingInput() {
  return sPendingInput;
}

bool popPendingInput() {
  bool result = sPendingInput;
  sPendingInput = false;
  return result;
}

}
}
}
