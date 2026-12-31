#include <ion/keyboard.h>
#include <ion/keyboard_recorder.h>
#include "keyboard_layout.h"
#include "platform.h"
#include "main.h"
#include "stereo.h"
#include "touch_keyboard.h"

#include <3ds.h>
#include <algorithm>
#include <stdio.h>

void IonSimulatorKeyboardKeyDown(int keyNumber) {
}

void IonSimulatorKeyboardKeyUp(int keyNumber) {
}

namespace Ion {
namespace Keyboard {

bool m_heldLastFrame = false;
static bool sNextScanIsIgnored = false;
static u32 sDeferredKeys = 0;
static touchPosition sDeferredTouch = {0, 0};

/* When leaving, report the keys that interrupt a computation (OnOff) and a
 * Python script (Back), so that the run loop gets the Termination event. */
static State exitState() {
  State state;
  state.setKey(Key::OnOff);
  state.setKey(Key::Back);
  return state;
}

// Keep what has just been pressed for a following scan
static void deferInput(touchPosition touch) {
  sDeferredKeys |= hidKeysDown();
  bool isTouched = touch.px != 0 || touch.py != 0;
  if (isTouched && !m_heldLastFrame) {
    sDeferredTouch = touch;
  }
  m_heldLastFrame = isTouched;
}

/* The main thread waits for the SD card while this one runs, so they don't use
 * the variables above at the same time. */
static Thread sRecorderThread = nullptr;
static volatile bool sIsRecording = false;

static void recorderMain(void *) {
  constexpr s64 k_period = 8000000; // Nanoseconds
  while (sIsRecording) {
    hidScanInput();
    touchPosition touch;
    hidTouchRead(&touch);
    deferInput(touch);
    svcSleepThread(k_period);
  }
}

Recorder::Recorder() {
  if (sRecorderThread != nullptr) {
    return;
  }
  constexpr size_t k_stackSize = 4096;
  s32 priority = 0x30;
  svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
  sIsRecording = true;
  // It hardly works, but when it has to it can't wait for the main thread
  sRecorderThread = threadCreate(recorderMain, nullptr, k_stackSize, std::max<s32>(priority - 1, 0x19), -2, false);
}

Recorder::~Recorder() {
  if (sRecorderThread == nullptr) {
    return;
  }
  sIsRecording = false;
  threadJoin(sRecorderThread, U64_MAX);
  threadFree(sRecorderThread);
  sRecorderThread = nullptr;
  // The next scan is the first one of getEvent
  sNextScanIsIgnored = true;
}

State scan() {
  if (Simulator::Main::isExitRequested()) {
    return exitState();
  }

  Simulator::Main::refresh();
  
  hidScanInput();
  touchPosition touch;
  hidTouchRead(&touch);
  
  State state;

  /* Keys are only reported for a single scan, and getEvent ignores the keys that
   * are down during its first scan. Since an analog input makes getEvent return,
   * the next scan is always a first one: keep its keys for the following scan,
   * and hold the analog input until they have been reported. */
  if (sNextScanIsIgnored) {
    sNextScanIsIgnored = false;
    deferInput(touch);
    if (sDeferredKeys == 0 && sDeferredTouch.px == 0 && sDeferredTouch.py == 0) {
      Simulator::Stereo::scan();
      sNextScanIsIgnored = Simulator::Stereo::hasPendingInput();
    }
    return state;
  }

  if (sDeferredTouch.px != 0 || sDeferredTouch.py != 0) {
    // The touch may already be over
    touch = sDeferredTouch;
    sDeferredTouch = {0, 0};
    m_heldLastFrame = false;
  }

  if (touch.px == 0 && touch.py == 0) {
    m_heldLastFrame = false;
    Simulator::TouchKeyboard::touchUp();
  } else if (Ion::TouchKeyboard::isShown()) {
    if (m_heldLastFrame) {
      Simulator::TouchKeyboard::touchHeld();
    } else {
      m_heldLastFrame = true;
      Simulator::TouchKeyboard::touchDown(touch.px, touch.py);
    }
  } else {
    if (!m_heldLastFrame) {
      m_heldLastFrame = true;
      
      for (const KeyArea & area : k_keyAreas) {
        if (touch.px >= area.x && touch.px < area.x + area.width
         && touch.py >= area.y && touch.py < area.y + area.height)
        {
          if (area.key == Key::OnOff) {
            Simulator::Main::requestExit();
            return exitState();
          }
          state.setKey(area.key);
          break;
        }
      }
    }
  }

  u32 kDown = hidKeysDown() | sDeferredKeys;
  sDeferredKeys = 0;

  if (kDown & KEY_DUP) {
    state.setKey(Key::Up);
  }
  if (kDown & KEY_DDOWN) {
    state.setKey(Key::Down);
  }
  if (kDown & KEY_DLEFT) {
    state.setKey(Key::Left);
  }
  if (kDown & KEY_DRIGHT) {
    state.setKey(Key::Right);
  }
  if (kDown & KEY_A) {
    state.setKey(Key::OK);
  }
  if (kDown & KEY_B) {
    state.setKey(Key::Back);
  }
  if (kDown & KEY_Y) {
    state.setKey(Key::Shift);
  }
  if (kDown & KEY_X) {
    state.setKey(Key::Alpha);
  }
  if (kDown & KEY_START) {
    state.setKey(Key::Home);
  }
  if (kDown & KEY_SELECT) {
    Ion::TouchKeyboard::setShown(!Ion::TouchKeyboard::isShown());
  }
  if (kDown & KEY_L) {
    state.setKey(Key::Minus);
  }
  if (kDown & KEY_R) {
    state.setKey(Key::Plus);
  }

  if (static_cast<uint64_t>(state) == 0) {
    Simulator::Stereo::scan();
    sNextScanIsIgnored = Simulator::Stereo::hasPendingInput();
  }

  return state;
}

}
}
