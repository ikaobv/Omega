#include "solution_text.h"
#include <string.h>

namespace Matrices {

using Operation = MatrixStore::Operation;
using Status = Solution::Status;
using RowOperation = Solution::RowOperation;

constexpr int SolutionItem::k_textSize;
constexpr int SolutionItem::k_noteSize;

// Appends to a text of fixed size

class TextWriter {
public:
  TextWriter(char * buffer, int bufferSize) : m_buffer(buffer), m_bufferSize(bufferSize) { m_buffer[0] = 0; }
  TextWriter & operator<<(const char * text) {
    strlcat(m_buffer, text, m_bufferSize);
    return *this;
  }
  TextWriter & operator<<(I18n::Message message) { return *this << I18n::translate(message); }
  TextWriter & operator<<(int i) { return *this << Value(i); }
  TextWriter & operator<<(const Value & value) {
    char buffer[Value::k_textSize];
    value.serialize(buffer, Value::k_textSize);
    return *this << buffer;
  }
  // Each * of the message is replaced with the next index
  TextWriter & write(I18n::Message message, int a, int b = 0) {
    const char * c = I18n::translate(message);
    int next = a;
    while (*c != 0) {
      if (*c == '*') {
        *this << next;
        next = b;
      } else {
        const char character[] = {*c, 0};
        *this << character;
      }
      c++;
    }
    return *this;
  }
  TextWriter & writeRow(int i) { return *this << I18n::Message::MatrixRowLetter << i + 1; }
  TextWriter & writeUnknown(int column) {
    char buffer[4];
    SolutionText::SetUnknownName(column, buffer, sizeof(buffer));
    return *this << buffer;
  }
  // Write "3·", "(1/2)·" or nothing for 1
  TextWriter & writeFactor(const Value & factor) {
    if (factor.isOne()) {
      return *this;
    }
    bool hasParentheses = factor.isExact() && !factor.isInteger();
    return *this << (hasParentheses ? "(" : "") << factor << (hasParentheses ? ")·" : "·");
  }
  // Write "3", or "(-3)" and "(1/2)" for a term of a calculation
  TextWriter & writeTerm(const Value & value) {
    bool hasParentheses = value.isNegative() || (value.isExact() && !value.isInteger());
    return *this << (hasParentheses ? "(" : "") << value << (hasParentheses ? ")" : "");
  }
  // Write " + 3·" or " - (1/2)·"
  TextWriter & writeAddedFactor(const Value & factor) {
    return (*this << (factor.isNegative() ? " - " : " + ")).writeFactor(factor.absoluteValue());
  }
  // Write "= 1/3 ≈ 0.33333" or "≈ 1.4142"
  TextWriter & writeEquality(const Value & value) {
    *this << (value.isExact() ? "= " : "≈ ") << value;
    if (value.isExact() && !value.isInteger()) {
      char buffer[Value::k_textSize];
      value.serializeApproximation(buffer, Value::k_textSize);
      *this << " ≈ " << buffer;
    }
    return *this;
  }
private:
  char * m_buffer;
  int m_bufferSize;
};

void SolutionText::SetUnknownName(int column, char * buffer, int bufferSize) {
  assert(bufferSize >= 3 && column >= 0 && column < 9);
  buffer[0] = 'x';
  buffer[1] = '1' + column;
  buffer[2] = 0;
}

static void reset(const Solution * solution, SolutionItem * item) {
  item->text[0] = 0;
  item->note[0] = 0;
  item->hasMatrix = false;
  item->isDeterminant = solution->operation() == Operation::Determinant;
  item->highlightedRow = -1;
}

static bool hasTwoMatrices(const Solution * solution) {
  return solution->operation() == Operation::Sum || solution->operation() == Operation::Product;
}

static const char * sumOrProductName(const Solution * solution) {
  return solution->operation() == Operation::Sum ? "A + B" : "A·B";
}

int SolutionText::NumberOfResults(const Solution * solution) {
  if (solution->operation() == Operation::System && solution->status() != Status::NoSolution) {
    return 1 + solution->finalMatrix().separator();
  }
  return 1;
}

static void setUnknown(const Solution * solution, int column, SolutionItem * item) {
  TextWriter text(item->text, SolutionItem::k_textSize);
  const ValueMatrix & matrix = solution->finalMatrix();
  int row = solution->pivotRow(column);
  if (row < 0) {
    text.write(I18n::Message::MatrixFreeUnknown, column + 1);
    return;
  }
  text.writeUnknown(column) << " ";
  int columns = matrix.separator();
  Value constant = matrix.value(row, columns);
  bool isFirstTerm = true;
  for (int j = column + 1; j < columns; j++) {
    // The other pivots are 0 on this row
    Value factor = matrix.value(row, j).opposite();
    if (factor.isZero()) {
      continue;
    }
    if (isFirstTerm) {
      text << "= ";
      if (constant.isZero()) {
        text << (factor.isNegative() ? "-" : "");
        text.writeFactor(factor.absoluteValue());
      } else {
        text << constant;
        text.writeAddedFactor(factor);
      }
      isFirstTerm = false;
    } else {
      text.writeAddedFactor(factor);
    }
    text.writeUnknown(j);
  }
  if (isFirstTerm) {
    text.writeEquality(constant);
  }
}

void SolutionText::SetResult(const Solution * solution, int index, SolutionItem * item) {
  reset(solution, item);
  TextWriter text(item->text, SolutionItem::k_textSize);
  switch (solution->operation()) {
    case Operation::System:
      if (index > 0) {
        setUnknown(solution, index - 1, item);
      } else {
        text << (solution->status() == Status::Success ? I18n::Message::MatrixUniqueSolution :
            solution->status() == Status::NoSolution ? I18n::Message::MatrixNoSolution : I18n::Message::MatrixInfinitelyManySolutions);
      }
      return;
    case Operation::ReducedForm:
      text.write(I18n::Message::MatrixRank, solution->rank());
      item->hasMatrix = true;
      item->matrix = solution->finalMatrix();
      return;
    case Operation::Determinant:
      (text << "det(A) ").writeEquality(solution->determinant());
      return;
    case Operation::Sum:
    case Operation::Product:
      text << sumOrProductName(solution) << " =";
      item->hasMatrix = true;
      item->matrix = solution->finalMatrix();
      return;
    default:
    {
      assert(solution->operation() == Operation::Inverse);
      if (solution->status() == Status::Singular) {
        text << "det(A) = 0: " << I18n::Message::MatrixNotInvertible;
        return;
      }
      text << "A^-1 =";
      const ValueMatrix & matrix = solution->finalMatrix();
      int n = matrix.numberOfRows();
      item->hasMatrix = true;
      item->matrix = ValueMatrix(n, n);
      for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
          item->matrix.setValue(i, j, matrix.value(i, n + j));
        }
      }
    }
  }
}

