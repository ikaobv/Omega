#ifndef GRAPH_SURFACE_FUNCTION_H
#define GRAPH_SURFACE_FUNCTION_H

#include <apps/shared/continuous_function.h>
#include <apps/shared/surface_context.h>
#include <stdint.h>

namespace Graph {

/* SurfaceFunction evaluates the reduced expression of a surface, that is z as a
 * function of x and y, or the difference between both sides of an equation in
 * x, y and z.
 *
 * Drawing an equation takes tens of thousands of evaluations, too many for
 * Poincare to be interactive. If the expression is only made of common real
 * operations, it is translated to a list of instructions, each being applied to
 * a whole row of points. Otherwise, isFast returns false and the values are
 * approximated by Poincare.
 *
 * Undefined values are NAN. Instructions only handle real numbers, so what has
 * a non-real intermediate result is undefined. */

class SurfaceFunction {
public:
  static constexpr int k_maxRowLength = 41;

  SurfaceFunction(const Shared::ContinuousFunction * function, Poincare::Context * context);
  /* Whether the equation, as parsed, is z=f(x,y). */
  static bool EquationGivesZ(const Poincare::Expression & equation);
  bool isFast() const { return m_numberOfInstructions > 0; }
  // Evaluate at x = xStart, xStart + xStep, etc. The domain of the function restricts x.
  void evaluateRow(float xStart, float xStep, float y, float z, float * values, int numberOfValues);
  float evaluate(float x, float y, float z) {
    float result;
    evaluateRow(x, 0.0f, y, z, &result, 1);
    return result;
  }

private:
  enum class Operation : uint8_t {
    // These add a value to the stack
    Constant,
    X,
    Y,
    Z,
    // These replace the last two values with one
    Add,
    Subtract,
    Multiply,
    Divide,
    // These replace the last value
    Negate,
    Square,
    IntegerPower,
    PowerOfConstant,
    SquareRoot,
    AbsoluteValue,
    NaperianLogarithm,
    Sine,
    Cosine,
    Tangent
  };
  struct Instruction {
    Operation operation;
    float parameter;
  };
  static constexpr int k_maxNumberOfInstructions = 128;
  static constexpr int k_stackSize = 12;

  /* Append the instructions which push the value of the expression at the given
   * position in the stack. Return false if it is not possible. */
  bool translate(const Poincare::Expression & e, int position);
  bool append(Operation operation, float parameter = 0.0f);
  // Return x, y or z if the expression is one of them, otherwise 0.
  char variable(const Poincare::Expression & e) const;
  bool dependsOnVariables(const Poincare::Expression & e) const;
  void executeInstructions(float xStart, float xStep, float y, float z, float * values, int numberOfValues) const;

  Poincare::Expression m_expression;
  Shared::SurfaceContext m_context;
  Poincare::Preferences::ComplexFormat m_complexFormat;
  Poincare::Preferences::AngleUnit m_angleUnit;
  float m_xMin;
  float m_xMax;
  bool m_isEquation;
  int m_numberOfInstructions;
  Instruction m_instructions[k_maxNumberOfInstructions];
};

}

#endif
