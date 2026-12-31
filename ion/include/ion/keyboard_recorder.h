#ifndef ION_KEYBOARD_RECORDER_H
#define ION_KEYBOARD_RECORDER_H

namespace Ion {
namespace Keyboard {

/* While it exists, keys and touches are recorded in the background, to be
 * reported by the next scans. Without it, what is pressed and released while
 * the application is busy is lost. Don't scan the keyboard meanwhile. Only for
 * the platforms that define ION_SAVED_FILES. */

class Recorder {
public:
  Recorder();
  ~Recorder();
  Recorder(const Recorder &) = delete;
  Recorder & operator=(const Recorder &) = delete;
};

}
}

#endif
