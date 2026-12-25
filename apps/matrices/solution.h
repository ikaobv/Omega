#ifndef MATRICES_SOLUTION_H
#define MATRICES_SOLUTION_H

#include "matrix_store.h"

namespace Matrices {

/* Gauss-Jordan elimination that remembers each row operation, so that the
 * matrix can be displayed at each step. The sum and the product directly give
 * the final matrix. */

class Solution {
public:
  struct RowOperation {
    enum class Type : uint8_t {
      Swap, // Swap the rows i and j
      Multiply, // Multiply the row i by the factor
      Add // Add to the row i the product of the row j and the factor
    };
    void applyTo(ValueMatrix * matrix) const;
    Type type;
    int8_t i;
    int8_t j;
    int8_t column; // Column of the pivot
    Value factor;
  };
  enum class Status : uint8_t {
    Success,
    // For a system
    NoSolution,
    InfinitelyManySolutions,
    // For the inverse or the determinant
    Singular
  };

  void compute(const MatrixStore * store);

  MatrixStore::Operation operation() const { return m_operation; }
  Status status() const { return m_status; }
  int numberOfRowOperations() const { return m_numberOfRowOperations; }
  const RowOperation & rowOperation(int i) const { assert(i < m_numberOfRowOperations); return m_rowOperations[i]; }
  const ValueMatrix & initialMatrix() const { return m_initialMatrix; }
  // For the sum and the product
  const ValueMatrix & secondMatrix() const { return m_secondMatrix; }
  const ValueMatrix & finalMatrix() const { return m_finalMatrix; }
  // The matrix after the given number of row operations
  ValueMatrix matrixAfter(int numberOfRowOperations) const;

  int rank() const { return m_rank; }
  // Row whose pivot is in the column, or -1
  int pivotRow(int column) const { return m_pivotRows[column]; }
  // First column without a pivot, for a singular matrix
  int columnWithoutPivot() const { assert(m_status == Status::Singular); return m_specialIndex; }
  // Row that reads 0 = c, for a system without solution
  int contradictoryRow() const { assert(m_status == Status::NoSolution); return m_specialIndex; }
  bool determinantChangesSign() const { return m_changesSign; }
  Value determinant() const;
private:
  /* In each column: a swap, a multiplication, and an addition for each other
   * row */
  static constexpr int k_maxNumberOfRowOperations = MatrixStore::k_maxDimension * (MatrixStore::k_maxDimension + 1);
  void addRowOperation(RowOperation::Type type, int i, int j, int column, const Value & factor = Value(1));
  static int BestPivot(const ValueMatrix & matrix, int firstRow, int column);

  void computeSum();
  void computeProduct();

  ValueMatrix m_initialMatrix;
  ValueMatrix m_secondMatrix;
  ValueMatrix m_finalMatrix;
  RowOperation m_rowOperations[k_maxNumberOfRowOperations];
  int8_t m_pivotRows[MatrixStore::k_maxDimension];
  int m_numberOfRowOperations;
  int m_rank;
  int m_specialIndex;
  bool m_changesSign;
  Status m_status;
  MatrixStore::Operation m_operation;
};

}

#endif
