#ifndef LAB_TEXT_H
#define LAB_TEXT_H

#include <apps/i18n.h>
#include <stddef.h>

namespace Lab {

/* A line of text built piece by piece. What does not fit is ignored, without
 * ever cutting a character. */

class Text {
public:
  static constexpr int k_size = 200;
  Text() { clear(); }
  void clear() { m_buffer[0] = 0; m_length = 0; }
  const char * text() const { return m_buffer; }
  bool isEmpty() const { return m_length == 0; }
  Text & add(const char * text);
  Text & add(I18n::Message message);
  Text & add(float value, int significantDigits = 4);
  Text & add(int value);
  // For instance "f=2.5  ", to be followed by another value
  Text & addValue(const char * name, float value, int significantDigits = 4) { return add(name).add("=").add(value, significantDigits).add("  "); }
  Text & addVector(float x, float y);
private:
  char m_buffer[k_size];
  size_t m_length;
};

}

#endif
