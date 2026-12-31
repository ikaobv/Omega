#ifndef ION_TOUCH_KEYBOARD_H
#define ION_TOUCH_KEYBOARD_H

/* A QWERTY keyboard that takes the place of the calculator keys on a touch
 * screen. Only for the platforms that define ION_TOUCH_KEYBOARD. */

namespace Ion {
namespace TouchKeyboard {

bool isShown();
void setShown(bool shown);
// Also for the calculator keys
void setDark(bool dark);

}
}

#endif
