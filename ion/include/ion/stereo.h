#ifndef ION_STEREO_H
#define ION_STEREO_H

#include <kandinsky/color.h>
#include <kandinsky/rect.h>

/* Stereoscopic display and analog controls.
 * On platforms without a stereoscopic screen, separation() is always null and
 * show() does nothing. */

namespace Ion {
namespace Stereo {

// Position of the 3D slider: 0 when 3D is off, 1 when it is at its maximum.
float separation();

/* Give the right eye its own version of a rectangle of the screen. 'left' holds
 * the pixels already pushed to Ion::Display: wherever the display no longer
 * matches 'left' (because a pop-up was drawn on top, for instance), both eyes
 * see the display.
 * Both buffers must remain valid until hide() is called. */
void show(KDRect rect, const KDColor * left, const KDColor * right);
void hide();

/* Analog controls. All values are between -1 and 1.
 * While analog input is enabled, Ion::Events::AnalogInput is sent whenever a
 * stick is held or the 3D slider moves. */
struct Sticks {
  float rotateX;
  float rotateY;
  float zoom;
};
void setAnalogInputEnabled(bool enabled);
Sticks sticks();

/* While animation is enabled, Ion::Events::AnalogInput is also sent about 30
 * times per second. Return false if the platform can't do it. */
bool setAnimationEnabled(bool enabled);

}
}

#endif
