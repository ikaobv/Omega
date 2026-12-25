#ifndef REGRESSION_SPACE_STORE_H
#define REGRESSION_SPACE_STORE_H

#include <stdint.h>

namespace Regression {

/* SpaceStore holds points in space, and computes the surface z=f(x,y) that fits
 * them best, in the sense of least squares. */

class SpaceStore {
public:
  enum class Model : uint8_t {
    Plane = 0,    // a·x+b·y+c
    Quadratic = 1 // a·x^2+b·y^2+c·x·y+d·x+e·y+f
  };
  static constexpr int k_numberOfModels = 2;
  static constexpr int k_numberOfColumns = 3;
  static constexpr int k_maxNumberOfPoints = 100;
  static constexpr int k_maxNumberOfCoefficients = 6;

  SpaceStore() { reset(); }
  void reset();

  // Data
  int numberOfPoints() const { return m_numberOfPoints; }
  double get(int column, int index) const { return m_data[column][index]; }
  // index can be numberOfPoints, to add a point
  void set(double value, int column, int index);
  void deletePointAtIndex(int index);
  void deleteAllPoints();
  // Set all the values of a column to 0
  void resetColumn(int column);
  void range(int column, double * min, double * max) const;

  // Regression
  Model model() const { return m_model; }
  void setModel(Model model) { m_model = model; }
  static int NumberOfCoefficients(Model model) { return model == Model::Plane ? 3 : 6; }
  int numberOfCoefficients() const { return NumberOfCoefficients(m_model); }
  /* Compute the coefficients. Return false if the points do not determine a
   * single surface, for instance if they are aligned. */
  bool fit();
  // These can only be called after a successful fit, and before the data change
  double coefficient(int index) const { return m_coefficients[index]; }
  double determinationCoefficient() const { return m_determinationCoefficient; }
  double evaluate(double x, double y) const;

private:
  static void ComputeTerms(Model model, double u, double v, double * terms);

  double m_data[k_numberOfColumns][k_maxNumberOfPoints];
  int m_numberOfPoints;
  Model m_model;
  /* The surface is computed as a function of (x-center)/scale, which is between
   * -1 and 1, to be accurate even if x is large or varies little. */
  double m_center[2];
  double m_scale[2];
  double m_scaledCoefficients[k_maxNumberOfCoefficients];
  double m_coefficients[k_maxNumberOfCoefficients];
  double m_determinationCoefficient;
};

}

#endif
