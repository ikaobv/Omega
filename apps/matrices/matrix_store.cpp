#include "matrix_store.h"

namespace Matrices {

constexpr int MatrixStore::k_numberOfOperations;
constexpr int MatrixStore::k_maxDimension;

void MatrixStore::reset() {
  clear();
  m_numberOfRows = 3;
  m_numberOfColumns = 3;
  m_secondNumberOfColumns = 3;
  setOperation(Operation::System);
}

void MatrixStore::clear() {
  for (int i = 0; i < k_maxDimension; i++) {
    for (int j = 0; j <= k_maxDimension; j++) {
      m_values[i][j] = Value(0);
    }
    for (int j = 0; j < k_maxDimension; j++) {
      m_secondValues[i][j] = Value(0);
    }
  }
}

void MatrixStore::setOperation(Operation operation) {
  m_operation = operation;
  m_isEditingSecondMatrix = false;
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

bool MatrixStore::setSecondNumberOfColumns(int n) {
  if (n < 1 || n > k_maxDimension) {
    return false;
  }
  m_secondNumberOfColumns = n;
  return true;
}

ValueMatrix MatrixStore::secondMatrix() const {
  assert(hasTwoMatrices());
  ValueMatrix result(secondNumberOfRows(), secondNumberOfColumns());
  for (int i = 0; i < result.numberOfRows(); i++) {
    for (int j = 0; j < result.numberOfColumns(); j++) {
      result.setValue(i, j, m_secondValues[i][j]);
    }
  }
  return result;
}

ValueMatrix MatrixStore::initialMatrix() const {
  int rows = numberOfRows();
  int columns = numberOfColumns() + isSystem();
  bool addIdentity = m_operation == Operation::Inverse;
  ValueMatrix result(rows, addIdentity ? 2 * columns : columns, isSystem() || addIdentity ? numberOfColumns() : 0);
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      result.setValue(i, j, m_values[i][storedColumn(j)]);
    }
    if (addIdentity) {
      result.setValue(i, columns + i, Value(1));
    }
  }
  return result;
}

}
