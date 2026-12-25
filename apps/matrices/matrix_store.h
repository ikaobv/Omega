#ifndef MATRICES_MATRIX_STORE_H
#define MATRICES_MATRIX_STORE_H

#include "value_matrix.h"

namespace Matrices {

// What the user enters: the coefficients and the operation

class MatrixStore {
public:
  enum class Operation : uint8_t {
    System = 0,
    ReducedForm,
    Determinant,
    Inverse
  };
  static constexpr int k_numberOfOperations = 4;
  static constexpr int k_maxDimension = ValueMatrix::k_maxNumberOfRows;

  MatrixStore() { reset(); }
  void reset();
  void clear();

  Operation operation() const { return m_operation; }
  void setOperation(Operation operation) { m_operation = operation; }
  bool isSquare() const { return m_operation == Operation::Determinant || m_operation == Operation::Inverse; }
  bool isSystem() const { return m_operation == Operation::System; }

  // Dimensions of the matrix, without the constants of the system
  int numberOfRows() const { return m_numberOfRows; }
  int numberOfColumns() const { return isSquare() ? m_numberOfRows : m_numberOfColumns; }
  bool setNumberOfRows(int n);
  bool setNumberOfColumns(int n);

  // The last column of a system holds its constants
  int numberOfEditableColumns() const { return numberOfColumns() + isSystem(); }
  const Value & value(int i, int j) const { return m_values[i][storedColumn(j)]; }
  void setValue(int i, int j, const Value & value) { m_values[i][storedColumn(j)] = value; }

  // The matrix on which the operation starts, such as [A|b] for a system
  ValueMatrix initialMatrix() const;
private:
  int storedColumn(int j) const { return isSystem() && j == numberOfColumns() ? k_maxDimension : j; }
  Value m_values[k_maxDimension][k_maxDimension + 1];
  int8_t m_numberOfRows;
  int8_t m_numberOfColumns;
  Operation m_operation;
};

}

#endif
