#ifndef ION_SIMULATOR_STEREO_H
#define ION_SIMULATOR_STEREO_H

#include <kandinsky.h>

namespace Ion {
namespace Simulator {
namespace Stereo {

void init();
void quit();

// Right eye overlay
bool isShown();
KDRect rect();
const KDColor * leftPixels();
const KDColor * rightPixels();

// Analog input, polled once per keyboard scan
void scan();
bool hasPendingInput();
bool popPendingInput();

}
}
}

#endif
