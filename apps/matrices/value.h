#ifndef MATRICES_VALUE_H
#define MATRICES_VALUE_H

#include <poincare/context.h>
#include <stdint.h>

namespace Matrices {

/* A coefficient: an exact fraction as long as its numerator and denominator are
 * small enough, an approximation otherwise. An operation with an approximation
 * gives an approximation. */

class Value {
public:
  constexpr Value(int64_t integer = 0) : m_numerator(integer), m_denominator(1) {}
  static Value Fraction(int64_t numerator, int64_t denominator);
  static Value Approximation(double value);
  /* Read what the user typed: an exact fraction if the expression can be
   * simplified to one. The result is undefined if it is not a real number. */
  static Value Parse(const char * text, Poincare::Context * context);

  bool isExact() const { return m_denominator != 0; }
  bool isInteger() const { return m_denominator == 1; }
  bool isUndefined() const;
  bool isZero() const { return isExact() ? m_numerator == 0 : m_approximation == 0.0; }
  bool isOne() const { return isInteger() && m_numerator == 1; }
  bool isNegative() const { return isExact() ? m_numerator < 0 : m_approximation < 0.0; }
  int64_t numerator() const { return m_numerator; }
  int64_t denominator() const { return m_denominator; }
  double approximation() const { return isExact() ? static_cast<double>(m_numerator) / static_cast<double>(m_denominator) : m_approximation; }

  Value opposite() const;
  Value absoluteValue() const { return isNegative() ? opposite() : *this; }
  Value inverse() const;
  Value operator+(const Value & other) const;
  Value operator*(const Value & other) const;

  static constexpr int k_textSize = 40;
  static constexpr int k_numberOfDigits = 5;
  // Write "3", "-2/7" or "1.4142"
  int serialize(char * buffer, int bufferSize, int numberOfSignificantDigits = k_numberOfDigits) const;
  int serializeApproximation(char * buffer, int bufferSize, int numberOfSignificantDigits = k_numberOfDigits) const;
private:
  // Below this limit, a double is exact and a fraction can be displayed
  static constexpr int64_t k_limit = 1000000000000000;
  union {
    int64_t m_numerator;
    double m_approximation;
  };
  int64_t m_denominator; // 0 for an approximation
};

}

#endif
