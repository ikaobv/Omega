#include "touch_keyboard.h"
#include "display.h"
#include "events.h"
#include "main.h"
#include "qwerty_image.h"
#include "qwerty_layout.h"

#include <algorithm>
#include <assert.h>
#include <string.h>

using namespace Ion::Events;

enum class ShiftState {
  Off,
  Once,
  Locked
};

static constexpr int k_noKey = -1;
static constexpr int k_screenHeight = 240;

static bool sShown = false;
static bool sDark = false;
static ShiftState sShiftState = ShiftState::Off;
static int sPressedKey = k_noKey;
static u64 sNextRepetition = 0;
static Event sPendingEvent = None;
static u64 sPendingEventTime = 0;

static_assert(sizeof(k_qwertyImages[0]) == 320 * k_screenHeight, "The pictures should fill the bottom screen");

// The key becomes closer to gray: darker, or lighter in dark mode
static void showPressed(u8 * framebuffer, const QwertyKey & key) {
  for (int x = key.x; x < key.x + key.width; x++) {
    u8 * pixel = framebuffer + 3 * (x * k_screenHeight + k_screenHeight - key.y - key.height);
    for (int i = 0; i < 3 * key.height; i++) {
      pixel[i] = pixel[i] * 5 / 8 + (sDark ? 96 : 0);
    }
  }
}

static Event eventForText(const char * text) {
  /* When a calculator key gives the same character, use its event: the apps
   * know what to do with it. "^" isn't there because Python turns the Power
   * key into "**". */
  static constexpr Event k_eventForASCIICharAbove32[95] = {
    Space, Exclamation, DoubleQuotes, None, None, Percent, None, None,
    LeftParenthesis, RightParenthesis, Multiplication, Plus, Comma, Minus, Dot, Division,
    Zero, One, Two, Three, Four, Five, Six, Seven,
    Eight, Nine, Colon, SemiColon, Lower, Equal, Greater, Question,
    None, UpperA, UpperB, UpperC, UpperD, UpperE, UpperF, UpperG,
    UpperH, UpperI, UpperJ, UpperK, UpperL, UpperM, UpperN, UpperO,
    UpperP, UpperQ, UpperR, UpperS, UpperT, UpperU, UpperV, UpperW,
    UpperX, UpperY, UpperZ, LeftBracket, None, RightBracket, None, Underscore,
    None, LowerA, LowerB, LowerC, LowerD, LowerE, LowerF, LowerG,
    LowerH, LowerI, LowerJ, LowerK, LowerL, LowerM, LowerN, LowerO,
    LowerP, LowerQ, LowerR, LowerS, LowerT, LowerU, LowerV, LowerW,
    LowerX, LowerY, LowerZ, LeftBrace, None, RightBrace, None
  };
  if (text[1] == 0) {
    assert(text[0] >= 32 && text[0] < 127);
    Event event = k_eventForASCIICharAbove32[text[0] - 32];
    if (event != None) {
      return event;
    }
  }
  strlcpy(sharedExternalTextBuffer(), text, sharedExternalTextBufferSize);
  return ExternalText;
}

static void setPendingEvent(Event event) {
  sPendingEvent = event;
  sPendingEventTime = osGetTime();
}

