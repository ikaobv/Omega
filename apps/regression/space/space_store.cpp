#include "space_store.h"
#include <algorithm>
#include <assert.h>
#include <cmath>

namespace Regression {

constexpr int SpaceStore::k_maxNumberOfPoints;

void SpaceStore::reset() {
  m_numberOfPoints = 0;
  m_model = Model::Plane;
}

void SpaceStore::set(double value, int column, int index) {
  assert(column >= 0 && column < k_numberOfColumns && index >= 0 && index <= m_numberOfPoints);
  if (index >= k_maxNumberOfPoints) {
    return;
  }
  if (index == m_numberOfPoints) {
    for (int i = 0; i < k_numberOfColumns; i++) {
      m_data[i][index] = 0.0;
    }
    m_numberOfPoints++;
  }
  m_data[column][index] = value;
}

void SpaceStore::deletePointAtIndex(int index) {
  assert(index >= 0 && index < m_numberOfPoints);
  m_numberOfPoints--;
  for (int i = 0; i < k_numberOfColumns; i++) {
    for (int j = index; j < m_numberOfPoints; j++) {
      m_data[i][j] = m_data[i][j + 1];
    }
  }
}

void SpaceStore::deleteAllPoints() {
  m_numberOfPoints = 0;
}

void SpaceStore::resetColumn(int column) {
  std::fill(m_data[column], m_data[column] + m_numberOfPoints, 0.0);
}

void SpaceStore::range(int column, double * min, double * max) const {
  assert(m_numberOfPoints > 0);
  *min = *std::min_element(m_data[column], m_data[column] + m_numberOfPoints);
  *max = *std::max_element(m_data[column], m_data[column] + m_numberOfPoints);
}

void SpaceStore::ComputeTerms(Model model, double u, double v, double * terms) {
  // In the order of the coefficients
  if (model == Model::Quadratic) {
    *terms++ = u * u;
    *terms++ = v * v;
    *terms++ = u * v;
  }
  *terms++ = u;
  *terms++ = v;
  *terms++ = 1.0;
}

bool SpaceStore::fit() {
  const int n = m_numberOfPoints;
  const int p = numberOfCoefficients();
  if (n < p) {
    return false;
  }
  for (int i = 0; i < 2; i++) {
    double min, max;
    range(i, &min, &max);
    m_center[i] = 0.5 * min + 0.5 * max;
    m_scale[i] = 0.5 * max - 0.5 * min;
    if (!(m_scale[i] > 0.0) || !std::isfinite(m_scale[i])) {
      return false;
    }
  }

  /* Decompose the matrix whose rows are the terms at each point in the product
   * of a matrix q, whose columns are orthonormal, and a triangular matrix r.
   * This is more accurate than inverting the normal equations. */
  double q[k_maxNumberOfCoefficients][k_maxNumberOfPoints];
  double r[k_maxNumberOfCoefficients][k_maxNumberOfCoefficients] = {};
  double residual[k_maxNumberOfPoints];
  for (int j = 0; j < n; j++) {
    double terms[k_maxNumberOfCoefficients];
    ComputeTerms(m_model, (m_data[0][j] - m_center[0]) / m_scale[0], (m_data[1][j] - m_center[1]) / m_scale[1], terms);
    for (int k = 0; k < p; k++) {
      q[k][j] = terms[k];
    }
    residual[j] = m_data[2][j];
  }
  double projection[k_maxNumberOfCoefficients] = {};
  for (int k = 0; k < p; k++) {
    double initialNorm = 0.0;
    for (int j = 0; j < n; j++) {
      initialNorm += q[k][j] * q[k][j];
    }
    // Do it twice, to make up for rounding errors
    for (int pass = 0; pass < 2; pass++) {
      for (int l = 0; l < k; l++) {
        double product = 0.0;
        for (int j = 0; j < n; j++) {
          product += q[l][j] * q[k][j];
        }
        r[l][k] += product;
        for (int j = 0; j < n; j++) {
          q[k][j] -= product * q[l][j];
        }
      }
    }
    double norm = 0.0;
    for (int j = 0; j < n; j++) {
      norm += q[k][j] * q[k][j];
    }
    constexpr double k_minRatio = 1e-16; // Of squared norms
    if (!(norm > k_minRatio * initialNorm)) {
      // This term is a combination of the previous ones at all the points
      return false;
    }
    r[k][k] = std::sqrt(norm);
    for (int j = 0; j < n; j++) {
      q[k][j] /= r[k][k];
    }
    for (int pass = 0; pass < 2; pass++) {
      double product = 0.0;
      for (int j = 0; j < n; j++) {
        product += q[k][j] * residual[j];
      }
      projection[k] += product;
      for (int j = 0; j < n; j++) {
        residual[j] -= product * q[k][j];
      }
    }
  }
  for (int k = p - 1; k >= 0; k--) {
    double value = projection[k];
    for (int l = k + 1; l < p; l++) {
      value -= r[k][l] * m_scaledCoefficients[l];
    }
    m_scaledCoefficients[k] = value / r[k][k];
    if (!std::isfinite(m_scaledCoefficients[k])) {
      return false;
    }
  }

  // Determination coefficient
  double mean = 0.0;
  double maxValue = 0.0;
  for (int j = 0; j < n; j++) {
    mean += m_data[2][j] / n;
    maxValue = std::max(maxValue, std::fabs(m_data[2][j]));
  }
  double squaredResiduals = 0.0;
  double squaredDeviations = 0.0;
  for (int j = 0; j < n; j++) {
    squaredResiduals += residual[j] * residual[j];
    squaredDeviations += (m_data[2][j] - mean) * (m_data[2][j] - mean);
  }
  // Below this, a value is only made of rounding errors
  const double negligible = 1e-13 * maxValue;
  m_determinationCoefficient = squaredDeviations <= n * negligible * negligible ? 1.0 : 1.0 - squaredResiduals / squaredDeviations;

  // Express the coefficients in terms of x and y
  const double * scaled = m_scaledCoefficients;
  const double u = m_center[0] / m_scale[0];
  const double v = m_center[1] / m_scale[1];
  double * c = m_coefficients;
  double x2 = 0.0, y2 = 0.0, xy = 0.0;
  if (m_model == Model::Quadratic) {
    x2 = *scaled++;
    y2 = *scaled++;
    xy = *scaled++;
    *c++ = x2 / (m_scale[0] * m_scale[0]);
    *c++ = y2 / (m_scale[1] * m_scale[1]);
    *c++ = xy / (m_scale[0] * m_scale[1]);
  }
  *c++ = (scaled[0] - 2.0 * x2 * u - xy * v) / m_scale[0];
  *c++ = (scaled[1] - 2.0 * y2 * v - xy * u) / m_scale[1];
  *c++ = scaled[2] - scaled[0] * u - scaled[1] * v + x2 * u * u + y2 * v * v + xy * u * v;
  // Display 0 rather than 1.23E-17
  double terms[k_maxNumberOfCoefficients];
  ComputeTerms(m_model, m_scale[0] + std::fabs(m_center[0]), m_scale[1] + std::fabs(m_center[1]), terms);
  double greatestTerm = maxValue;
  for (int k = 0; k < p; k++) {
    greatestTerm = std::max(greatestTerm, std::fabs(m_coefficients[k] * terms[k]));
  }
  for (int k = 0; k < p; k++) {
    if (std::fabs(m_coefficients[k] * terms[k]) <= 1e-13 * greatestTerm) {
      m_coefficients[k] = 0.0;
    }
  }
  return true;
}

double SpaceStore::evaluate(double x, double y) const {
  double terms[k_maxNumberOfCoefficients];
  ComputeTerms(m_model, (x - m_center[0]) / m_scale[0], (y - m_center[1]) / m_scale[1], terms);
  double result = 0.0;
  for (int k = 0; k < numberOfCoefficients(); k++) {
    result += m_scaledCoefficients[k] * terms[k];
  }
  return result;
}

}
