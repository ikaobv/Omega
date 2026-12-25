#include "value_matrix.h"

namespace Matrices {

constexpr int ValueMatrix::k_maxNumberOfRows;
constexpr int ValueMatrix::k_maxNumberOfColumns;

void ValueMatrix::swapRows(int i, int j) {
  for (int k = 0; k < m_numberOfColumns; k++) {
    Value v = value(i, k);
    setValue(i, k, value(j, k));
    setValue(j, k, v);
  }
}

void ValueMatrix::multiplyRow(int i, const Value & factor) {
  for (int k = 0; k < m_numberOfColumns; k++) {
    setValue(i, k, value(i, k) * factor);
  }
}

void ValueMatrix::addRow(int i, int j, const Value & factor) {
  for (int k = 0; k < m_numberOfColumns; k++) {
    setValue(i, k, value(i, k) + value(j, k) * factor);
  }
}

}
