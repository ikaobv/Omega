#include "text.h"
#include <apps/shared/poincare_helpers.h>
#include <poincare/print_float.h>
#include <cmath>
#include <string.h>

using namespace Poincare;

namespace Lab {

constexpr int Text::k_size;

Text & Text::add(const char * text) {
  size_t length = strlen(text);
  if (m_length + length < static_cast<size_t>(k_size)) {
    memcpy(m_buffer + m_length, text, length + 1);
    m_length += length;
  }
  return *this;
}

Text & Text::add(I18n::Message message) {
  const char * text = I18n::translate(message);
  if (text == nullptr) {
    // The runner of the automatic tests has no translations
    return add("#").add(static_cast<int>(message)).add("#");
  }
  return add(text);
}

Text & Text::add(float value, int significantDigits) {
  if (!std::isfinite(value)) {
    return add("?");
  }
  // Do not show rounding errors
  constexpr float k_smallest = 5e-5f;
  if (std::fabs(value) < k_smallest) {
    value = 0.0f;
  }
  constexpr int bufferSize = PrintFloat::k_maxFloatCharSize;
  char buffer[bufferSize];
  Shared::PoincareHelpers::ConvertFloatToTextWithDisplayMode<float>(value, buffer, bufferSize, significantDigits, Preferences::PrintFloatMode::Decimal);
  return add(buffer);
}

Text & Text::add(int value) {
  char buffer[12];
  int position = sizeof(buffer) - 1;
  buffer[position] = 0;
  unsigned int n = value < 0 ? -static_cast<unsigned int>(value) : value;
  do {
    buffer[--position] = '0' + n % 10;
    n /= 10;
  } while (n > 0);
  if (value < 0) {
    buffer[--position] = '-';
  }
  return add(buffer + position);
}

Text & Text::addVector(float x, float y) {
  return add("(").add(x, 3).add(", ").add(y, 3).add(")");
}

}
