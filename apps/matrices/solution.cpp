#include "solution.h"
#include <cmath>

namespace Matrices {

constexpr int Solution::k_maxNumberOfRowOperations;

void Solution::RowOperation::applyTo(ValueMatrix * matrix) const {
  switch (type) {
    case Type::Swap:
      matrix->swapRows(i, j);
      return;
    case Type::Multiply:
      matrix->multiplyRow(i, factor);
      // Remove the rounding error
      matrix->setValue(i, column, Value(1));
      return;
    default:
      assert(type == Type::Add);
      matrix->addRow(i, j, factor);
      matrix->setValue(i, column, Value(0));
  }
}

void Solution::addRowOperation(RowOperation::Type type, int i, int j, int column, const Value & factor) {
  assert(m_numberOfRowOperations < k_maxNumberOfRowOperations);
  RowOperation * operation = m_rowOperations + m_numberOfRowOperations++;
  operation->type = type;
  operation->i = i;
  operation->j = j;
  operation->column = column;
  operation->factor = factor;
  operation->applyTo(&m_finalMatrix);
}

int Solution::BestPivot(const ValueMatrix & matrix, int firstRow, int column) {
  /* Take the first possible pivot, as one does by hand. With approximations,
   * take the largest one, which limits the rounding errors. */
  int best = -1;
  bool isExact = true;
  for (int i = firstRow; i < matrix.numberOfRows(); i++) {
    isExact = isExact && matrix.value(i, column).isExact();
  }
  for (int i = firstRow; i < matrix.numberOfRows(); i++) {
    const Value & value = matrix.value(i, column);
    if (value.isZero()) {
      continue;
    }
    if (best < 0 || (!isExact && std::fabs(value.approximation()) > std::fabs(matrix.value(best, column).approximation()))) {
      best = i;
    }
  }
  return best;
}

void Solution::computeSum() {
  for (int i = 0; i < m_initialMatrix.numberOfRows(); i++) {
    for (int j = 0; j < m_initialMatrix.numberOfColumns(); j++) {
      m_finalMatrix.setValue(i, j, m_initialMatrix.value(i, j) + m_secondMatrix.value(i, j));
    }
  }
}

void Solution::computeProduct() {
  assert(m_initialMatrix.numberOfColumns() == m_secondMatrix.numberOfRows());
  m_finalMatrix = ValueMatrix(m_initialMatrix.numberOfRows(), m_secondMatrix.numberOfColumns());
  for (int i = 0; i < m_finalMatrix.numberOfRows(); i++) {
    for (int j = 0; j < m_finalMatrix.numberOfColumns(); j++) {
      Value sum(0);
      for (int k = 0; k < m_secondMatrix.numberOfRows(); k++) {
        sum = sum + m_initialMatrix.value(i, k) * m_secondMatrix.value(k, j);
      }
      m_finalMatrix.setValue(i, j, sum);
    }
  }
}

void Solution::compute(const MatrixStore * store) {
  using Operation = MatrixStore::Operation;
  m_operation = store->operation();
  m_initialMatrix = store->initialMatrix();
  m_finalMatrix = m_initialMatrix;
  m_numberOfRowOperations = 0;
  m_rank = 0;
  m_specialIndex = -1;
  m_changesSign = false;
  m_status = Status::Success;
  for (int8_t & row : m_pivotRows) {
    row = -1;
  }

  if (store->hasTwoMatrices()) {
    m_secondMatrix = store->secondMatrix();
    if (m_operation == Operation::Sum) {
      computeSum();
    } else {
      computeProduct();
    }
    return;
  }

  int rows = store->numberOfRows();
  int columns = store->numberOfColumns();
  bool isDeterminant = m_operation == Operation::Determinant;
  for (int column = 0; column < columns && m_rank < rows; column++) {
    int pivot = BestPivot(m_finalMatrix, m_rank, column);
    if (pivot < 0) {
      if (store->isSquare()) {
        m_status = Status::Singular;
        m_specialIndex = column;
        return;
      }
      continue;
    }
    if (pivot != m_rank) {
      addRowOperation(RowOperation::Type::Swap, m_rank, pivot, column);
      m_changesSign = !m_changesSign;
    }
    // The determinant only needs a triangular matrix
    Value pivotValue = m_finalMatrix.value(m_rank, column);
    if (!isDeterminant && !pivotValue.isOne()) {
      addRowOperation(RowOperation::Type::Multiply, m_rank, m_rank, column, pivotValue.inverse());
    }
    for (int i = isDeterminant ? m_rank + 1 : 0; i < rows; i++) {
      Value value = m_finalMatrix.value(i, column);
      if (i != m_rank && !value.isZero()) {
        addRowOperation(RowOperation::Type::Add, i, m_rank, column, (value * m_finalMatrix.value(m_rank, column).inverse()).opposite());
      }
    }
    m_pivotRows[column] = m_rank++;
  }

  if (m_operation == Operation::System) {
    if (m_rank < columns) {
      m_status = Status::InfinitelyManySolutions;
    }
    for (int i = m_rank; i < rows; i++) {
      if (!m_finalMatrix.value(i, columns).isZero()) {
        m_status = Status::NoSolution;
        m_specialIndex = i;
        break;
      }
    }
  }
}

ValueMatrix Solution::matrixAfter(int numberOfRowOperations) const {
  assert(numberOfRowOperations <= m_numberOfRowOperations);
  ValueMatrix result = m_initialMatrix;
  for (int i = 0; i < numberOfRowOperations; i++) {
    m_rowOperations[i].applyTo(&result);
  }
  return result;
}

Value Solution::determinant() const {
  assert(m_operation == MatrixStore::Operation::Determinant);
  if (m_status == Status::Singular) {
    return Value(0);
  }
  Value result(m_changesSign ? -1 : 1);
  for (int i = 0; i < m_finalMatrix.numberOfRows(); i++) {
    result = result * m_finalMatrix.value(i, i);
  }
  return result;
}

}
