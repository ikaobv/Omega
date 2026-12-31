#ifndef ION_BATTERY_H
#define ION_BATTERY_H

#include <stdint.h>
/*
 *
 * RAIN = External input impedance should be <= to
 * (k-0.5)/(fADC * CADC * ln(2^(n+2)) - RADC
 *
 * n = resolution = 12
 * k = number of sampling periods
 */


namespace Ion {
namespace Battery {

bool isCharging();

enum class Charge : uint8_t {
  EMPTY = 0,
  LOW = 1,
  SOMEWHERE_INBETWEEN = 2,
  FULL = 3
};
Charge level();

float voltage();

struct Percentage {
  // Between 0 and 100, or k_unknown
  int8_t value;
  // Otherwise, the battery has at least this percentage
  bool isExact;
  static constexpr int8_t k_unknown = -1;
};
Percentage percentage();

}
}

#endif
