#ifndef MATRICES_VALUE_MATRIX_H
#define MATRICES_VALUE_MATRIX_H

#include "value.h"
#include <assert.h>

namespace Matrices {

// A matrix with an optional line that separates its last columns

class ValueMatrix {
public:
  static constexpr int k_maxNumberOfRows = 6;
  static constexpr int k_maxNumberOfColumns = 2 * k_maxNumberOfRows;

  ValueMatrix(int numberOfRows = 0, int numberOfColumns = 0, int separator = 0) :
    m_values{},
    m_numberOfRows(numberOfRows),
    m_numberOfColumns(numberOfColumns),
    m_separator(separator)
  {
    assert(numberOfRows <= k_maxNumberOfRows && numberOfColumns <= k_maxNumberOfColumns);
  }
  int numberOfRows() const { return m_numberOfRows; }
  int numberOfColumns() const { return m_numberOfColumns; }
  // Index of the first column after the line, 0 if there is no line
  int separator() const { return m_separator; }
  const Value & value(int i, int j) const { return m_values[index(i, j)]; }
  void setValue(int i, int j, const Value & value) { m_values[index(i, j)] = value; }

  void swapRows(int i, int j);
  void multiplyRow(int i, const Value & factor);
  // Add to the row i the product of the row j and the factor
  void addRow(int i, int j, const Value & factor);
private:
  int index(int i, int j) const {
    assert(i >= 0 && i < m_numberOfRows && j >= 0 && j < m_numberOfColumns);
    return i * k_maxNumberOfColumns + j;
  }
  Value m_values[k_maxNumberOfRows * k_maxNumberOfColumns];
  int8_t m_numberOfRows;
  int8_t m_numberOfColumns;
  int8_t m_separator;
};

}

#endif
