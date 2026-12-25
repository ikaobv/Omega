#include "value.h"
#include <apps/shared/poincare_helpers.h>
#include <poincare/integer.h>
#include <algorithm>
#include <assert.h>
#include <cmath>

using namespace Poincare;
using namespace Shared;

namespace Matrices {

constexpr int Value::k_textSize;
constexpr int Value::k_numberOfDigits;
constexpr int64_t Value::k_limit;

static int64_t gcd(int64_t a, int64_t b) {
  a = a < 0 ? -a : a;
  b = b < 0 ? -b : b;
  while (b != 0) {
    int64_t r = a % b;
    a = b;
    b = r;
  }
  return a;
}

static bool multiply(int64_t a, int64_t b, int64_t * result) {
  // This limit leaves room to add two products
  constexpr int64_t limit = INT64_MAX / 2;
  int64_t absoluteB = b < 0 ? -b : b;
  if (absoluteB != 0 && (a < 0 ? -a : a) > limit / absoluteB) {
    return false;
  }
  *result = a * b;
  return true;
}

Value Value::Fraction(int64_t numerator, int64_t denominator) {
  assert(denominator != 0);
  int64_t divisor = gcd(numerator, denominator);
  if (denominator < 0) {
    divisor = -divisor;
  }
  Value result(numerator / divisor);
  result.m_denominator = denominator / divisor;
  if (result.m_numerator > k_limit || result.m_numerator < -k_limit || result.m_denominator > k_limit) {
    return Approximation(result.approximation());
  }
  return result;
}

Value Value::Approximation(double value) {
  if (value == 0.0) {
    return Value(0);
  }
  Value result;
  result.m_approximation = value;
  result.m_denominator = 0;
  return result;
}

static bool readInteger(const char ** text, int64_t limit, int64_t * result) {
  const char * c = *text;
  if (*c < '0' || *c > '9') {
    return false;
  }
  *result = 0;
  while (*c >= '0' && *c <= '9') {
    *result = 10 * *result + (*c - '0');
    if (*result > limit) {
      return false;
    }
    c++;
  }
  *text = c;
  return true;
}

Value Value::Parse(const char * text, Context * context) {
  Expression e = PoincareHelpers::ParseAndSimplify(text, context);
  if (!e.isUninitialized()) {
    constexpr int bufferSize = 2 * k_textSize;
    char buffer[bufferSize];
    int length = PoincareHelpers::Serialize(e, buffer, bufferSize);
    if (length < bufferSize - 1) {
      const char * c = buffer;
      bool negative = *c == '-';
      c += negative;
      int64_t numerator = 0;
      int64_t denominator = 1;
      if (readInteger(&c, k_limit, &numerator)
          && (*c != '/' || (readInteger(&(++c), k_limit, &denominator) && denominator != 0))
          && *c == 0)
      {
        return Fraction(negative ? -numerator : numerator, denominator);
      }
    }
  }
  return Approximation(PoincareHelpers::ApproximateToScalar<double>(text, context));
}

bool Value::isUndefined() const {
  return !isExact() && !std::isfinite(m_approximation);
}

Value Value::opposite() const {
  if (!isExact()) {
    return Approximation(-m_approximation);
  }
  Value result = *this;
  result.m_numerator = -m_numerator;
  return result;
}

Value Value::inverse() const {
  assert(!isZero());
  return isExact() ? Fraction(m_denominator, m_numerator) : Approximation(1.0 / m_approximation);
}

Value Value::operator+(const Value & other) const {
  if (isZero()) {
    return other;
  }
  if (other.isZero()) {
    return *this;
  }
  if (isExact() && other.isExact()) {
    int64_t divisor = gcd(m_denominator, other.m_denominator);
    int64_t a, b, denominator;
    if (multiply(m_numerator, other.m_denominator / divisor, &a)
        && multiply(other.m_numerator, m_denominator / divisor, &b)
        && multiply(m_denominator / divisor, other.m_denominator, &denominator))
    {
      return Fraction(a + b, denominator);
    }
  }
  double a = approximation();
  double b = other.approximation();
  double sum = a + b;
  // What remains when the terms cancel out is only a rounding error
  constexpr double precision = 1e-13;
  if (std::fabs(sum) < precision * std::max(std::fabs(a), std::fabs(b))) {
    return Value(0);
  }
  return Approximation(sum);
}

Value Value::operator*(const Value & other) const {
  if (isZero() || other.isZero()) {
    return Value(0);
  }
  if (isExact() && other.isExact()) {
    // Simplify first to keep the products small
    int64_t d1 = gcd(m_numerator, other.m_denominator);
    int64_t d2 = gcd(other.m_numerator, m_denominator);
    int64_t numerator, denominator;
    if (multiply(m_numerator / d1, other.m_numerator / d2, &numerator)
        && multiply(m_denominator / d2, other.m_denominator / d1, &denominator))
    {
      return Fraction(numerator, denominator);
    }
  }
  return Approximation(approximation() * other.approximation());
}

static int serializeInteger(int64_t i, char * buffer, int bufferSize) {
  char digits[20];
  int numberOfDigits = 0;
  bool negative = i < 0;
  i = negative ? -i : i;
  do {
    digits[numberOfDigits++] = '0' + i % 10;
    i /= 10;
  } while (i > 0);
  assert(numberOfDigits + negative < bufferSize);
  int length = 0;
  if (negative) {
    buffer[length++] = '-';
  }
  while (numberOfDigits > 0) {
    buffer[length++] = digits[--numberOfDigits];
  }
  buffer[length] = 0;
  return length;
}

int Value::serialize(char * buffer, int bufferSize, int numberOfSignificantDigits) const {
  assert(bufferSize >= k_textSize);
  if (!isExact()) {
    return serializeApproximation(buffer, bufferSize, numberOfSignificantDigits);
  }
  int length = serializeInteger(m_numerator, buffer, bufferSize);
  if (m_denominator != 1) {
    buffer[length++] = '/';
    length += serializeInteger(m_denominator, buffer + length, bufferSize - length);
  }
  return length;
}

int Value::serializeApproximation(char * buffer, int bufferSize, int numberOfSignificantDigits) const {
  return PoincareHelpers::ConvertFloatToTextWithDisplayMode<double>(approximation(), buffer, bufferSize, numberOfSignificantDigits, Preferences::PrintFloatMode::Decimal);
}

}