/* The sum and the product: both matrices, the calculation of each coefficient
 * and the result. */

static void setCoefficientStep(const Solution * solution, int row, int column, SolutionItem * item) {
  TextWriter text(item->text, SolutionItem::k_textSize);
  const ValueMatrix & a = solution->initialMatrix();
  const ValueMatrix & b = solution->secondMatrix();
  text << "c" << row + 1 << column + 1 << " = ";
  if (solution->operation() == Operation::Sum) {
    text << a.value(row, column) << " + ";
    text.writeTerm(b.value(row, column));
  } else {
    for (int k = 0; k < b.numberOfRows(); k++) {
      text << (k > 0 ? " + " : "");
      text.writeTerm(a.value(row, k)) << "·";
      text.writeTerm(b.value(k, column));
    }
    TextWriter(item->note, SolutionItem::k_noteSize).write(I18n::Message::MatrixRowByColumnNote, row + 1, column + 1);
  }
  text << " ";
  const Value & result = solution->finalMatrix().value(row, column);
  text << (result.isExact() ? "= " : "≈ ") << result;
}

static void setTwoMatricesStep(const Solution * solution, int index, SolutionItem * item) {
  TextWriter text(item->text, SolutionItem::k_textSize);
  if (index > 1 && index < SolutionText::NumberOfSteps(solution) - 1) {
    int columns = solution->finalMatrix().numberOfColumns();
    setCoefficientStep(solution, (index - 2) / columns, (index - 2) % columns, item);
    return;
  }
  item->hasMatrix = true;
  if (index == 0) {
    text << "A =";
    item->matrix = solution->initialMatrix();
  } else if (index == 1) {
    text << "B =";
    item->matrix = solution->secondMatrix();
  } else {
    text << "C = " << sumOrProductName(solution) << " =";
    item->matrix = solution->finalMatrix();
  }
}

// The initial matrix, the row operations and the conclusion

