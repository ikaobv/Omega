#ifndef ION_QR_SCANNER_H
#define ION_QR_SCANNER_H

#include <kandinsky/color.h>
#include <stddef.h>

/* Reads QR codes with the camera. Only for the platforms that define
 * ION_QR_SCANNER. */

namespace Ion {
namespace QRScanner {

// Return false if the camera can't be used
bool start();
void stop();

/* To be called often. If the camera has taken a new picture, fill 'pixels' with
 * the whole picture, resized, and return true. */
bool getPicture(KDColor * pixels, int width, int height);

/* Whether there is something like a code in the last pictures, even if it can't
 * be read. */
bool hasSeenCode();

/* If a code has been read, copy its content, forget it and return its length.
 * Otherwise return 0. There may be null characters. */
size_t popCode(char * buffer, size_t bufferSize);

}
}

#endif
