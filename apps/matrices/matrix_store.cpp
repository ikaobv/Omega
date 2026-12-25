#include "matrix_store.h"

namespace Matrices {

constexpr int MatrixStore::k_numberOfOperations;
constexpr int MatrixStore::k_maxDimension;

void MatrixStore::reset() {
  clear();
  m_numberOfRows = 3;
  m_numberOfColumns = 3;
  m_operation = Operation::System;
}

void MatrixStore::clear() {
  for (int i = 0; i < k_maxDimension; i++) {
    for (int j = 0; j <= k_maxDimension; j++) {
      m_values[i][j] = Value(0);
    }
  }
}

bool MatrixStore::setNumberOfRows(int n) {
  if (n < 1 || n > k_maxDimension) {
    return false;
  }
  m_numberOfRows = n;
  return true;
}

bool MatrixStore::setNumberOfColumns(int n) {
  if (n < 1 || n > k_maxDimension) {
    return false;
  }
  m_numberOfColumns = n;
  return true;
}

ValueMatrix MatrixStore::initialMatrix() const {
  int rows = numberOfRows();
  int columns = numberOfEditableColumns();
  bool addIdentity = m_operation == Operation::Inverse;
  ValueMatrix result(rows, addIdentity ? 2 * columns : columns, isSystem() || addIdentity ? numberOfColumns() : 0);
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      result.setValue(i, j, value(i, j));
    }
    if (addIdentity) {
      result.setValue(i, columns + i, Value(1));
    }
  }
  return result;
}

}
