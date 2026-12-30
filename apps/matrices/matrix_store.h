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
    Inverse,
    Sum,
    Product
  };
  static constexpr int k_numberOfOperations = 6;
  static constexpr int k_maxDimension = ValueMatrix::k_maxNumberOfRows;

  MatrixStore() { reset(); }
  void reset();
  void clear();

  Operation operation() const { return m_operation; }
  void setOperation(Operation operation);
  bool isSquare() const { return m_operation == Operation::Determinant || m_operation == Operation::Inverse; }
  bool isSystem() const { return m_operation == Operation::System; }

  // The sum and the product need a second matrix, B
  bool hasTwoMatrices() const { return m_operation == Operation::Sum || m_operation == Operation::Product; }

  // Dimensions of the matrix A, without the constants of the system
  int numberOfRows() const { return m_numberOfRows; }
  int numberOfColumns() const { return isSquare() ? m_numberOfRows : m_numberOfColumns; }
  bool setNumberOfRows(int n);
  bool setNumberOfColumns(int n);

  // Dimensions of the matrix B, which depend on those of A
  int secondNumberOfRows() const { return m_operation == Operation::Product ? numberOfColumns() : numberOfRows(); }
  int secondNumberOfColumns() const { return m_operation == Operation::Product ? m_secondNumberOfColumns : numberOfColumns(); }
  bool setSecondNumberOfColumns(int n);

  // The user edits one matrix at a time
  bool isEditingSecondMatrix() const { return m_isEditingSecondMatrix; }
  void editSecondMatrix(bool second) { assert(hasTwoMatrices()); m_isEditingSecondMatrix = second; }
  int numberOfEditableRows() const { return m_isEditingSecondMatrix ? secondNumberOfRows() : numberOfRows(); }
  // The last column of a system holds its constants
  int numberOfEditableColumns() const { return m_isEditingSecondMatrix ? secondNumberOfColumns() : numberOfColumns() + isSystem(); }
  const Value & value(int i, int j) const { return m_isEditingSecondMatrix ? m_secondValues[i][j] : m_values[i][storedColumn(j)]; }
  void setValue(int i, int j, const Value & value) { (m_isEditingSecondMatrix ? m_secondValues[i][j] : m_values[i][storedColumn(j)]) = value; }

  // All the values, even those that the current operation doesn't use
  Value * storedValue(bool second, int i, int j) { return second ? &m_secondValues[i][j] : &m_values[i][j]; }
  static int NumberOfStoredColumns(bool second) { return second ? k_maxDimension : k_maxDimension + 1; }
  int storedNumberOfColumns() const { return m_numberOfColumns; }
  int storedSecondNumberOfColumns() const { return m_secondNumberOfColumns; }

  // The matrix on which the operation starts, such as [A|b] for a system
  ValueMatrix initialMatrix() const;
  ValueMatrix secondMatrix() const;
private:
  int storedColumn(int j) const { return isSystem() && j == numberOfColumns() ? k_maxDimension : j; }
  Value m_values[k_maxDimension][k_maxDimension + 1];
  Value m_secondValues[k_maxDimension][k_maxDimension];
  int8_t m_numberOfRows;
  int8_t m_numberOfColumns;
  int8_t m_secondNumberOfColumns; // Only for the product
  bool m_isEditingSecondMatrix;
  Operation m_operation;
};

}

#endif
