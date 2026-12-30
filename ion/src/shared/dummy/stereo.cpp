#include <ion/stereo.h>

namespace Ion {
namespace Stereo {

float separation() {
  return 0.0f;
}

void show(KDRect rect, const KDColor * left, const KDColor * right) {
}

void hide() {
}

void setAnalogInputEnabled(bool enabled) {
}

Sticks sticks() {
  return {0.0f, 0.0f, 0.0f};
}

bool setAnimationEnabled(bool enabled) {
  return false;
}

}
}