int SolutionText::NumberOfSteps(const Solution * solution) {
  if (hasTwoMatrices(solution)) {
    return 3 + solution->finalMatrix().numberOfRows() * solution->finalMatrix().numberOfColumns();
  }
  return solution->numberOfRowOperations() + 2;
}

static void setConclusion(const Solution * solution, SolutionItem * item) {
  TextWriter text(item->text, SolutionItem::k_textSize);
  if (solution->status() == Status::Singular) {
    text.write(I18n::Message::MatrixNoPivot, solution->columnWithoutPivot() + 1) << ": ";
    if (solution->operation() == Operation::Determinant) {
      text << "det(A) = 0";
    } else {
      text << I18n::Message::MatrixNotInvertible;
    }
    return;
  }
  switch (solution->operation()) {
    case Operation::System:
    {
      if (solution->status() == Status::NoSolution) {
        int row = solution->contradictoryRow();
        const ValueMatrix & matrix = solution->finalMatrix();
        const Value & constant = matrix.value(row, matrix.separator());
        text.writeRow(row) << ": 0 " << (constant.isExact() ? "= " : "≈ ") << constant << ". " << I18n::Message::MatrixNoSolution;
        return;
      }
      text << (solution->status() == Status::Success ? I18n::Message::MatrixReadSolution : I18n::Message::MatrixReadFreeSolution);
      return;
    }
    case Operation::ReducedForm:
      text.write(I18n::Message::MatrixReducedFormReached, solution->rank());
      return;
    case Operation::Determinant:
    {
      // The product of the diagonal
      text << "det(A) = ";
      const ValueMatrix & matrix = solution->finalMatrix();
      bool changesSign = solution->determinantChangesSign();
      text << (changesSign ? "-(" : "");
      for (int i = 0; i < matrix.numberOfRows(); i++) {
        text << (i > 0 ? "·" : "");
        text.writeTerm(matrix.value(i, i));
      }
      text << (changesSign ? ") " : " ");
      text.writeEquality(solution->determinant());
      TextWriter(item->note, SolutionItem::k_noteSize) << I18n::Message::MatrixDiagonalProduct;
      return;
    }
    default:
      text << I18n::Message::MatrixReadInverse;
  }
}

void SolutionText::SetStep(const Solution * solution, int index, SolutionItem * item) {
  reset(solution, item);
  if (hasTwoMatrices(solution)) {
    setTwoMatricesStep(solution, index, item);
    return;
  }
  if (index == NumberOfSteps(solution) - 1) {
    setConclusion(solution, item);
    return;
  }
  item->hasMatrix = true;
  item->matrix = solution->matrixAfter(index);
  TextWriter text(item->text, SolutionItem::k_textSize);
  TextWriter note(item->note, SolutionItem::k_noteSize);
  if (index == 0) {
    bool isAugmented = item->matrix.separator() > 0;
    text << (isAugmented ? I18n::Message::MatrixAugmentedMatrix : I18n::Message::MatrixInitialMatrix);
    if (isAugmented) {
      text << (solution->operation() == Operation::System ? " [A|b]" : " [A|I]");
    }
    note << (item->isDeterminant ? I18n::Message::MatrixGaussMethod : I18n::Message::MatrixGaussJordanMethod);
    return;
  }
  const RowOperation & operation = solution->rowOperation(index - 1);
  item->highlightedRow = operation.i;
  text << index << ". ";
  switch (operation.type) {
    case RowOperation::Type::Swap:
      text.write(I18n::Message::MatrixSwapRows, operation.i + 1, operation.j + 1);
      if (item->isDeterminant) {
        note << I18n::Message::MatrixSignChange;
      } else {
        note.write(I18n::Message::MatrixPivotNote, operation.column + 1);
      }
      return;
    case RowOperation::Type::Multiply:
      text.writeRow(operation.i) << " → ";
      if (operation.factor.isInteger() && operation.factor.opposite().isOne()) {
        text << "-";
      } else {
        text.writeFactor(operation.factor);
      }
      text.writeRow(operation.i);
      note.write(I18n::Message::MatrixOneNote, operation.column + 1);
      return;
    default:
      assert(operation.type == RowOperation::Type::Add);
      text.writeRow(operation.i) << " → ";
      text.writeRow(operation.i);
      text.writeAddedFactor(operation.factor);
      text.writeRow(operation.j);
      note.write(I18n::Message::MatrixZeroNote, operation.column + 1);
  }
}

}
