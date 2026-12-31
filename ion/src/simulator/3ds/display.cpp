#include "display.h"
#include "framebuffer.h"
#include "stereo.h"
#include "touch_keyboard.h"
#include <assert.h>
#include <ion/display.h>
#include <string.h>

#include "keyboard_image.h"

namespace Ion {
namespace Simulator {
namespace Display {

void* pixels;

void init() {
  // gfxSetScreenFormat(GFX_TOP, GSP_BGR8_OES);
  //  gfxSetScreenFormat(GFX_BOTTOM, GSP_BGR8_OES);
  gfxSetDoubleBuffering(GFX_BOTTOM, false);
  pixels = nullptr;
}

void quit() {
  pixels = nullptr;
}

static constexpr int k_topScreenHeight = 240;
static_assert(Ion::Display::Width == 400, "The whole width of the top screen should be used, see ION_DISPLAY_WIDTH");

// The top screen is stored column by column, from bottom to top, in BGR.
static inline u8 * topScreenPixel(u8 * framebuffer, int x, int y) {
  return framebuffer + 3 * ((k_topScreenHeight - 1 - y) + x * k_topScreenHeight);
}

static inline void writePixel(u8 * destination, KDColor color) {
  destination[0] = color.blue();
  destination[1] = color.green();
  destination[2] = color.red();
}

static void drawTopScreen(u8 * framebuffer) {
  const KDColor * source = Framebuffer::address();
  for (int x = 0; x < Ion::Display::Width; x++) {
    u8 * destination = topScreenPixel(framebuffer, x, 0);
    for (int y = 0; y < Ion::Display::Height; y++) {
      writePixel(destination, source[x + y * Ion::Display::Width]);
      destination -= 3;
    }
  }
}

static void drawRightEyeOverlay(u8 * framebuffer) {
  const KDColor * source = Framebuffer::address();
  const KDColor * left = Stereo::leftPixels();
  const KDColor * right = Stereo::rightPixels();
  KDRect rect = Stereo::rect();
  for (int i = 0; i < rect.width(); i++) {
    int x = rect.x() + i;
    u8 * destination = topScreenPixel(framebuffer, x, rect.y());
    for (int j = 0; j < rect.height(); j++) {
      int index = i + j * rect.width();
      // Skip the pixels that something else has been drawn over
      if (left[index] == source[x + (rect.y() + j) * Ion::Display::Width]) {
        writePixel(destination, right[index]);
      }
      destination -= 3;
    }
  }
}

static void drawCalculatorKeys(u8 * framebuffer) {
  if (!TouchKeyboard::isDark()) {
    memcpy(framebuffer, k_keyboardImage, sizeof(k_keyboardImage));
    return;
  }
  // Computed once, because the whole screen is drawn each time
  static u8 sDarkKeyboardImage[sizeof(k_keyboardImage)];
  static bool sIsComputed = false;
  if (!sIsComputed) {
    for (size_t i = 0; i < sizeof(k_keyboardImage); i += 3) {
      TouchKeyboard::invertLightness(k_keyboardImage + i, sDarkKeyboardImage + i);
    }
    sIsComputed = true;
  }
  memcpy(framebuffer, sDarkKeyboardImage, sizeof(sDarkKeyboardImage));
}

static u8 * drawBottomScreen() {
  u8 * framebuffer = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL);
  if (Ion::TouchKeyboard::isShown()) {
    TouchKeyboard::draw(framebuffer);
  } else {
    drawCalculatorKeys(framebuffer);
  }
  return framebuffer;
}

void drawKeyboard() {
  GSPGPU_FlushDataCache(drawBottomScreen(), sizeof(k_keyboardImage));
  // There is a single buffer: this doesn't swap it, but shows the changes
  gfxScreenSwapBuffers(GFX_BOTTOM, false);
}

void draw() {
  bool stereo = Stereo::isShown();
  if (gfxIs3D() != stereo) {
    gfxSet3D(stereo);
  }
  drawTopScreen(gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL));
  if (stereo) {
    u8 * rightEye = gfxGetFramebuffer(GFX_TOP, GFX_RIGHT, NULL, NULL);
    drawTopScreen(rightEye);
    drawRightEyeOverlay(rightEye);
  }

  drawBottomScreen();
  
  gfxFlushBuffers();
  gfxSwapBuffers();
  
  gspWaitForVBlank();
}

}
}
}
