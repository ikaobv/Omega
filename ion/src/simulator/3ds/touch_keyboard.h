#ifndef ION_SIMULATOR_TOUCH_KEYBOARD_H
#define ION_SIMULATOR_TOUCH_KEYBOARD_H

#include <ion/events.h>
#include <ion/touch_keyboard.h>
#include <3ds.h>

namespace Ion {
namespace Simulator {
namespace TouchKeyboard {

// The bottom screen is stored column by column, from bottom to top, in BGR
void draw(u8 * framebuffer);

// Of both keyboards
bool isDark();
// The colors have 3 bytes. White and black are swapped, red stays red.
void invertLightness(const u8 * source, u8 * destination);

/* Keys don't go through Keyboard::scan() because it can't hold every character:
 * they give an event, returned by popPendingEvent. */
void touchDown(int x, int y);
void touchHeld();
void touchUp();
Ion::Events::Event popPendingEvent();

}
}
}

#endif
