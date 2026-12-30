#ifndef LAB_FORMULA_H
#define LAB_FORMULA_H

#include <poincare/context.h>
#include <poincare/expression.h>
#include <complex>
#include <stdint.h>

namespace Lab {

/* A formula typed by the user, translated to a list of instructions so that it
 * can be evaluated thousands of times per frame. Angles are always in radians:
 * derivatives make no sense otherwise.
 *
 * The variables are single letters. A name made of several of them, such as xy,
 * is a product. Any other name has to be a variable stored by the user. */

class Formula {
public:
  Formula() : m_numberOfInstructions(0) {}
  // Return false, and be undefined everywhere, if the text is not supported
  bool parse(const char * text, const char * variables, Poincare::Context * context);
  bool isDefined() const { return m_numberOfInstructions > 0; }
  // The values are in the order of the variables given to parse
  float evaluate(const float * values) const { return execute<float>(values); }
  std::complex<float> evaluate(std::complex<float> value) const { return execute<std::complex<float>>(&value); }
private:
  enum class Operation : uint8_t {
    // These add a value to the stack
    Constant,
    ImaginaryUnit,
    Variable,
    // These replace the last two values with one
    Add,
    Subtract,
    Multiply,
    Divide,
    Power,
    // These replace the last value
    Negate,
    IntegerPower,
    SquareRoot,
    AbsoluteValue,
    Logarithm,
    Exponential,
    Sine,
    Cosine,
    Tangent,
    ArcSine,
    ArcCosine,
    ArcTangent,
    HyperbolicSine,
    HyperbolicCosine,
    HyperbolicTangent
  };
  struct Instruction {
    Operation operation;
    float parameter;
  };
  static constexpr int k_maxNumberOfInstructions = 96;
  static constexpr int k_stackSize = 12;

  bool translate(const Poincare::Expression & e, int position, const char * variables, Poincare::Context * context);
  bool append(Operation operation, float parameter = 0.0f);
  bool appendProductOfVariables(const char * name, int position, const char * variables);
  template<typename T> T execute(const T * values) const;
  template<typename T> static T Apply(Operation operation, float parameter, T a, T b);

  int m_numberOfInstructions;
  Instruction m_instructions[k_maxNumberOfInstructions];
};

}

#endif