namespace Ion {
namespace TouchKeyboard {

bool isShown() {
  return sShown;
}

void setShown(bool shown) {
  sShown = shown;
  sShiftState = ShiftState::Off;
  sPressedKey = k_noKey;
  sPendingEvent = None;
  Simulator::Main::setNeedsRefresh();
}

void setDark(bool dark) {
  sDark = dark;
  Simulator::Main::setNeedsRefresh();
}

}

namespace Simulator {
namespace TouchKeyboard {

bool isDark() {
  return sDark;
}

void invertLightness(const u8 * source, u8 * destination) {
  int offset = 255 - std::max(std::max(source[0], source[1]), source[2]) - std::min(std::min(source[0], source[1]), source[2]);
  for (int i = 0; i < 3; i++) {
    destination[i] = source[i] + offset;
  }
}

void draw(u8 * framebuffer) {
  const unsigned char * source = k_qwertyImages[sShiftState == ShiftState::Off ? 0 : 1];
  constexpr int k_numberOfColors = sizeof(k_qwertyPalette) / sizeof(k_qwertyPalette[0]);
  u8 palette[k_numberOfColors][3];
  for (int i = 0; i < k_numberOfColors; i++) {
    if (sDark) {
      invertLightness(k_qwertyPalette[i], palette[i]);
    } else {
      memcpy(palette[i], k_qwertyPalette[i], sizeof(palette[i]));
    }
  }
  for (size_t i = 0; i < sizeof(k_qwertyImages[0]); i++) {
    const u8 * color = palette[source[i]];
    framebuffer[3 * i] = color[0];
    framebuffer[3 * i + 1] = color[1];
    framebuffer[3 * i + 2] = color[2];
  }
  if (sPressedKey != k_noKey) {
    showPressed(framebuffer, k_qwertyKeys[sPressedKey]);
  }
  if (sShiftState == ShiftState::Locked) {
    for (const QwertyKey & key : k_qwertyKeys) {
      if (key.action == QwertyKey::Action::Shift) {
        showPressed(framebuffer, key);
      }
    }
  }
}

void touchDown(int x, int y) {
  constexpr int k_delayBeforeRepetition = 400; // Milliseconds
  sPressedKey = k_noKey;
  int numberOfKeys = sizeof(k_qwertyKeys) / sizeof(QwertyKey);
  for (int i = 0; i < numberOfKeys; i++) {
    const QwertyKey & key = k_qwertyKeys[i];
    if (x >= key.x && x < key.x + key.width && y >= key.y && y < key.y + key.height) {
      sPressedKey = i;
      break;
    }
  }
  if (sPressedKey == k_noKey) {
    return;
  }
  const QwertyKey & key = k_qwertyKeys[sPressedKey];
  // The shift of the calculator, on a button of the console, works too
  bool shift = sShiftState != ShiftState::Off || isShiftActive();
  QwertyKey::Action action = shift ? key.shiftAction : key.action;
  if (action == QwertyKey::Action::Calculator) {
    Ion::TouchKeyboard::setShown(false);
    return;
  }
  if (action == QwertyKey::Action::Shift) {
    // Press twice to lock
    sShiftState = sShiftState == ShiftState::Off ? ShiftState::Once :
      (sShiftState == ShiftState::Once ? ShiftState::Locked : ShiftState::Off);
    // Its color already shows its state
    sPressedKey = k_noKey;
    Display::drawKeyboard();
    return;
  }
  switch (action) {
    case QwertyKey::Action::Backspace:
      sNextRepetition = osGetTime() + k_delayBeforeRepetition;
      setPendingEvent(Backspace);
      break;
    case QwertyKey::Action::Toolbox:
      setPendingEvent(Toolbox);
      break;
    case QwertyKey::Action::Var:
      setPendingEvent(Var);
      break;
    case QwertyKey::Action::Space:
      setPendingEvent(Space);
      break;
    case QwertyKey::Action::Enter:
      setPendingEvent(EXE);
      break;
    default:
      assert(action == QwertyKey::Action::Text);
      setPendingEvent(eventForText(shift ? key.shiftText : key.text));
  }
  removeShift();
  if (sShiftState == ShiftState::Once) {
    sShiftState = ShiftState::Off;
  }
  Display::drawKeyboard();
}

void touchHeld() {
  constexpr int k_delayBetweenRepetitions = 60; // Milliseconds
  if (sPressedKey != k_noKey
      && k_qwertyKeys[sPressedKey].action == QwertyKey::Action::Backspace
      && osGetTime() >= sNextRepetition) {
    sNextRepetition = osGetTime() + k_delayBetweenRepetitions;
    setPendingEvent(Backspace);
  }
}

void touchUp() {
  if (sPressedKey != k_noKey) {
    sPressedKey = k_noKey;
    Display::drawKeyboard();
  }
}

Event popPendingEvent() {
  /* A computation or a script also scans the keyboard, to know if it should
   * stop. Forget what was typed during that time. */
  constexpr int k_maximalAge = 100; // Milliseconds
  Event event = sPendingEvent;
  sPendingEvent = None;
  return osGetTime() - sPendingEventTime <= k_maximalAge ? event : static_cast<Event>(None);
}

}
}
}
