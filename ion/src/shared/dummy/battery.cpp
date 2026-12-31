#include <ion/battery.h>

bool Ion::Battery::isCharging() {
  return false;
}

Ion::Battery::Charge Ion::Battery::level() {
  return Charge::FULL;
}

Ion::Battery::Percentage Ion::Battery::percentage() {
  return {100, true};
}

float Ion::Battery::voltage() {
  return 0.0f;
}
